#define WIN32_LEAN_AND_MEAN
#include <windows.h>

#include <ctype.h>
#include <errno.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "reaper/gui_builder_win32.h"

#define DIND_JSON_TOKEN_LIMIT 8192u
#define DIND_JSON_DEPTH_LIMIT 32u
#define DIND_EVENT_CAPACITY 128u
#define DIND_EVENT_TEXT_CAPACITY 513u
#define DIND_RESPONSE_CAPACITY 8192u
#define DIND_SURFACE_ID "dind-main-session-surface"
#define DIND_WINDOW_CLASS "ReaperGuiBuilderNativeWindowV1"
#define DIND_WINDOW_TITLE "DIND Studio"

typedef enum {
    JSON_OBJECT = 1,
    JSON_ARRAY,
    JSON_STRING,
    JSON_NUMBER,
    JSON_TRUE,
    JSON_FALSE,
    JSON_NULL
} JsonKind;

typedef struct {
    JsonKind kind;
    size_t start;
    size_t end;
    size_t next;
    size_t children;
} JsonToken;

typedef struct {
    const char *source;
    size_t length;
    size_t cursor;
    size_t count;
    JsonToken tokens[DIND_JSON_TOKEN_LIMIT];
} JsonParser;

typedef struct {
    uint32_t target_id;
    uint64_t sequence;
    char event_name[24];
    char action_id[64];
    char message[DIND_EVENT_TEXT_CAPACITY];
} HostEvent;

typedef struct {
    RguiDocument document;
    RguiWin32Options options;
    HANDLE thread;
    HWND window;
    LONG active;
    LONG exited;
    LONG close_event_queued;
    DWORD thread_result;
    uint64_t next_sequence;
    HostEvent events[DIND_EVENT_CAPACITY];
    size_t event_head;
    size_t event_count;
    char title[128];
} HostSession;

static SRWLOCK g_lock = SRWLOCK_INIT;
static HostSession g_session;
static char g_response[DIND_RESPONSE_CAPACITY];
static const char g_empty_response[] = "";

static void skip_space(JsonParser *parser) {
    while (parser->cursor < parser->length &&
           (parser->source[parser->cursor] == ' ' ||
            parser->source[parser->cursor] == '\t' ||
            parser->source[parser->cursor] == '\r' ||
            parser->source[parser->cursor] == '\n')) {
        ++parser->cursor;
    }
}

static size_t token_create(JsonParser *parser, JsonKind kind, size_t start) {
    size_t index;
    if (parser->count >= DIND_JSON_TOKEN_LIMIT) return SIZE_MAX;
    index = parser->count++;
    parser->tokens[index].kind = kind;
    parser->tokens[index].start = start;
    parser->tokens[index].end = start;
    parser->tokens[index].next = index + 1u;
    parser->tokens[index].children = 0u;
    return index;
}

static int append_utf8(char *output, size_t capacity, size_t *used, uint32_t codepoint) {
    unsigned char bytes[4];
    size_t count;
    if (codepoint <= 0x7Fu) {
        bytes[0] = (unsigned char)codepoint;
        count = 1u;
    } else if (codepoint <= 0x7FFu) {
        bytes[0] = (unsigned char)(0xC0u | (codepoint >> 6u));
        bytes[1] = (unsigned char)(0x80u | (codepoint & 0x3Fu));
        count = 2u;
    } else if (codepoint <= 0xFFFFu) {
        bytes[0] = (unsigned char)(0xE0u | (codepoint >> 12u));
        bytes[1] = (unsigned char)(0x80u | ((codepoint >> 6u) & 0x3Fu));
        bytes[2] = (unsigned char)(0x80u | (codepoint & 0x3Fu));
        count = 3u;
    } else if (codepoint <= 0x10FFFFu) {
        bytes[0] = (unsigned char)(0xF0u | (codepoint >> 18u));
        bytes[1] = (unsigned char)(0x80u | ((codepoint >> 12u) & 0x3Fu));
        bytes[2] = (unsigned char)(0x80u | ((codepoint >> 6u) & 0x3Fu));
        bytes[3] = (unsigned char)(0x80u | (codepoint & 0x3Fu));
        count = 4u;
    } else {
        return 0;
    }
    if (*used + count >= capacity) return 0;
    memcpy(output + *used, bytes, count);
    *used += count;
    return 1;
}

static int hex_value(char value) {
    if (value >= '0' && value <= '9') return value - '0';
    if (value >= 'a' && value <= 'f') return value - 'a' + 10;
    if (value >= 'A' && value <= 'F') return value - 'A' + 10;
    return -1;
}

static int parse_hex4(const char *source, size_t length, size_t offset, uint32_t *value) {
    size_t index;
    uint32_t result = 0u;
    if (offset + 4u > length) return 0;
    for (index = 0u; index < 4u; ++index) {
        int digit = hex_value(source[offset + index]);
        if (digit < 0) return 0;
        result = (result << 4u) | (uint32_t)digit;
    }
    *value = result;
    return 1;
}

static int decode_string_span(const char *source, size_t start, size_t end,
                              char *output, size_t capacity) {
    size_t cursor = start;
    size_t used = 0u;
    if (capacity == 0u) return 0;
    while (cursor < end) {
        unsigned char value = (unsigned char)source[cursor++];
        if (value != (unsigned char)'\\') {
            if (used + 1u >= capacity) return 0;
            output[used++] = (char)value;
            continue;
        }
        if (cursor >= end) return 0;
        value = (unsigned char)source[cursor++];
        switch (value) {
            case '"': output[used++] = '"'; break;
            case '\\': output[used++] = '\\'; break;
            case '/': output[used++] = '/'; break;
            case 'b': output[used++] = '\b'; break;
            case 'f': output[used++] = '\f'; break;
            case 'n': output[used++] = '\n'; break;
            case 'r': output[used++] = '\r'; break;
            case 't': output[used++] = '\t'; break;
            case 'u': {
                uint32_t codepoint;
                if (!parse_hex4(source, end, cursor, &codepoint)) return 0;
                cursor += 4u;
                if (codepoint >= 0xD800u && codepoint <= 0xDBFFu) {
                    uint32_t low;
                    if (cursor + 6u > end || source[cursor] != '\\' ||
                        source[cursor + 1u] != 'u' ||
                        !parse_hex4(source, end, cursor + 2u, &low) ||
                        low < 0xDC00u || low > 0xDFFFu) return 0;
                    cursor += 6u;
                    codepoint = 0x10000u + ((codepoint - 0xD800u) << 10u) +
                                (low - 0xDC00u);
                } else if (codepoint >= 0xDC00u && codepoint <= 0xDFFFu) {
                    return 0;
                }
                if (!append_utf8(output, capacity, &used, codepoint)) return 0;
                break;
            }
            default: return 0;
        }
        if (used >= capacity) return 0;
    }
    output[used] = '\0';
    return 1;
}

static size_t parse_value(JsonParser *parser, size_t depth);

static size_t parse_string(JsonParser *parser) {
    size_t token;
    size_t start;
    if (parser->cursor >= parser->length || parser->source[parser->cursor] != '"') {
        return SIZE_MAX;
    }
    ++parser->cursor;
    start = parser->cursor;
    while (parser->cursor < parser->length) {
        char value = parser->source[parser->cursor++];
        if (value == '"') {
            token = token_create(parser, JSON_STRING, start);
            if (token == SIZE_MAX) return SIZE_MAX;
            parser->tokens[token].end = parser->cursor - 1u;
            parser->tokens[token].next = parser->count;
            return token;
        }
        if ((unsigned char)value < 0x20u) return SIZE_MAX;
        if (value == '\\') {
            if (parser->cursor >= parser->length) return SIZE_MAX;
            if (parser->source[parser->cursor] == 'u') {
                size_t ignored;
                if (!parse_hex4(parser->source, parser->length, parser->cursor + 1u, (uint32_t *)&ignored)) {
                    return SIZE_MAX;
                }
                parser->cursor += 5u;
            } else {
                char escaped = parser->source[parser->cursor++];
                if (escaped != '"' && escaped != '\\' && escaped != '/' &&
                    escaped != 'b' && escaped != 'f' && escaped != 'n' &&
                    escaped != 'r' && escaped != 't') return SIZE_MAX;
            }
        }
    }
    return SIZE_MAX;
}

static size_t parse_array(JsonParser *parser, size_t depth) {
    size_t token = token_create(parser, JSON_ARRAY, parser->cursor);
    if (token == SIZE_MAX) return SIZE_MAX;
    ++parser->cursor;
    skip_space(parser);
    if (parser->cursor < parser->length && parser->source[parser->cursor] == ']') {
        ++parser->cursor;
        parser->tokens[token].end = parser->cursor;
        parser->tokens[token].next = parser->count;
        return token;
    }
    for (;;) {
        size_t child;
        skip_space(parser);
        child = parse_value(parser, depth + 1u);
        if (child == SIZE_MAX) return SIZE_MAX;
        ++parser->tokens[token].children;
        skip_space(parser);
        if (parser->cursor >= parser->length) return SIZE_MAX;
        if (parser->source[parser->cursor] == ']') {
            ++parser->cursor;
            break;
        }
        if (parser->source[parser->cursor] != ',') return SIZE_MAX;
        ++parser->cursor;
    }
    parser->tokens[token].end = parser->cursor;
    parser->tokens[token].next = parser->count;
    return token;
}

static size_t parse_object(JsonParser *parser, size_t depth) {
    size_t token = token_create(parser, JSON_OBJECT, parser->cursor);
    if (token == SIZE_MAX) return SIZE_MAX;
    ++parser->cursor;
    skip_space(parser);
    if (parser->cursor < parser->length && parser->source[parser->cursor] == '}') {
        ++parser->cursor;
        parser->tokens[token].end = parser->cursor;
        parser->tokens[token].next = parser->count;
        return token;
    }
    for (;;) {
        size_t key;
        size_t value;
        skip_space(parser);
        key = parse_string(parser);
        if (key == SIZE_MAX) return SIZE_MAX;
        ++parser->tokens[token].children;
        skip_space(parser);
        if (parser->cursor >= parser->length || parser->source[parser->cursor] != ':') {
            return SIZE_MAX;
        }
        ++parser->cursor;
        skip_space(parser);
        value = parse_value(parser, depth + 1u);
        if (value == SIZE_MAX) return SIZE_MAX;
        ++parser->tokens[token].children;
        skip_space(parser);
        if (parser->cursor >= parser->length) return SIZE_MAX;
        if (parser->source[parser->cursor] == '}') {
            ++parser->cursor;
            break;
        }
        if (parser->source[parser->cursor] != ',') return SIZE_MAX;
        ++parser->cursor;
    }
    parser->tokens[token].end = parser->cursor;
    parser->tokens[token].next = parser->count;
    return token;
}

static size_t parse_value(JsonParser *parser, size_t depth) {
    size_t token;
    size_t start;
    if (depth > DIND_JSON_DEPTH_LIMIT || parser->cursor >= parser->length) return SIZE_MAX;
    skip_space(parser);
    if (parser->cursor >= parser->length) return SIZE_MAX;
    switch (parser->source[parser->cursor]) {
        case '"': return parse_string(parser);
        case '[': return parse_array(parser, depth);
        case '{': return parse_object(parser, depth);
        case 't':
            if (parser->cursor + 4u <= parser->length &&
                memcmp(parser->source + parser->cursor, "true", 4u) == 0) {
                start = parser->cursor;
                parser->cursor += 4u;
                token = token_create(parser, JSON_TRUE, start);
                if (token != SIZE_MAX) {
                    parser->tokens[token].end = parser->cursor;
                    parser->tokens[token].next = parser->count;
                }
                return token;
            }
            return SIZE_MAX;
        case 'f':
            if (parser->cursor + 5u <= parser->length &&
                memcmp(parser->source + parser->cursor, "false", 5u) == 0) {
                start = parser->cursor;
                parser->cursor += 5u;
                token = token_create(parser, JSON_FALSE, start);
                if (token != SIZE_MAX) {
                    parser->tokens[token].end = parser->cursor;
                    parser->tokens[token].next = parser->count;
                }
                return token;
            }
            return SIZE_MAX;
        case 'n':
            if (parser->cursor + 4u <= parser->length &&
                memcmp(parser->source + parser->cursor, "null", 4u) == 0) {
                start = parser->cursor;
                parser->cursor += 4u;
                token = token_create(parser, JSON_NULL, start);
                if (token != SIZE_MAX) {
                    parser->tokens[token].end = parser->cursor;
                    parser->tokens[token].next = parser->count;
                }
                return token;
            }
            return SIZE_MAX;
        default: {
            char *end = NULL;
            double parsed;
            start = parser->cursor;
            errno = 0;
            parsed = strtod(parser->source + parser->cursor, &end);
            if (end == parser->source + parser->cursor || errno == ERANGE || !isfinite(parsed)) {
                return SIZE_MAX;
            }
            parser->cursor = (size_t)(end - parser->source);
            token = token_create(parser, JSON_NUMBER, start);
            if (token != SIZE_MAX) {
                parser->tokens[token].end = parser->cursor;
                parser->tokens[token].next = parser->count;
            }
            return token;
        }
    }
}

static int json_parse(const char *source, JsonParser *parser, size_t *root) {
    size_t parsed;
    if (source == NULL || parser == NULL || root == NULL) return 0;
    memset(parser, 0, sizeof(*parser));
    parser->source = source;
    parser->length = strlen(source);
    if (parser->length == 0u || parser->length > 1024u * 1024u) return 0;
    skip_space(parser);
    parsed = parse_value(parser, 0u);
    if (parsed == SIZE_MAX) return 0;
    skip_space(parser);
    if (parser->cursor != parser->length) return 0;
    *root = parsed;
    return 1;
}

static size_t array_item(const JsonParser *parser, size_t array, size_t wanted) {
    size_t child;
    size_t index;
    if (array >= parser->count || parser->tokens[array].kind != JSON_ARRAY ||
        wanted >= parser->tokens[array].children) return SIZE_MAX;
    child = array + 1u;
    for (index = 0u; index < wanted; ++index) {
        child = parser->tokens[child].next;
    }
    return child;
}

static int token_text_equals(const JsonParser *parser, size_t token, const char *expected) {
    size_t length;
    if (token >= parser->count || parser->tokens[token].kind != JSON_STRING) return 0;
    length = parser->tokens[token].end - parser->tokens[token].start;
    return strlen(expected) == length &&
           memcmp(parser->source + parser->tokens[token].start, expected, length) == 0;
}

static int token_string(const JsonParser *parser, size_t token, char *output, size_t capacity) {
    if (token >= parser->count || parser->tokens[token].kind != JSON_STRING) return 0;
    return decode_string_span(parser->source, parser->tokens[token].start,
                              parser->tokens[token].end, output, capacity);
}

static int token_number(const JsonParser *parser, size_t token, double *output) {
    char buffer[64];
    size_t length;
    char *end = NULL;
    double value;
    if (token >= parser->count || parser->tokens[token].kind != JSON_NUMBER) return 0;
    length = parser->tokens[token].end - parser->tokens[token].start;
    if (length == 0u || length >= sizeof(buffer)) return 0;
    memcpy(buffer, parser->source + parser->tokens[token].start, length);
    buffer[length] = '\0';
    errno = 0;
    value = strtod(buffer, &end);
    if (errno == ERANGE || end == buffer || *end != '\0' || !isfinite(value)) return 0;
    *output = value;
    return 1;
}

static int token_boolean(const JsonParser *parser, size_t token, int *output) {
    if (token >= parser->count) return 0;
    if (parser->tokens[token].kind == JSON_TRUE) {
        *output = 1;
        return 1;
    }
    if (parser->tokens[token].kind == JSON_FALSE) {
        *output = 0;
        return 1;
    }
    return 0;
}

static int token_copy_or_default(const JsonParser *parser, size_t token,
                                 char *output, size_t capacity, const char *fallback) {
    if (token == SIZE_MAX) {
        if (fallback == NULL) return 0;
        return snprintf(output, capacity, "%s", fallback) >= 0;
    }
    return token_string(parser, token, output, capacity);
}

static int token_as_size(const JsonParser *parser, size_t token, size_t *output) {
    double number;
    if (!token_number(parser, token, &number) || number < 0.0 ||
        number > (double)SIZE_MAX || floor(number) != number) return 0;
    *output = (size_t)number;
    return 1;
}

static int layout_from_name(const char *name, RguiLayoutKind *layout) {
    if (strcmp(name, "absolute") == 0) *layout = RGUI_LAYOUT_ABSOLUTE;
    else if (strcmp(name, "horizontal") == 0) *layout = RGUI_LAYOUT_HORIZONTAL;
    else if (strcmp(name, "vertical") == 0) *layout = RGUI_LAYOUT_VERTICAL;
    else if (strcmp(name, "grid") == 0) *layout = RGUI_LAYOUT_GRID;
    else if (strcmp(name, "dock") == 0) *layout = RGUI_LAYOUT_DOCK;
    else if (strcmp(name, "flow") == 0) *layout = RGUI_LAYOUT_FLOW;
    else return 0;
    return 1;
}

static int set_node_string(char *destination, size_t capacity,
                           const JsonParser *parser, size_t token) {
    char buffer[1024];
    if (!token_string(parser, token, buffer, sizeof(buffer))) return 0;
    if (strlen(buffer) >= capacity) return 0;
    memcpy(destination, buffer, strlen(buffer) + 1u);
    return 1;
}

static int parse_color(const JsonParser *parser, size_t token, uint32_t *color) {
    char value[16];
    char *end = NULL;
    unsigned long parsed;
    if (!token_string(parser, token, value, sizeof(value)) ||
        strlen(value) != 7u || value[0] != '#') return 0;
    errno = 0;
    parsed = strtoul(value + 1, &end, 16);
    if (errno != 0 || end == value + 1 || *end != '\0' || parsed > 0xFFFFFFul) return 0;
    *color = (uint32_t)parsed;
    return 1;
}

static int theme_value(const JsonParser *parser, size_t theme_token,
                       const char *name, uint32_t *color) {
    size_t index;
    for (index = 1u; index < parser->tokens[theme_token].children; ++index) {
        size_t pair = array_item(parser, theme_token, index);
        size_t key = array_item(parser, pair, 0u);
        size_t value = array_item(parser, pair, 1u);
        if (token_text_equals(parser, key, name)) return parse_color(parser, value, color);
    }
    return 0;
}

static int build_theme(const JsonParser *parser, size_t token, RguiNativeThemeV1 *theme) {
    uint32_t defaults[7] = {
        0x080808u, 0x151515u, 0xFFFFFFu, 0xA7A7A7u,
        0xF4D21Fu, 0x363636u, 0x080808u
    };
    static const char *const keys[7] = {
        "canvas", "surface", "text", "muted", "accent", "border", "button-text"
    };
    uint32_t *fields[7];
    size_t index;
    if (token >= parser->count || parser->tokens[token].kind != JSON_ARRAY ||
        !token_text_equals(parser, array_item(parser, token, 0u), "dind.native-theme.v1")) {
        return 0;
    }
    memset(theme, 0, sizeof(*theme));
    theme->struct_size = (uint32_t)sizeof(*theme);
    theme->abi_version = RGUI_NATIVE_HOST_ABI_V1;
    fields[0] = &theme->canvas;
    fields[1] = &theme->surface;
    fields[2] = &theme->text;
    fields[3] = &theme->muted;
    fields[4] = &theme->accent;
    fields[5] = &theme->border;
    fields[6] = &theme->button_text;
    for (index = 0u; index < 7u; ++index) {
        *fields[index] = defaults[index];
        (void)theme_value(parser, token, keys[index], fields[index]);
    }
    return rgui_native_theme_validate(theme) == RGUI_NATIVE_STATUS_OK;
}

static int token_read_layout(const JsonParser *parser, size_t row,
                             size_t field_index, RguiLayoutKind *layout) {
    char name[32];
    return token_string(parser, array_item(parser, row, field_index),
                        name, sizeof(name)) && layout_from_name(name, layout);
}

static int parse_node(const JsonParser *parser, size_t row, RguiDocument *document) {
    size_t token;
    size_t parent;
    size_t component_token;
    size_t layout_token;
    size_t number;
    size_t boolean;
    double width;
    double height;
    double min_width;
    double min_height;
    double gap;
    double columns_value;
    int visible;
    int enabled;
    int focusable;
    char component[64];
    char caption[128];
    char action[64];
    char accessible[256];
    RguiLayoutKind layout;
    RguiComponentKind kind;
    const RguiComponentDescriptor *descriptor = NULL;
    RguiNode node;
    uint32_t id;
    uint32_t parent_id;
    RguiStatus status;

    if (row >= parser->count || parser->tokens[row].kind != JSON_ARRAY ||
        parser->tokens[row].children != 16u) return 0;
    if (!token_as_size(parser, array_item(parser, row, 0u), &number) || number == 0u ||
        number > UINT32_MAX) return 0;
    id = (uint32_t)number;
    if (!token_as_size(parser, array_item(parser, row, 1u), &parent) || parent > UINT32_MAX) return 0;
    parent_id = (uint32_t)parent;
    component_token = array_item(parser, row, 2u);
    layout_token = array_item(parser, row, 3u);
    if (!token_string(parser, component_token, component, sizeof(component)) ||
        !token_read_layout(parser, row, 3u, &layout) ||
        rgui_component_find_name(component, &descriptor) != RGUI_STATUS_OK ||
        descriptor == NULL) return 0;
    kind = descriptor->kind;

    if (!token_number(parser, array_item(parser, row, 6u), &width) ||
        !token_number(parser, array_item(parser, row, 7u), &height) ||
        !token_number(parser, array_item(parser, row, 8u), &min_width) ||
        !token_number(parser, array_item(parser, row, 9u), &min_height) ||
        !token_number(parser, array_item(parser, row, 5u), &gap) ||
        !token_number(parser, array_item(parser, row, 4u), &columns_value) ||
        width < 0.0 || height < 0.0 || min_width < 0.0 || min_height < 0.0 ||
        gap < 0.0 || columns_value < 0.0 || columns_value > 128.0 ||
        floor(columns_value) != columns_value) return 0;
    if (!token_string(parser, array_item(parser, row, 10u), caption, sizeof(caption)) ||
        !token_string(parser, array_item(parser, row, 11u), action, sizeof(action)) ||
        !token_string(parser, array_item(parser, row, 12u), accessible, sizeof(accessible)) ||
        !token_boolean(parser, array_item(parser, row, 13u), &visible) ||
        !token_boolean(parser, array_item(parser, row, 14u), &enabled) ||
        !token_boolean(parser, array_item(parser, row, 15u), &focusable)) return 0;
    (void)layout_token;
    (void)focusable;
    if (id == document->root_id) {
        RguiNode *root = &document->nodes[0];
        root->child_layout = layout;
        root->gap = gap;
        root->grid_columns = (uint16_t)columns_value;
        return 1;
    }

    status = rgui_node_init(&node, id, parent_id, kind);
    if (status != RGUI_STATUS_OK) return 0;
    node.child_layout = layout;
    node.frame.x = 0.0;
    node.frame.y = 0.0;
    node.frame.width = width;
    node.frame.height = height;
    node.min_width = min_width;
    node.min_height = min_height;
    node.gap = gap;
    node.grid_columns = (uint16_t)columns_value;
    node.flags = (visible ? RGUI_NODE_VISIBLE : 0u) |
                 (enabled ? RGUI_NODE_ENABLED : 0u);
    if (strlen(caption) >= sizeof(node.text) ||
        strlen(action) >= sizeof(node.on_click) ||
        strlen(accessible) >= sizeof(node.event_message)) return 0;
    memcpy(node.text, caption, strlen(caption) + 1u);
    memcpy(node.on_click, action, strlen(action) + 1u);
    memcpy(node.event_message, accessible, strlen(accessible) + 1u);

    if (parent_id == 1u) {
        if (id == 2u || id == 4u) node.dock_edge = RGUI_DOCK_TOP;
        else if (id == 35u) node.dock_edge = RGUI_DOCK_BOTTOM;
        else if (id == 10u) node.dock_edge = RGUI_DOCK_FILL;
        else return 0;
    }
    status = rgui_document_add(document, &node);
    return status == RGUI_STATUS_OK;
}

static int build_document(const JsonParser *parser, size_t request, HostSession *session) {
    size_t window = array_item(parser, request, 3u);
    size_t theme = array_item(parser, request, 4u);
    size_t nodes = array_item(parser, request, 6u);
    size_t width_token = array_item(parser, window, 3u);
    size_t height_token = array_item(parser, window, 4u);
    size_t root_row;
    size_t root_id_token;
    size_t root_component_token;
    size_t index;
    size_t node_count;
    double width;
    double height;
    size_t root_id_value;
    char root_component[64];
    const RguiComponentDescriptor *root_descriptor = NULL;
    RguiStatus status;

    if (parser->tokens[window].kind != JSON_ARRAY ||
        !token_number(parser, width_token, &width) ||
        !token_number(parser, height_token, &height) ||
        width < 640.0 || height < 480.0 || width > 16384.0 || height > 16384.0 ||
        parser->tokens[nodes].kind != JSON_ARRAY) return 0;
    node_count = parser->tokens[nodes].children;
    if (node_count < 2u || node_count > RGUI_MAX_NODES) return 0;
    root_row = array_item(parser, nodes, 0u);
    root_id_token = array_item(parser, root_row, 0u);
    root_component_token = array_item(parser, root_row, 2u);
    if (!token_as_size(parser, root_id_token, &root_id_value) ||
        root_id_value == 0u || root_id_value > UINT32_MAX ||
        !token_string(parser, root_component_token, root_component, sizeof(root_component)) ||
        rgui_component_find_name(root_component, &root_descriptor) != RGUI_STATUS_OK ||
        root_descriptor == NULL) return 0;
    status = rgui_document_init(&session->document, (uint32_t)root_id_value,
                                root_descriptor->kind, width, height);
    if (status != RGUI_STATUS_OK || !build_theme(parser, theme, &session->options.theme)) return 0;

    for (index = 0u; index < node_count; ++index) {
        size_t row = array_item(parser, nodes, index);
        if (row == SIZE_MAX || !parse_node(parser, row, &session->document)) return 0;
    }
    if (rgui_document_validate(&session->document) != RGUI_STATUS_OK) return 0;

    if (snprintf(session->title, sizeof(session->title), "%s", DIND_WINDOW_TITLE) < 0) return 0;
    memset(&session->options, 0, sizeof(session->options));
    session->options.struct_size = (uint32_t)sizeof(session->options);
    session->options.title = session->title;
    session->options.theme.struct_size = (uint32_t)sizeof(session->options.theme);
    session->options.theme.abi_version = RGUI_NATIVE_HOST_ABI_V1;
    if (!build_theme(parser, theme, &session->options.theme)) return 0;
    session->options.resizable = 1u;
    session->options.on_action = NULL;
    session->options.context = session;
    return 1;
}

static int json_escape(const char *source, char *output, size_t capacity) {
    size_t input_index;
    size_t used = 0u;
    for (input_index = 0u; source[input_index] != '\0'; ++input_index) {
        unsigned char value = (unsigned char)source[input_index];
        const char *escape = NULL;
        switch (value) {
            case '"': escape = "\\\""; break;
            case '\\': escape = "\\\\"; break;
            case '\b': escape = "\\b"; break;
            case '\f': escape = "\\f"; break;
            case '\n': escape = "\\n"; break;
            case '\r': escape = "\\r"; break;
            case '\t': escape = "\\t"; break;
            default: break;
        }
        if (escape != NULL) {
            size_t length = strlen(escape);
            if (used + length >= capacity) return 0;
            memcpy(output + used, escape, length);
            used += length;
        } else if (value < 0x20u) {
            int written = snprintf(output + used, capacity - used, "\\u%04x", value);
            if (written != 6 || (size_t)written >= capacity - used) return 0;
            used += (size_t)written;
        } else {
            if (used + 1u >= capacity) return 0;
            output[used++] = (char)value;
        }
    }
    if (used >= capacity) return 0;
    output[used] = '\0';
    return 1;
}

static void enqueue_event_locked(const char *event_name, uint32_t target_id,
                                 const char *action_id, const char *message) {
    size_t slot;
    HostEvent *event;
    if (g_session.event_count == DIND_EVENT_CAPACITY) {
        g_session.event_head = (g_session.event_head + 1u) % DIND_EVENT_CAPACITY;
        --g_session.event_count;
    }
    slot = (g_session.event_head + g_session.event_count) % DIND_EVENT_CAPACITY;
    event = &g_session.events[slot];
    memset(event, 0, sizeof(*event));
    event->target_id = target_id;
    event->sequence = ++g_session.next_sequence;
    (void)snprintf(event->event_name, sizeof(event->event_name), "%s", event_name);
    (void)snprintf(event->action_id, sizeof(event->action_id), "%s", action_id);
    (void)snprintf(event->message, sizeof(event->message), "%s", message);
    ++g_session.event_count;
}

static int dind_action_callback(void *context, uint32_t node_id,
                                const char *action_name, const char *message) {
    HostSession *session = (HostSession *)context;
    if (session == NULL || action_name == NULL || message == NULL) return 1;
    AcquireSRWLockExclusive(&g_lock);
    if (session == &g_session && session->active != 0) {
        if (strcmp(action_name, "native.window.close") == 0) {
            if (session->close_event_queued == 0) {
                enqueue_event_locked("close", 0u, "native.window.close", "Close DIND Studio");
                session->close_event_queued = 1;
            }
            if (session->window != NULL) (void)PostMessageA(session->window, WM_CLOSE, 0u, 0);
        } else {
            enqueue_event_locked("activate", node_id, action_name, message);
        }
    }
    ReleaseSRWLockExclusive(&g_lock);
    return 0;
}

static DWORD WINAPI window_thread_main(void *argument) {
    HostSession *session = (HostSession *)argument;
    int result = rgui_win32_run(&session->document, &session->options);
    AcquireSRWLockExclusive(&g_lock);
    session->thread_result = (DWORD)result;
    session->exited = 1;
    if (session->close_event_queued == 0) {
        enqueue_event_locked("close", 0u, "native.window.close", "Native window closed");
        session->close_event_queued = 1;
    }
    ReleaseSRWLockExclusive(&g_lock);
    return (DWORD)result;
}

static const char *respond_error(const char *code, const char *message) {
    char escaped[512];
    if (!json_escape(message, escaped, sizeof(escaped))) return "{\"status\":\"error\"}";
    (void)snprintf(g_response, sizeof(g_response),
        "{\"schema\":\"dind.native-ui.result.v1\",\"status\":\"error\",\"code\":\"%s\",\"message\":\"%s\",\"host_abi\":1}",
        code, escaped);
    return g_response;
}

static const char *submit_open(const JsonParser *parser, size_t request) {
    size_t request_id_token = array_item(parser, request, 1u);
    char request_id[128];
    DWORD wait_result;
    DWORD elapsed;
    HWND window = NULL;

    if (!token_string(parser, request_id_token, request_id, sizeof(request_id)) ||
        request_id[0] == '\0') return respond_error("DIND-HOST-OPEN-001", "Invalid request identifier.");

    AcquireSRWLockExclusive(&g_lock);
    if (g_session.active != 0 && g_session.exited == 0) {
        ReleaseSRWLockExclusive(&g_lock);
        return respond_error("DIND-HOST-OPEN-002", "A DIND native surface is already active.");
    }
    if (g_session.thread != NULL) {
        CloseHandle(g_session.thread);
    }
    memset(&g_session, 0, sizeof(g_session));
    g_session.active = 1;
    if (!build_document(parser, request, &g_session)) {
        memset(&g_session, 0, sizeof(g_session));
        ReleaseSRWLockExclusive(&g_lock);
        return respond_error("DIND-HOST-OPEN-003", "The native scene or theme failed validation.");
    }
    g_session.options.on_action = dind_action_callback;
    g_session.options.context = &g_session;
    g_session.thread = CreateThread(NULL, 0u, window_thread_main, &g_session, 0u, NULL);
    if (g_session.thread == NULL) {
        memset(&g_session, 0, sizeof(g_session));
        ReleaseSRWLockExclusive(&g_lock);
        return respond_error("DIND-HOST-OPEN-004", "Unable to create the native window thread.");
    }
    ReleaseSRWLockExclusive(&g_lock);

    for (elapsed = 0u; elapsed < 8000u; elapsed += 25u) {
        window = FindWindowA(DIND_WINDOW_CLASS, DIND_WINDOW_TITLE);
        if (window != NULL) break;
        AcquireSRWLockShared(&g_lock);
        wait_result = g_session.exited != 0 ? WAIT_OBJECT_0 : WAIT_TIMEOUT;
        ReleaseSRWLockShared(&g_lock);
        if (wait_result == WAIT_OBJECT_0) break;
        Sleep(25u);
    }
    if (window == NULL) {
        AcquireSRWLockExclusive(&g_lock);
        if (g_session.thread != NULL) {
            ReleaseSRWLockExclusive(&g_lock);
            (void)WaitForSingleObject(g_session.thread, 5000u);
            AcquireSRWLockExclusive(&g_lock);
        }
        g_session.active = 0;
        ReleaseSRWLockExclusive(&g_lock);
        return respond_error("DIND-HOST-OPEN-005", "The Reaper RGUI renderer did not create a visible Win32 window.");
    }

    AcquireSRWLockExclusive(&g_lock);
    g_session.window = window;
    ReleaseSRWLockExclusive(&g_lock);
    (void)snprintf(g_response, sizeof(g_response),
        "{\"schema\":\"dind.native-ui.result.v1\",\"request_id\":\"%s\",\"status\":\"opened\",\"surface_id\":\"%s\",\"host_abi\":1}",
        request_id, DIND_SURFACE_ID);
    return g_response;
}

static const char *submit_close(const JsonParser *parser, size_t request) {
    size_t request_id_token = array_item(parser, request, 1u);
    size_t surfaces = array_item(parser, request, 6u);
    size_t surface_token = array_item(parser, surfaces, 0u);
    char request_id[128];
    char surface_id[128];
    HANDLE thread;

    if (!token_string(parser, request_id_token, request_id, sizeof(request_id)) ||
        !token_string(parser, surface_token, surface_id, sizeof(surface_id)) ||
        strcmp(surface_id, DIND_SURFACE_ID) != 0) {
        return respond_error("DIND-HOST-CLOSE-001", "Invalid native surface close request.");
    }
    AcquireSRWLockExclusive(&g_lock);
    if (g_session.active == 0 || g_session.window == NULL || g_session.thread == NULL) {
        ReleaseSRWLockExclusive(&g_lock);
        return respond_error("DIND-HOST-CLOSE-002", "No active DIND surface exists.");
    }
    (void)PostMessageA(g_session.window, WM_CLOSE, 0u, 0);
    thread = g_session.thread;
    ReleaseSRWLockExclusive(&g_lock);

    if (WaitForSingleObject(thread, 8000u) != WAIT_OBJECT_0) {
        return respond_error("DIND-HOST-CLOSE-003", "Native window did not close before the timeout.");
    }
    AcquireSRWLockExclusive(&g_lock);
    g_session.active = 0;
    g_session.window = NULL;
    ReleaseSRWLockExclusive(&g_lock);
    (void)snprintf(g_response, sizeof(g_response),
        "{\"schema\":\"dind.native-ui.result.v1\",\"request_id\":\"%s\",\"status\":\"closed\",\"surface_id\":\"%s\",\"host_abi\":1}",
        request_id, DIND_SURFACE_ID);
    return g_response;
}

__declspec(dllexport) const char *__cdecl dind_host_submit_json(const char *request_json) {
    JsonParser parser;
    size_t root;
    size_t operation;
    if (!json_parse(request_json, &parser, &root) ||
        parser.tokens[root].kind != JSON_ARRAY ||
        parser.tokens[root].children != 7u ||
        !token_text_equals(&parser, array_item(&parser, root, 0u), "dind.native-ui.request.v1")) {
        return respond_error("DIND-HOST-REQUEST-001", "Malformed DIND native host request.");
    }
    operation = array_item(&parser, root, 2u);
    if (token_text_equals(&parser, operation, "surface.open")) return submit_open(&parser, root);
    if (token_text_equals(&parser, operation, "surface.close")) return submit_close(&parser, root);
    return respond_error("DIND-HOST-REQUEST-002", "Unsupported native host operation.");
}

__declspec(dllexport) const char *__cdecl dind_host_poll_json(const char *plan_id) {
    HostEvent event;
    char escaped_action[128];
    char escaped_message[1024];
    if (plan_id == NULL || strcmp(plan_id, "native-ui:" DIND_SURFACE_ID) != 0) {
        return g_empty_response;
    }
    AcquireSRWLockExclusive(&g_lock);
    if (g_session.event_count == 0u) {
        ReleaseSRWLockExclusive(&g_lock);
        return g_empty_response;
    }
    event = g_session.events[g_session.event_head];
    g_session.event_head = (g_session.event_head + 1u) % DIND_EVENT_CAPACITY;
    --g_session.event_count;
    ReleaseSRWLockExclusive(&g_lock);

    if (!json_escape(event.action_id, escaped_action, sizeof(escaped_action)) ||
        !json_escape(event.message, escaped_message, sizeof(escaped_message))) {
        return g_empty_response;
    }
    (void)snprintf(g_response, sizeof(g_response),
        "{\"schema\":\"dind.native-ui.event.v1\",\"surface_id\":\"%s\",\"sequence\":%llu,\"event\":\"%s\",\"target_id\":%lu,\"action_id\":\"%s\",\"message\":\"%s\",\"width\":0,\"height\":0,\"key_chord\":\"\"}",
        DIND_SURFACE_ID, (unsigned long long)event.sequence, event.event_name,
        (unsigned long)event.target_id, escaped_action, escaped_message);
    return g_response;
}

BOOL WINAPI DllMain(HINSTANCE instance, DWORD reason, LPVOID reserved) {
    (void)instance;
    (void)reserved;
    if (reason == DLL_PROCESS_DETACH) {
        if (g_session.window != NULL) (void)PostMessageA(g_session.window, WM_CLOSE, 0u, 0);
        if (g_session.thread != NULL) (void)CloseHandle(g_session.thread);
    }
    return TRUE;
}
