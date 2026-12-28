#include "animation_core.h"

#include <limits.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#if defined(_WIN32)
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <direct.h>
#else
#include <sys/stat.h>
#endif

#define PIXEL_COUNT ((size_t)DIND_CANVAS_PIXELS)
#define PIXEL_BYTES (PIXEL_COUNT * sizeof(uint32_t))
#define FILE_VERSION 1u
#define FILE_MAGIC "DINDANI1"

typedef struct {
    char magic[8];
    uint32_t version;
    uint32_t width;
    uint32_t height;
    uint32_t frame_count;
    uint32_t layer_count;
    uint32_t fps_numerator;
    uint32_t fps_denominator;
    uint32_t current_frame;
    uint32_t current_layer;
    uint32_t loop_start;
    uint32_t loop_end;
    uint32_t primary_color;
    uint32_t secondary_color;
    uint32_t previous_tint;
    uint32_t next_tint;
    uint32_t previous_onion_count;
    uint32_t next_onion_count;
    uint32_t onion_opacity_percent;
    uint32_t tool;
    uint32_t loop_enabled;
    uint32_t realtime;
    uint32_t onion_enabled;
    uint32_t grid_enabled;
    uint32_t safe_area_enabled;
    uint32_t camera_enabled;
    uint32_t flip_horizontal;
    uint32_t grouped;
    double zoom;
} FileHeader;

typedef struct {
    char name[32];
    uint8_t visible;
    uint8_t locked;
    uint8_t alpha_locked;
    uint8_t blend_mode;
    int32_t offset_x;
    int32_t offset_y;
    uint32_t group_id;
} FileLayer;

typedef struct {
    uint16_t exposure;
    uint16_t reserved;
} FileFrame;

#pragma pack(push, 1)
typedef struct {
    uint16_t type;
    uint32_t size;
    uint16_t reserved1;
    uint16_t reserved2;
    uint32_t offset;
} BmpFileHeader;
typedef struct {
    uint32_t size;
    int32_t width;
    int32_t height;
    uint16_t planes;
    uint16_t bits;
    uint32_t compression;
    uint32_t image_size;
    int32_t xppm;
    int32_t yppm;
    uint32_t colors;
    uint32_t important;
} BmpInfoHeader;
#pragma pack(pop)

struct DindAnimationSnapshot {
    DindAnimationState state;
};

static uint32_t alpha_of(uint32_t pixel) { return (pixel >> 24) & 255u; }
static uint32_t red_of(uint32_t pixel) { return (pixel >> 16) & 255u; }
static uint32_t green_of(uint32_t pixel) { return (pixel >> 8) & 255u; }
static uint32_t blue_of(uint32_t pixel) { return pixel & 255u; }

static uint32_t clamp_u32(uint32_t value, uint32_t low, uint32_t high) {
    return value < low ? low : (value > high ? high : value);
}

static int valid_utf8_path(const char *path) {
    return path != NULL && path[0] != '\0' && strlen(path) < 4096u;
}

static FILE *open_utf8_file(const char *path, const wchar_t *mode_wide,
                            const char *mode_ascii) {
#if defined(_WIN32)
    int needed;
    wchar_t *wide_path;
    FILE *stream = NULL;
    if (path == NULL) return NULL;
    needed = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, path, -1, NULL, 0);
    if (needed <= 0) return NULL;
    wide_path = (wchar_t *)malloc((size_t)needed * sizeof(wchar_t));
    if (wide_path == NULL) return NULL;
    if (MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, path, -1, wide_path, needed) > 0) {
        (void)_wfopen_s(&stream, wide_path, mode_wide);
    }
    free(wide_path);
    return stream;
#else
    (void)mode_wide;
    return fopen(path, mode_ascii);
#endif
}

static int replace_utf8_file(const char *temporary_path, const char *destination_path) {
#if defined(_WIN32)
    wchar_t temporary_wide[4096];
    wchar_t destination_wide[4096];
    if (MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, temporary_path, -1,
                            temporary_wide, (int)(sizeof(temporary_wide) / sizeof(temporary_wide[0]))) <= 0 ||
        MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, destination_path, -1,
                            destination_wide, (int)(sizeof(destination_wide) / sizeof(destination_wide[0]))) <= 0)
        return 0;
    return MoveFileExW(temporary_wide, destination_wide,
                       MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH) != 0;
#else
    return rename(temporary_path, destination_path) == 0;
#endif
}

static int ensure_utf8_directory(const char *path) {
#if defined(_WIN32)
    wchar_t wide_path[4096];
    DWORD attributes;
    if (MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, path, -1,
                            wide_path, (int)(sizeof(wide_path) / sizeof(wide_path[0]))) <= 0)
        return 0;
    if (_wmkdir(wide_path) == 0) return 1;
    attributes = GetFileAttributesW(wide_path);
    return attributes != INVALID_FILE_ATTRIBUTES &&
           (attributes & FILE_ATTRIBUTE_DIRECTORY) != 0u;
#else
    struct stat info;
    if (mkdir(path, 0775) == 0) return 1;
    return stat(path, &info) == 0 && S_ISDIR(info.st_mode);
#endif
}

static DindCel *cel_create(DindAnimationCore *core) {
    DindCel *cel;
    if (core->allocated_bytes > DIND_PROJECT_MEMORY_LIMIT - PIXEL_BYTES) return NULL;
    cel = (DindCel *)calloc(1u, sizeof(*cel));
    if (cel == NULL) return NULL;
    cel->pixels = (uint32_t *)calloc(PIXEL_COUNT, sizeof(uint32_t));
    if (cel->pixels == NULL) { free(cel); return NULL; }
    cel->references = 1u;
    cel->bytes = PIXEL_BYTES;
    core->allocated_bytes += PIXEL_BYTES;
    return cel;
}

static void cel_retain(DindCel *cel) {
    if (cel != NULL && cel->references < UINT32_MAX) ++cel->references;
}

static void cel_release(DindAnimationCore *core, DindCel *cel) {
    if (cel == NULL || cel->references == 0u) return;
    --cel->references;
    if (cel->references == 0u) {
        if (core->allocated_bytes >= cel->bytes) core->allocated_bytes -= cel->bytes;
        else core->allocated_bytes = 0u;
        free(cel->pixels);
        free(cel);
    }
}

static DindCel *cel_clone(DindAnimationCore *core, const DindCel *source) {
    DindCel *copy = cel_create(core);
    if (copy == NULL) return NULL;
    if (source != NULL) memcpy(copy->pixels, source->pixels, PIXEL_BYTES);
    return copy;
}

static void state_retain(DindAnimationState *state) {
    uint32_t f, l;
    for (f = 0u; f < state->frame_count; ++f)
        for (l = 0u; l < state->layer_count; ++l)
            cel_retain(state->frames[f].layers[l]);
}

static void state_release(DindAnimationCore *core, DindAnimationState *state) {
    uint32_t f, l;
    uint32_t frames = state->frame_count > DIND_MAX_FRAMES ? DIND_MAX_FRAMES : state->frame_count;
    uint32_t layers = state->layer_count > DIND_MAX_LAYERS ? DIND_MAX_LAYERS : state->layer_count;
    for (f = 0u; f < frames; ++f)
        for (l = 0u; l < layers; ++l) {
            cel_release(core, state->frames[f].layers[l]);
            state->frames[f].layers[l] = NULL;
        }
    memset(state, 0, sizeof(*state));
}

static void snapshot_release(DindAnimationCore *core, DindAnimationSnapshot *snapshot) {
    if (snapshot == NULL) return;
    state_release(core, &snapshot->state);
    free(snapshot);
}

static void clear_stack(DindAnimationCore *core,
                        DindAnimationSnapshot *stack[DIND_HISTORY_LIMIT],
                        size_t *count) {
    size_t i;
    for (i = 0u; i < *count; ++i) {
        snapshot_release(core, stack[i]);
        stack[i] = NULL;
    }
    *count = 0u;
}

static int push_snapshot(DindAnimationCore *core,
                         DindAnimationSnapshot *stack[DIND_HISTORY_LIMIT],
                         size_t *count) {
    DindAnimationSnapshot *snapshot = (DindAnimationSnapshot *)malloc(sizeof(*snapshot));
    size_t i;
    if (snapshot == NULL) return 0;
    snapshot->state = core->state;
    state_retain(&snapshot->state);
    if (*count == DIND_HISTORY_LIMIT) {
        snapshot_release(core, stack[0]);
        for (i = 1u; i < DIND_HISTORY_LIMIT; ++i) stack[i - 1u] = stack[i];
        stack[DIND_HISTORY_LIMIT - 1u] = NULL;
        *count = DIND_HISTORY_LIMIT - 1u;
    }
    stack[*count] = snapshot;
    ++(*count);
    return 1;
}

static int begin_mutation(DindAnimationCore *core) {
    if (core == NULL || !push_snapshot(core, core->undo, &core->undo_count)) return 0;
    clear_stack(core, core->redo, &core->redo_count);
    core->state.dirty = 1u;
    return 1;
}

static int restore_stack(DindAnimationCore *core,
                         DindAnimationSnapshot *from[DIND_HISTORY_LIMIT],
                         size_t *from_count,
                         DindAnimationSnapshot *to[DIND_HISTORY_LIMIT],
                         size_t *to_count) {
    DindAnimationSnapshot *snapshot;
    if (*from_count == 0u || !push_snapshot(core, to, to_count)) return 0;
    snapshot = from[--(*from_count)];
    from[*from_count] = NULL;
    state_release(core, &core->state);
    core->state = snapshot->state;
    memset(&snapshot->state, 0, sizeof(snapshot->state));
    free(snapshot);
    return 1;
}

static DindCel *writable_cel(DindAnimationCore *core, uint32_t frame, uint32_t layer) {
    DindCel *cel;
    if (frame >= core->state.frame_count || layer >= core->state.layer_count) return NULL;
    cel = core->state.frames[frame].layers[layer];
    if (cel == NULL) {
        cel = cel_create(core);
        if (cel != NULL) core->state.frames[frame].layers[layer] = cel;
        return cel;
    }
    if (cel->references > 1u) {
        DindCel *copy = cel_clone(core, cel);
        if (copy == NULL) return NULL;
        cel_release(core, cel);
        core->state.frames[frame].layers[layer] = copy;
        cel = copy;
    }
    return cel;
}

static size_t pixel_index(int x, int y) {
    return (size_t)y * (size_t)DIND_CANVAS_WIDTH + (size_t)x;
}

static int inside_canvas(int x, int y) {
    return x >= 0 && y >= 0 && x < (int)DIND_CANVAS_WIDTH && y < (int)DIND_CANVAS_HEIGHT;
}

static int selection_contains(const DindAnimationState *state, size_t index) {
    return (state->selection_mask[index >> 3u] & (uint8_t)(1u << (index & 7u))) != 0u;
}

static void selection_assign(uint8_t *mask, size_t index, int selected) {
    uint8_t bit = (uint8_t)(1u << (index & 7u));
    if (selected) mask[index >> 3u] |= bit;
    else mask[index >> 3u] &= (uint8_t)~bit;
}

static int point_in_polygon(double px, double py, const int *xs, const int *ys,
                            size_t count) {
    size_t i, j = count - 1u;
    int inside = 0;
    for (i = 0u; i < count; j = i++) {
        double xi = (double)xs[i], yi = (double)ys[i];
        double xj = (double)xs[j], yj = (double)ys[j];
        if (((yi > py) != (yj > py)) &&
            (px < (xj - xi) * (py - yi) / (yj - yi) + xi)) inside = !inside;
    }
    return inside;
}

static uint32_t blend_component(uint32_t source, uint32_t destination, uint32_t mode) {
    if (mode == DIND_BLEND_MULTIPLY) return (source * destination + 127u) / 255u;
    if (mode == DIND_BLEND_SCREEN) return 255u - (((255u - source) * (255u - destination) + 127u) / 255u);
    if (mode == DIND_BLEND_ADD) return source + destination > 255u ? 255u : source + destination;
    return source;
}

static uint32_t blend_pixel(uint32_t destination, uint32_t source, uint32_t mode) {
    uint32_t sa = alpha_of(source), da = alpha_of(destination);
    uint32_t inverse, oa, sr, sg, sb, dr, dg, db;
    uint32_t br, bg, bb, r, g, b;
    if (sa == 0u) return destination;
    if (da == 0u) mode = DIND_BLEND_NORMAL;
    inverse = 255u - sa;
    oa = sa + (da * inverse + 127u) / 255u;
    if (oa == 0u) return 0u;
    sr = red_of(source); sg = green_of(source); sb = blue_of(source);
    dr = red_of(destination); dg = green_of(destination); db = blue_of(destination);
    br = blend_component(sr, dr, mode);
    bg = blend_component(sg, dg, mode);
    bb = blend_component(sb, db, mode);
    r = (br * sa + dr * da * inverse / 255u + oa / 2u) / oa;
    g = (bg * sa + dg * da * inverse / 255u + oa / 2u) / oa;
    b = (bb * sa + db * da * inverse / 255u + oa / 2u) / oa;
    return (oa << 24) | (r << 16) | (g << 8) | b;
}

static void composite_cel(uint32_t *out, const DindCel *cel,
                          const DindLayer *layer, uint32_t tint,
                          uint32_t opacity, int use_tint) {
    uint32_t y;
    if (cel == NULL || cel->pixels == NULL || layer->visible == 0u) return;
    for (y = 0u; y < DIND_CANVAS_HEIGHT; ++y) {
        int sy = (int)y - layer->offset_y;
        uint32_t x;
        if (sy < 0 || sy >= (int)DIND_CANVAS_HEIGHT) continue;
        for (x = 0u; x < DIND_CANVAS_WIDTH; ++x) {
            int sx = (int)x - layer->offset_x;
            size_t destination_index, source_index;
            uint32_t source;
            if (sx < 0 || sx >= (int)DIND_CANVAS_WIDTH) continue;
            destination_index = pixel_index((int)x, (int)y);
            source_index = pixel_index(sx, sy);
            source = cel->pixels[source_index];
            if (use_tint) {
                uint32_t a = alpha_of(source) * opacity / 100u;
                source = (a << 24) | (tint & 0x00ffffffu);
            }
            out[destination_index] = blend_pixel(out[destination_index], source, layer->blend_mode);
        }
    }
}

static uint32_t sample_layer(const DindAnimationCore *core, uint32_t frame,
                             uint32_t layer, int x, int y) {
    const DindCel *cel;
    const DindLayer *meta;
    int sx, sy;
    if (frame >= core->state.frame_count || layer >= core->state.layer_count ||
        !inside_canvas(x, y)) return 0u;
    cel = core->state.frames[frame].layers[layer];
    meta = &core->state.layers[layer];
    if (cel == NULL || meta->visible == 0u) return 0u;
    sx = x - meta->offset_x;
    sy = y - meta->offset_y;
    return inside_canvas(sx, sy) ? cel->pixels[pixel_index(sx, sy)] : 0u;
}

static void draw_dot(DindAnimationCore *core, DindCel *cel, int x, int y) {
    int radius = core->state.tool == DIND_TOOL_BRUSH ? 3 : 0;
    int dy;
    if (core->state.tool == DIND_TOOL_ERASER &&
        core->state.layers[core->state.current_layer].alpha_locked != 0u) return;
    if (core->state.tool == DIND_TOOL_ERASER) {
        radius = 4;
        for (dy = -radius; dy <= radius; ++dy) {
            int dx;
            for (dx = -radius; dx <= radius; ++dx) {
                int px = x + dx, py = y + dy;
                if (inside_canvas(px, py) && dx * dx + dy * dy <= radius * radius)
                    cel->pixels[pixel_index(px, py)] = 0u;
            }
        }
        return;
    }
    for (dy = -radius; dy <= radius; ++dy) {
        int dx;
        for (dx = -radius; dx <= radius; ++dx) {
            int px = x + dx, py = y + dy;
            int distance = dx * dx + dy * dy;
            if (!inside_canvas(px, py) || distance > radius * radius) continue;
            if (core->state.selection_enabled &&
                !selection_contains(&core->state, pixel_index(px, py))) continue;
            if (core->state.layers[core->state.current_layer].alpha_locked &&
                alpha_of(cel->pixels[pixel_index(px, py)]) == 0u) continue;
            if (core->state.tool == DIND_TOOL_BRUSH && distance > (radius - 1) * (radius - 1)) {
                uint32_t old = cel->pixels[pixel_index(px, py)];
                uint32_t alpha = alpha_of(core->state.primary_color) / 2u;
                uint32_t source = (alpha << 24) | (core->state.primary_color & 0x00ffffffu);
                cel->pixels[pixel_index(px, py)] = blend_pixel(old, source, DIND_BLEND_NORMAL);
            } else {
                cel->pixels[pixel_index(px, py)] = core->state.primary_color;
            }
        }
    }
}

static void draw_line(DindAnimationCore *core, DindCel *cel,
                      int x0, int y0, int x1, int y1) {
    int dx = abs(x1 - x0), sx = x0 < x1 ? 1 : -1;
    int dy = -abs(y1 - y0), sy = y0 < y1 ? 1 : -1;
    int error = dx + dy;
    for (;;) {
        draw_dot(core, cel, x0, y0);
        if (x0 == x1 && y0 == y1) break;
        {
            int twice = 2 * error;
            if (twice >= dy) { error += dy; x0 += sx; }
            if (twice <= dx) { error += dx; y0 += sy; }
        }
    }
}

static int write_bmp(const char *path, const uint32_t *pixels) {
    FILE *file;
    BmpFileHeader file_header;
    BmpInfoHeader info_header;
    uint32_t y;
    if (!valid_utf8_path(path) || pixels == NULL) return 0;
    file = open_utf8_file(path, L"wb", "wb");
    if (file == NULL) return 0;
    memset(&file_header, 0, sizeof(file_header));
    memset(&info_header, 0, sizeof(info_header));
    file_header.type = 0x4d42u;
    file_header.offset = (uint32_t)(sizeof(file_header) + sizeof(info_header));
    file_header.size = file_header.offset + (uint32_t)PIXEL_BYTES;
    info_header.size = (uint32_t)sizeof(info_header);
    info_header.width = (int32_t)DIND_CANVAS_WIDTH;
    info_header.height = (int32_t)DIND_CANVAS_HEIGHT;
    info_header.planes = 1u;
    info_header.bits = 32u;
    info_header.compression = 0u;
    info_header.image_size = (uint32_t)PIXEL_BYTES;
    if (fwrite(&file_header, sizeof(file_header), 1u, file) != 1u ||
        fwrite(&info_header, sizeof(info_header), 1u, file) != 1u) {
        fclose(file);
        return 0;
    }
    for (y = 0u; y < DIND_CANVAS_HEIGHT; ++y) {
        const uint32_t *row = pixels + (size_t)(DIND_CANVAS_HEIGHT - 1u - y) * DIND_CANVAS_WIDTH;
        if (fwrite(row, sizeof(uint32_t), DIND_CANVAS_WIDTH, file) != DIND_CANVAS_WIDTH) {
            fclose(file);
            return 0;
        }
    }
    if (fclose(file) != 0) return 0;
    return 1;
}

void dind_animation_init(DindAnimationCore *core) {
    uint32_t i;
    if (core == NULL) return;
    memset(core, 0, sizeof(*core));
    core->state.frame_count = 24u;
    core->state.layer_count = 1u;
    core->state.current_frame = 0u;
    core->state.current_layer = 0u;
    core->state.fps_numerator = 24u;
    core->state.fps_denominator = 1u;
    core->state.loop_end = 23u;
    core->state.primary_color = 0xff111111u;
    core->state.secondary_color = 0xffffffffu;
    core->state.previous_tint = 0xffff4545u;
    core->state.next_tint = 0xff45d878u;
    core->state.previous_onion_count = 2u;
    core->state.next_onion_count = 2u;
    core->state.onion_opacity_percent = 35u;
    core->state.tool = DIND_TOOL_PENCIL;
    core->state.playback_direction = 1;
    core->state.zoom = 1.0;
    for (i = 0u; i < DIND_MAX_FRAMES; ++i) core->state.frames[i].exposure = 1u;
    (void)snprintf(core->state.layers[0].name, sizeof(core->state.layers[0].name), "Drawing 1");
    core->state.layers[0].visible = 1u;
    core->state.layers[0].blend_mode = DIND_BLEND_NORMAL;
}

void dind_animation_destroy(DindAnimationCore *core) {
    if (core == NULL) return;
    clear_stack(core, core->undo, &core->undo_count);
    clear_stack(core, core->redo, &core->redo_count);
    state_release(core, &core->state);
    memset(core, 0, sizeof(*core));
}

int dind_animation_validate(const DindAnimationCore *core) {
    const DindAnimationState *s;
    uint32_t f, l;
    if (core == NULL) return 0;
    s = &core->state;
    if (s->frame_count == 0u || s->frame_count > DIND_MAX_FRAMES ||
        s->layer_count == 0u || s->layer_count > DIND_MAX_LAYERS ||
        s->current_frame >= s->frame_count || s->current_layer >= s->layer_count ||
        s->fps_numerator == 0u || s->fps_denominator == 0u ||
        s->fps_numerator > 240000u || s->fps_denominator > 10000u ||
        s->fps_numerator < s->fps_denominator ||
        s->fps_numerator > s->fps_denominator * 240u ||
        s->loop_start > s->loop_end || s->loop_end >= s->frame_count ||
        s->previous_onion_count > 12u || s->next_onion_count > 12u ||
        s->onion_opacity_percent > 100u || s->tool > DIND_TOOL_ROTATE ||
        !isfinite(s->zoom) || s->zoom < 0.25 || s->zoom > 8.0 ||
        core->allocated_bytes > DIND_PROJECT_MEMORY_LIMIT) return 0;
    for (l = 0u; l < s->layer_count; ++l) {
        if (s->layers[l].blend_mode >= DIND_BLEND_COUNT ||
            memchr(s->layers[l].name, '\0', sizeof(s->layers[l].name)) == NULL) return 0;
    }
    for (f = 0u; f < s->frame_count; ++f) {
        if (s->frames[f].exposure == 0u || s->frames[f].exposure > 10000u) return 0;
        for (l = 0u; l < s->layer_count; ++l) {
            const DindCel *cel = s->frames[f].layers[l];
            if (cel != NULL && (cel->pixels == NULL || cel->bytes != PIXEL_BYTES ||
                               cel->references == 0u)) return 0;
        }
    }
    return 1;
}

int dind_animation_can_undo(const DindAnimationCore *core) { return core != NULL && core->undo_count > 0u; }
int dind_animation_can_redo(const DindAnimationCore *core) { return core != NULL && core->redo_count > 0u; }

int dind_animation_action_enabled(const DindAnimationCore *core, const char *action_id) {
    const DindAnimationState *s;
    if (core == NULL || action_id == NULL) return 0;
    s = &core->state;
    if (strcmp(action_id, "edit.undo") == 0) return dind_animation_can_undo(core);
    if (strcmp(action_id, "edit.redo") == 0) return dind_animation_can_redo(core);
    if (strcmp(action_id, "layer.delete") == 0) return s->layer_count > 1u;
    if (strcmp(action_id, "layer.merge_down") == 0) return s->current_layer > 0u;
    if (strcmp(action_id, "timeline.duplicate_frame") == 0) return s->frame_count < DIND_MAX_FRAMES;
    if (strcmp(action_id, "timeline.go_first_frame") == 0) return s->current_frame != 0u;
    if (strcmp(action_id, "timeline.go_last_frame") == 0) return s->current_frame + 1u != s->frame_count;
    if (strcmp(action_id, "timeline.step_next_frame") == 0) return s->current_frame + 1u < s->frame_count;
    if (strcmp(action_id, "timeline.step_prev_frame") == 0) return s->current_frame > 0u;
    if (strcmp(action_id, "drawing.clear_frame") == 0) return 1;
    return dind_animation_validate(core);
}

int dind_animation_action_active(const DindAnimationCore *core, const char *action_id) {
    const DindAnimationState *s;
    if (core == NULL || action_id == NULL) return 0;
    s = &core->state;
    if (strcmp(action_id, "onion.enable_toggle") == 0) return s->onion_enabled != 0u;
    if (strcmp(action_id, "timeline.loop_toggle") == 0) return s->loop_enabled != 0u;
    if (strcmp(action_id, "transport.realtime_toggle") == 0) return s->realtime != 0u;
    if (strcmp(action_id, "viewport.grid_toggle") == 0) return s->grid_enabled != 0u;
    if (strcmp(action_id, "viewport.safe_area_toggle") == 0) return s->safe_area_enabled != 0u;
    if (strcmp(action_id, "viewport.camera_toggle") == 0) return s->camera_enabled != 0u;
    if (strcmp(action_id, "viewport.flip_horizontal") == 0) return s->flip_horizontal != 0u;
    if (strcmp(action_id, "transport.play_forward") == 0) return s->playing && s->playback_direction > 0;
    if (strcmp(action_id, "transport.play_backward") == 0) return s->playing && s->playback_direction < 0;
    if (strcmp(action_id, "layer.visibility_toggle") == 0) return s->layers[s->current_layer].visible != 0u;
    if (strcmp(action_id, "layer.lock_toggle") == 0) return s->layers[s->current_layer].locked != 0u;
    if (strcmp(action_id, "layer.alpha_lock") == 0) return s->layers[s->current_layer].alpha_locked != 0u;
    return 0;
}

static int duplicate_frame(DindAnimationCore *core) {
    DindFrame copy;
    uint32_t l, f;
    if (core->state.frame_count >= DIND_MAX_FRAMES || !begin_mutation(core)) return 0;
    copy = core->state.frames[core->state.current_frame];
    for (l = 0u; l < core->state.layer_count; ++l) cel_retain(copy.layers[l]);
    f = core->state.current_frame + 1u;
    memmove(&core->state.frames[f + 1u], &core->state.frames[f],
            (size_t)(core->state.frame_count - f) * sizeof(DindFrame));
    core->state.frames[f] = copy;
    ++core->state.frame_count;
    ++core->state.current_frame;
    if (core->state.loop_end + 1u < core->state.frame_count) ++core->state.loop_end;
    return 1;
}

static int clear_frame(DindAnimationCore *core) {
    uint32_t layer;
    DindCel *cel;
    if (core == NULL || core->state.layers[core->state.current_layer].locked ||
        !begin_mutation(core)) return 0;
    layer = core->state.current_layer;
    cel = writable_cel(core, core->state.current_frame, layer);
    if (cel == NULL) return 0;
    memset(cel->pixels, 0, PIXEL_BYTES);
    return 1;
}

static int add_layer(DindAnimationCore *core) {
    uint32_t index;
    if (core->state.layer_count >= DIND_MAX_LAYERS || !begin_mutation(core)) return 0;
    index = core->state.layer_count++;
    memset(&core->state.layers[index], 0, sizeof(DindLayer));
    core->state.layers[index].visible = 1u;
    core->state.layers[index].blend_mode = DIND_BLEND_NORMAL;
    (void)snprintf(core->state.layers[index].name, sizeof(core->state.layers[index].name),
                   "Drawing %u", index + 1u);
    core->state.current_layer = index;
    return 1;
}

static int delete_layer(DindAnimationCore *core) {
    uint32_t f, l, selected;
    if (core->state.layer_count <= 1u || !begin_mutation(core)) return 0;
    selected = core->state.current_layer;
    for (f = 0u; f < core->state.frame_count; ++f) {
        cel_release(core, core->state.frames[f].layers[selected]);
        for (l = selected + 1u; l < core->state.layer_count; ++l)
            core->state.frames[f].layers[l - 1u] = core->state.frames[f].layers[l];
        core->state.frames[f].layers[core->state.layer_count - 1u] = NULL;
    }
    for (l = selected + 1u; l < core->state.layer_count; ++l)
        core->state.layers[l - 1u] = core->state.layers[l];
    --core->state.layer_count;
    memset(&core->state.layers[core->state.layer_count], 0, sizeof(DindLayer));
    core->state.current_layer = selected == 0u ? 0u : selected - 1u;
    return 1;
}

static int merge_layer_down(DindAnimationCore *core) {
    uint32_t f, l, selected;
    if (core->state.current_layer == 0u || !begin_mutation(core)) return 0;
    selected = core->state.current_layer;
    for (f = 0u; f < core->state.frame_count; ++f) {
        DindCel *source = core->state.frames[f].layers[selected];
        if (source != NULL) {
            DindCel *target = writable_cel(core, f, selected - 1u);
            size_t i;
            if (target == NULL) {
                (void)restore_stack(core, core->undo, &core->undo_count,
                                    core->redo, &core->redo_count);
                return 0;
            }
            if (core->state.layers[selected].visible) {
                for (i = 0u; i < PIXEL_COUNT; ++i)
                    target->pixels[i] = blend_pixel(target->pixels[i], source->pixels[i],
                                                    core->state.layers[selected].blend_mode);
            }
        }
        cel_release(core, core->state.frames[f].layers[selected]);
        for (l = selected + 1u; l < core->state.layer_count; ++l)
            core->state.frames[f].layers[l - 1u] = core->state.frames[f].layers[l];
        core->state.frames[f].layers[core->state.layer_count - 1u] = NULL;
    }
    for (l = selected + 1u; l < core->state.layer_count; ++l)
        core->state.layers[l - 1u] = core->state.layers[l];
    --core->state.layer_count;
    memset(&core->state.layers[core->state.layer_count], 0, sizeof(DindLayer));
    core->state.current_layer = selected - 1u;
    return 1;
}

int dind_animation_dispatch(DindAnimationCore *core, const char *action_id) {
    DindAnimationState *s;
    if (core == NULL || action_id == NULL || !dind_animation_validate(core)) return -1;
    s = &core->state;

    if (strcmp(action_id, "transport.play_forward") == 0) {
        if (s->playing && s->playback_direction > 0) s->playing = 0u;
        else { s->playing = 1u; s->playback_direction = 1; }
    } else if (strcmp(action_id, "transport.play_backward") == 0) {
        if (s->playing && s->playback_direction < 0) s->playing = 0u;
        else { s->playing = 1u; s->playback_direction = -1; }
    } else if (strcmp(action_id, "timeline.step_next_frame") == 0) {
        s->playing = 0u; if (s->current_frame + 1u < s->frame_count) ++s->current_frame;
    } else if (strcmp(action_id, "timeline.step_prev_frame") == 0) {
        s->playing = 0u; if (s->current_frame > 0u) --s->current_frame;
    } else if (strcmp(action_id, "timeline.go_first_frame") == 0) {
        s->playing = 0u; s->current_frame = 0u;
    } else if (strcmp(action_id, "timeline.go_last_frame") == 0) {
        s->playing = 0u; s->current_frame = s->frame_count - 1u;
    } else if (strcmp(action_id, "timeline.loop_toggle") == 0) {
        s->loop_enabled = !s->loop_enabled;
    } else if (strcmp(action_id, "transport.realtime_toggle") == 0) {
        s->realtime = !s->realtime;
    } else if (strcmp(action_id, "onion.enable_toggle") == 0) {
        s->onion_enabled = !s->onion_enabled;
    } else if (strcmp(action_id, "onion.previous_count_decrease") == 0) {
        if (s->previous_onion_count > 0u) --s->previous_onion_count;
    } else if (strcmp(action_id, "onion.next_count_increase") == 0) {
        s->next_onion_count = clamp_u32(s->next_onion_count + 1u, 0u, 12u);
    } else if (strcmp(action_id, "onion.opacity_decrease") == 0) {
        s->onion_opacity_percent = s->onion_opacity_percent >= 5u ? s->onion_opacity_percent - 5u : 0u;
    } else if (strcmp(action_id, "onion.opacity_increase") == 0) {
        s->onion_opacity_percent = clamp_u32(s->onion_opacity_percent + 5u, 0u, 100u);
    } else if (strcmp(action_id, "onion.tint_previous") == 0 ||
               strcmp(action_id, "onion.tint_next") == 0 ||
               strcmp(action_id, "color.primary_pick") == 0 ||
               strcmp(action_id, "color.secondary_pick") == 0) {
        return 1;
    } else if (strcmp(action_id, "timeline.hold_frame") == 0) {
        static const uint16_t holds[] = {1u, 2u, 3u, 4u, 6u, 8u};
        if (!begin_mutation(core)) return -1;
        s->hold_cycle_index = (s->hold_cycle_index + 1u) % 6u;
        s->frames[s->current_frame].exposure = holds[s->hold_cycle_index];
    } else if (strcmp(action_id, "timeline.duplicate_frame") == 0) {
        return duplicate_frame(core) ? 0 : -1;
    } else if (strcmp(action_id, "drawing.clear_frame") == 0) {
        return clear_frame(core) ? 0 : -1;
    } else if (strcmp(action_id, "tool.pencil") == 0) s->tool = DIND_TOOL_PENCIL;
    else if (strcmp(action_id, "tool.brush") == 0) s->tool = DIND_TOOL_BRUSH;
    else if (strcmp(action_id, "tool.eraser") == 0) s->tool = DIND_TOOL_ERASER;
    else if (strcmp(action_id, "tool.fill") == 0) s->tool = DIND_TOOL_FILL;
    else if (strcmp(action_id, "tool.line") == 0) s->tool = DIND_TOOL_LINE;
    else if (strcmp(action_id, "tool.select_rect") == 0) s->tool = DIND_TOOL_RECT;
    else if (strcmp(action_id, "tool.select_lasso") == 0) s->tool = DIND_TOOL_LASSO;
    else if (strcmp(action_id, "tool.move") == 0) s->tool = DIND_TOOL_MOVE;
    else if (strcmp(action_id, "tool.rotate") == 0) s->tool = DIND_TOOL_ROTATE;
    else if (strcmp(action_id, "color.swap") == 0) {
        uint32_t swap = s->primary_color; s->primary_color = s->secondary_color; s->secondary_color = swap;
    } else if (strcmp(action_id, "layer.add") == 0) {
        return add_layer(core) ? 0 : -1;
    } else if (strcmp(action_id, "layer.delete") == 0) {
        return delete_layer(core) ? 0 : -1;
    } else if (strcmp(action_id, "layer.merge_down") == 0) {
        return merge_layer_down(core) ? 0 : -1;
    } else if (strcmp(action_id, "layer.visibility_toggle") == 0) {
        if (!begin_mutation(core)) return -1;
        s->layers[s->current_layer].visible = !s->layers[s->current_layer].visible;
    } else if (strcmp(action_id, "layer.lock_toggle") == 0) {
        if (!begin_mutation(core)) return -1;
        s->layers[s->current_layer].locked = !s->layers[s->current_layer].locked;
    } else if (strcmp(action_id, "layer.alpha_lock") == 0) {
        if (!begin_mutation(core)) return -1;
        s->layers[s->current_layer].alpha_locked = !s->layers[s->current_layer].alpha_locked;
    } else if (strcmp(action_id, "layer.blend_mode_cycle") == 0) {
        if (!begin_mutation(core)) return -1;
        s->layers[s->current_layer].blend_mode =
            (uint8_t)((s->layers[s->current_layer].blend_mode + 1u) % DIND_BLEND_COUNT);
    } else if (strcmp(action_id, "layer.group_toggle") == 0) {
        if (!begin_mutation(core)) return -1;
        if (s->layers[s->current_layer].group_id != 0u) s->layers[s->current_layer].group_id = 0u;
        else s->layers[s->current_layer].group_id = s->current_layer + 1u;
        s->grouped = s->layers[s->current_layer].group_id != 0u;
    } else if (strcmp(action_id, "edit.undo") == 0) {
        return restore_stack(core, core->undo, &core->undo_count, core->redo, &core->redo_count) ? 0 : -1;
    } else if (strcmp(action_id, "edit.redo") == 0) {
        return restore_stack(core, core->redo, &core->redo_count, core->undo, &core->undo_count) ? 0 : -1;
    } else if (strcmp(action_id, "project.save") == 0 ||
               strcmp(action_id, "export.sequence") == 0 ||
               strcmp(action_id, "export.video") == 0) {
        return 1;
    } else if (strcmp(action_id, "viewport.grid_toggle") == 0) s->grid_enabled = !s->grid_enabled;
    else if (strcmp(action_id, "viewport.safe_area_toggle") == 0) s->safe_area_enabled = !s->safe_area_enabled;
    else if (strcmp(action_id, "viewport.camera_toggle") == 0) s->camera_enabled = !s->camera_enabled;
    else if (strcmp(action_id, "viewport.flip_horizontal") == 0) s->flip_horizontal = !s->flip_horizontal;
    else if (strcmp(action_id, "viewport.zoom_in") == 0) s->zoom = s->zoom < 8.0 ? s->zoom * 1.2 : 8.0;
    else if (strcmp(action_id, "viewport.zoom_out") == 0) s->zoom = s->zoom > 0.25 ? s->zoom / 1.2 : 0.25;
    else if (strcmp(action_id, "viewport.fit_to_screen") == 0) s->zoom = 1.0;
    else return -1;
    return 0;
}

int dind_animation_tick(DindAnimationCore *core) {
    uint32_t next;
    if (core == NULL || !core->state.playing) return 0;
    if (core->state.playback_ticks_remaining > 1u) {
        --core->state.playback_ticks_remaining;
        return 1;
    }
    core->state.playback_ticks_remaining = core->state.frames[core->state.current_frame].exposure;
    if (core->state.playback_direction > 0) {
        next = core->state.current_frame + 1u;
        if (core->state.loop_enabled && next > core->state.loop_end) next = core->state.loop_start;
        else if (next >= core->state.frame_count) {
            core->state.playing = 0u;
            return 0;
        }
    } else {
        if (core->state.current_frame == 0u) {
            if (core->state.loop_enabled) next = core->state.loop_end;
            else { core->state.playing = 0u; return 0; }
        } else next = core->state.current_frame - 1u;
        if (core->state.loop_enabled && next < core->state.loop_start) next = core->state.loop_end;
    }
    core->state.current_frame = next;
    core->state.playback_ticks_remaining = core->state.frames[next].exposure;
    return 1;
}

void dind_animation_set_color(DindAnimationCore *core, int secondary, uint32_t rgb) {
    if (core == NULL) return;
    if (secondary) core->state.secondary_color = 0xff000000u | (rgb & 0x00ffffffu);
    else core->state.primary_color = 0xff000000u | (rgb & 0x00ffffffu);
}

void dind_animation_set_onion_tint(DindAnimationCore *core, int next, uint32_t rgb) {
    if (core == NULL) return;
    if (next) core->state.next_tint = 0xff000000u | (rgb & 0x00ffffffu);
    else core->state.previous_tint = 0xff000000u | (rgb & 0x00ffffffu);
}

int dind_animation_begin_stroke(DindAnimationCore *core) {
    if (core == NULL || core->state.layers[core->state.current_layer].locked) return 0;
    return begin_mutation(core);
}

int dind_animation_draw_segment(DindAnimationCore *core, int x1, int y1, int x2, int y2) {
    DindCel *cel;
    if (core == NULL || core->state.layers[core->state.current_layer].locked) return 0;
    cel = writable_cel(core, core->state.current_frame, core->state.current_layer);
    if (cel == NULL) return 0;
    if (core->state.tool == DIND_TOOL_RECT) {
        draw_line(core, cel, x1, y1, x2, y1); draw_line(core, cel, x2, y1, x2, y2);
        draw_line(core, cel, x2, y2, x1, y2); draw_line(core, cel, x1, y2, x1, y1);
    } else if (core->state.tool == DIND_TOOL_LINE || core->state.tool == DIND_TOOL_PENCIL ||
               core->state.tool == DIND_TOOL_BRUSH || core->state.tool == DIND_TOOL_ERASER) {
        draw_line(core, cel, x1, y1, x2, y2);
    }
    return 1;
}

void dind_animation_end_stroke(DindAnimationCore *core) { (void)core; }

int dind_animation_fill(DindAnimationCore *core, int x, int y) {
    DindCel *cel;
    uint32_t *stack;
    size_t top = 0u;
    uint32_t target, replacement;
    if (core == NULL || !inside_canvas(x, y) ||
        core->state.layers[core->state.current_layer].locked) return 0;
    target = core->state.frames[core->state.current_frame].layers[core->state.current_layer] != NULL ?
             core->state.frames[core->state.current_frame].layers[core->state.current_layer]->pixels[pixel_index(x, y)] : 0u;
    if (core->state.layers[core->state.current_layer].alpha_locked && alpha_of(target) == 0u) return 0;
    if (core->state.selection_enabled &&
        !selection_contains(&core->state, pixel_index(x, y))) return 0;
    replacement = core->state.primary_color;
    if (target == replacement) return 1;
    stack = (uint32_t *)malloc(PIXEL_COUNT * sizeof(uint32_t));
    if (stack == NULL) return 0;
    if (!begin_mutation(core)) { free(stack); return 0; }
    cel = writable_cel(core, core->state.current_frame, core->state.current_layer);
    if (cel == NULL) { free(stack); return 0; }
    /* Mark on enqueue: each pixel enters the bounded stack at most once. */
    {
        uint32_t first = (uint32_t)pixel_index(x, y);
        cel->pixels[first] = replacement;
        stack[top++] = first;
    }
    while (top > 0u) {
        uint32_t index = stack[--top];
        int px = (int)(index % DIND_CANVAS_WIDTH);
        int py = (int)(index / DIND_CANVAS_WIDTH);
        uint32_t neighbors[4];
        size_t count = 0u, i;
        if (px > 0) neighbors[count++] = index - 1u;
        if (px + 1 < (int)DIND_CANVAS_WIDTH) neighbors[count++] = index + 1u;
        if (py > 0) neighbors[count++] = index - DIND_CANVAS_WIDTH;
        if (py + 1 < (int)DIND_CANVAS_HEIGHT) neighbors[count++] = index + DIND_CANVAS_WIDTH;
        for (i = 0u; i < count; ++i) {
            uint32_t neighbor = neighbors[i];
            if (cel->pixels[neighbor] == target &&
                (!core->state.selection_enabled || selection_contains(&core->state, neighbor)) &&
                (!core->state.layers[core->state.current_layer].alpha_locked ||
                 alpha_of(cel->pixels[neighbor]) != 0u)) {
                cel->pixels[neighbor] = replacement;
                stack[top++] = neighbor;
            }
        }
    }
    free(stack);
    return 1;
}

int dind_animation_set_selection(DindAnimationCore *core, int left, int top,
                                 int right, int bottom) {
    int x, y;
    if (core == NULL) return 0;
    if (left > right) { int t = left; left = right; right = t; }
    if (top > bottom) { int t = top; top = bottom; bottom = t; }
    left = left < 0 ? 0 : left; top = top < 0 ? 0 : top;
    right = right >= (int)DIND_CANVAS_WIDTH ? (int)DIND_CANVAS_WIDTH - 1 : right;
    bottom = bottom >= (int)DIND_CANVAS_HEIGHT ? (int)DIND_CANVAS_HEIGHT - 1 : bottom;
    if (left > right || top > bottom) return 0;
    memset(core->state.selection_mask, 0, sizeof(core->state.selection_mask));
    for (y = top; y <= bottom; ++y)
        for (x = left; x <= right; ++x)
            selection_assign(core->state.selection_mask, pixel_index(x, y), 1);
    core->state.selection_enabled = 1u;
    core->state.selection_left = left; core->state.selection_top = top;
    core->state.selection_right = right; core->state.selection_bottom = bottom;
    return 1;
}

int dind_animation_set_lasso_selection(DindAnimationCore *core,
                                       const int *x_points, const int *y_points,
                                       size_t point_count) {
    size_t i;
    int left = (int)DIND_CANVAS_WIDTH - 1, top = (int)DIND_CANVAS_HEIGHT - 1;
    int right = 0, bottom = 0;
    size_t selected = 0u;
    int x, y;
    if (core == NULL || x_points == NULL || y_points == NULL ||
        point_count < 3u || point_count > 4096u) return 0;
    for (i = 0u; i < point_count; ++i) {
        if (!inside_canvas(x_points[i], y_points[i])) return 0;
        if (x_points[i] < left) left = x_points[i];
        if (x_points[i] > right) right = x_points[i];
        if (y_points[i] < top) top = y_points[i];
        if (y_points[i] > bottom) bottom = y_points[i];
    }
    memset(core->state.selection_mask, 0, sizeof(core->state.selection_mask));
    for (y = top; y <= bottom; ++y) {
        for (x = left; x <= right; ++x) {
            if (point_in_polygon((double)x + 0.5, (double)y + 0.5,
                                 x_points, y_points, point_count)) {
                selection_assign(core->state.selection_mask, pixel_index(x, y), 1);
                ++selected;
            }
        }
    }
    if (selected == 0u) {
        core->state.selection_enabled = 0u;
        return 0;
    }
    core->state.selection_enabled = 1u;
    core->state.selection_left = left; core->state.selection_top = top;
    core->state.selection_right = right; core->state.selection_bottom = bottom;
    return 1;
}

int dind_animation_move_layer(DindAnimationCore *core, int dx, int dy) {
    DindLayer *layer;
    int64_t next_x, next_y;
    if (core == NULL || core->state.layers[core->state.current_layer].locked) return 0;
    if (dx == 0 && dy == 0) return 1;
    layer = &core->state.layers[core->state.current_layer];
    if (!core->state.selection_enabled) {
        if (!begin_mutation(core)) return 0;
        next_x = (int64_t)layer->offset_x + (int64_t)dx;
        next_y = (int64_t)layer->offset_y + (int64_t)dy;
        if (next_x < -32768) next_x = -32768;
        if (next_x > 32767) next_x = 32767;
        if (next_y < -32768) next_y = -32768;
        if (next_y > 32767) next_y = 32767;
        layer->offset_x = (int32_t)next_x;
        layer->offset_y = (int32_t)next_y;
        return 1;
    } else {
        uint32_t *moved_pixels = (uint32_t *)calloc(PIXEL_COUNT, sizeof(uint32_t));
        uint8_t *moved_mask = (uint8_t *)calloc(sizeof(core->state.selection_mask), 1u);
        DindCel *cel;
        int x, y;
        if (moved_pixels == NULL || moved_mask == NULL) {
            free(moved_pixels); free(moved_mask); return 0;
        }
        if (!begin_mutation(core)) { free(moved_pixels); free(moved_mask); return 0; }
        cel = writable_cel(core, core->state.current_frame, core->state.current_layer);
        if (cel == NULL) { free(moved_pixels); free(moved_mask); return 0; }
        for (y = core->state.selection_top; y <= core->state.selection_bottom; ++y) {
            for (x = core->state.selection_left; x <= core->state.selection_right; ++x) {
                size_t source_index = pixel_index(x, y);
                int nx, ny;
                if (!selection_contains(&core->state, source_index)) continue;
                nx = x + dx; ny = y + dy;
                if (!inside_canvas(nx, ny)) continue;
                moved_pixels[pixel_index(nx, ny)] = cel->pixels[source_index];
                selection_assign(moved_mask, pixel_index(nx, ny), 1);
            }
        }
        for (y = core->state.selection_top; y <= core->state.selection_bottom; ++y)
            for (x = core->state.selection_left; x <= core->state.selection_right; ++x)
                if (selection_contains(&core->state, pixel_index(x, y)))
                    cel->pixels[pixel_index(x, y)] = 0u;
        for (y = 0; y < (int)DIND_CANVAS_HEIGHT; ++y)
            for (x = 0; x < (int)DIND_CANVAS_WIDTH; ++x)
                if (selection_contains((const DindAnimationState *)&(DindAnimationState){
                        .selection_mask = {0}}, pixel_index(x, y))) { /* no-op: destination loop below */ }
        for (y = core->state.selection_top; y <= core->state.selection_bottom; ++y) {
            for (x = core->state.selection_left; x <= core->state.selection_right; ++x) {
                int nx = x + dx, ny = y + dy;
                if (inside_canvas(nx, ny) &&
                    (moved_mask[pixel_index(nx, ny) >> 3u] &
                     (uint8_t)(1u << (pixel_index(nx, ny) & 7u))) != 0u) {
                    /* Assigned in the following full mask pass. */
                }
            }
        }
        for (y = 0; y < (int)DIND_CANVAS_HEIGHT; ++y) {
            for (x = 0; x < (int)DIND_CANVAS_WIDTH; ++x) {
                size_t index = pixel_index(x, y);
                if ((moved_mask[index >> 3u] & (uint8_t)(1u << (index & 7u))) != 0u)
                    cel->pixels[index] = moved_pixels[index];
            }
        }
        memcpy(core->state.selection_mask, moved_mask, sizeof(core->state.selection_mask));
        core->state.selection_left += dx; core->state.selection_right += dx;
        core->state.selection_top += dy; core->state.selection_bottom += dy;
        if (core->state.selection_left < 0) core->state.selection_left = 0;
        if (core->state.selection_top < 0) core->state.selection_top = 0;
        if (core->state.selection_right >= (int)DIND_CANVAS_WIDTH) core->state.selection_right = (int)DIND_CANVAS_WIDTH - 1;
        if (core->state.selection_bottom >= (int)DIND_CANVAS_HEIGHT) core->state.selection_bottom = (int)DIND_CANVAS_HEIGHT - 1;
        free(moved_pixels); free(moved_mask);
        return 1;
    }
}

int dind_animation_rotate_layer(DindAnimationCore *core) {
    DindCel *cel;
    int left, top, right, bottom, width, height, x, y;
    uint32_t *rotated;
    uint8_t *rotated_mask;
    if (core == NULL || core->state.layers[core->state.current_layer].locked) return 0;
    if (!core->state.selection_enabled &&
        !dind_animation_set_selection(core, 0, 0,
                                      (int)DIND_CANVAS_WIDTH - 1,
                                      (int)DIND_CANVAS_HEIGHT - 1)) return 0;
    left = core->state.selection_left;
    top = core->state.selection_top;
    right = core->state.selection_right;
    bottom = core->state.selection_bottom;
    width = right - left + 1;
    height = bottom - top + 1;
    if (width <= 0 || height <= 0) return 0;
    rotated = (uint32_t *)calloc(PIXEL_COUNT, sizeof(uint32_t));
    rotated_mask = (uint8_t *)calloc(sizeof(core->state.selection_mask), 1u);
    if (rotated == NULL || rotated_mask == NULL || !begin_mutation(core)) {
        free(rotated); free(rotated_mask); return 0;
    }
    cel = writable_cel(core, core->state.current_frame, core->state.current_layer);
    if (cel == NULL) { free(rotated); free(rotated_mask); return 0; }
    for (y = top; y <= bottom; ++y) {
        for (x = left; x <= right; ++x) {
            size_t source_index = pixel_index(x, y);
            int destination_x, destination_y;
            if (!selection_contains(&core->state, source_index)) continue;
            destination_x = (int)(((double)width - 1.0) / 2.0 +
                                  ((double)(y - top) - ((double)height - 1.0) / 2.0) + 0.5);
            destination_y = (int)(((double)height - 1.0) / 2.0 -
                                  ((double)(x - left) - ((double)width - 1.0) / 2.0) + 0.5);
            if (destination_x < 0 || destination_y < 0 ||
                destination_x >= width || destination_y >= height) continue;
            {
                int nx = left + destination_x, ny = top + destination_y;
                size_t destination_index = pixel_index(nx, ny);
                rotated[destination_index] = cel->pixels[source_index];
                selection_assign(rotated_mask, destination_index, 1);
            }
        }
    }
    for (y = top; y <= bottom; ++y)
        for (x = left; x <= right; ++x)
            if (selection_contains(&core->state, pixel_index(x, y)))
                cel->pixels[pixel_index(x, y)] = 0u;
    for (y = top; y <= bottom; ++y)
        for (x = left; x <= right; ++x)
            if ((rotated_mask[pixel_index(x, y) >> 3u] &
                 (uint8_t)(1u << (pixel_index(x, y) & 7u))) != 0u)
                cel->pixels[pixel_index(x, y)] = rotated[pixel_index(x, y)];
    memcpy(core->state.selection_mask, rotated_mask, sizeof(core->state.selection_mask));
    free(rotated);
    free(rotated_mask);
    return 1;
}

int dind_animation_compose_frame(const DindAnimationCore *core, uint32_t frame_index,
                                 uint32_t *output_pixels) {
    uint32_t l;
    if (core == NULL || output_pixels == NULL || frame_index >= core->state.frame_count) return 0;
    memset(output_pixels, 0, PIXEL_BYTES);
    for (l = 0u; l < core->state.layer_count; ++l)
        composite_cel(output_pixels, core->state.frames[frame_index].layers[l],
                      &core->state.layers[l], 0u, 100u, 0);
    return 1;
}

int dind_animation_compose_view(const DindAnimationCore *core, uint32_t *output_pixels) {
    uint32_t frame, layer;
    if (core == NULL || output_pixels == NULL) return 0;
    memset(output_pixels, 0, PIXEL_BYTES);
    if (core->state.onion_enabled) {
        for (frame = core->state.current_frame; frame > 0u &&
             core->state.current_frame - frame < core->state.previous_onion_count; ) {
            --frame;
            for (layer = 0u; layer < core->state.layer_count; ++layer)
                composite_cel(output_pixels, core->state.frames[frame].layers[layer],
                              &core->state.layers[layer], core->state.previous_tint,
                              core->state.onion_opacity_percent, 1);
        }
        for (frame = core->state.current_frame + 1u; frame < core->state.frame_count &&
             frame - core->state.current_frame <= core->state.next_onion_count; ++frame) {
            for (layer = 0u; layer < core->state.layer_count; ++layer)
                composite_cel(output_pixels, core->state.frames[frame].layers[layer],
                              &core->state.layers[layer], core->state.next_tint,
                              core->state.onion_opacity_percent, 1);
        }
    }
    for (layer = 0u; layer < core->state.layer_count; ++layer)
        composite_cel(output_pixels, core->state.frames[core->state.current_frame].layers[layer],
                      &core->state.layers[layer], 0u, 100u, 0);
    if (core->state.flip_horizontal) {
        uint32_t y;
        for (y = 0u; y < DIND_CANVAS_HEIGHT; ++y) {
            uint32_t x;
            for (x = 0u; x < DIND_CANVAS_WIDTH / 2u; ++x) {
                size_t a = pixel_index((int)x, (int)y);
                size_t b = pixel_index((int)(DIND_CANVAS_WIDTH - 1u - x), (int)y);
                uint32_t temp = output_pixels[a]; output_pixels[a] = output_pixels[b]; output_pixels[b] = temp;
            }
        }
    }
    return 1;
}

int dind_animation_save(const DindAnimationCore *core, const char *utf8_path) {
    FileHeader header;
    FileLayer layers[DIND_MAX_LAYERS];
    char temporary[4096];
    FILE *file;
    uint32_t f, l;
    if (!dind_animation_validate(core) || !valid_utf8_path(utf8_path) ||
        strlen(utf8_path) + 5u >= sizeof(temporary)) return 0;
    (void)snprintf(temporary, sizeof(temporary), "%s.tmp", utf8_path);
    file = open_utf8_file(temporary, L"wb", "wb");
    if (file == NULL) return 0;
    memset(&header, 0, sizeof(header));
    memcpy(header.magic, FILE_MAGIC, 8u);
    header.version = FILE_VERSION; header.width = DIND_CANVAS_WIDTH; header.height = DIND_CANVAS_HEIGHT;
    header.frame_count = core->state.frame_count; header.layer_count = core->state.layer_count;
    header.fps_numerator = core->state.fps_numerator; header.fps_denominator = core->state.fps_denominator;
    header.current_frame = core->state.current_frame; header.current_layer = core->state.current_layer;
    header.loop_start = core->state.loop_start; header.loop_end = core->state.loop_end;
    header.primary_color = core->state.primary_color; header.secondary_color = core->state.secondary_color;
    header.previous_tint = core->state.previous_tint; header.next_tint = core->state.next_tint;
    header.previous_onion_count = core->state.previous_onion_count; header.next_onion_count = core->state.next_onion_count;
    header.onion_opacity_percent = core->state.onion_opacity_percent; header.tool = core->state.tool;
    header.loop_enabled = core->state.loop_enabled; header.realtime = core->state.realtime;
    header.onion_enabled = core->state.onion_enabled; header.grid_enabled = core->state.grid_enabled;
    header.safe_area_enabled = core->state.safe_area_enabled; header.camera_enabled = core->state.camera_enabled;
    header.flip_horizontal = core->state.flip_horizontal; header.grouped = core->state.grouped; header.zoom = core->state.zoom;
    memset(layers, 0, sizeof(layers));
    for (l = 0u; l < core->state.layer_count; ++l) {
        memcpy(layers[l].name, core->state.layers[l].name, sizeof(layers[l].name));
        layers[l].visible = core->state.layers[l].visible; layers[l].locked = core->state.layers[l].locked;
        layers[l].alpha_locked = core->state.layers[l].alpha_locked; layers[l].blend_mode = core->state.layers[l].blend_mode;
        layers[l].offset_x = core->state.layers[l].offset_x; layers[l].offset_y = core->state.layers[l].offset_y;
        layers[l].group_id = core->state.layers[l].group_id;
    }
    if (fwrite(&header, sizeof(header), 1u, file) != 1u ||
        fwrite(layers, sizeof(FileLayer), core->state.layer_count, file) != core->state.layer_count) goto fail;
    for (f = 0u; f < core->state.frame_count; ++f) {
        FileFrame frame = {core->state.frames[f].exposure, 0u};
        if (fwrite(&frame, sizeof(frame), 1u, file) != 1u) goto fail;
        for (l = 0u; l < core->state.layer_count; ++l) {
            uint8_t present = core->state.frames[f].layers[l] != NULL ? 1u : 0u;
            if (fwrite(&present, sizeof(present), 1u, file) != 1u) goto fail;
            if (present && fwrite(core->state.frames[f].layers[l]->pixels, sizeof(uint32_t),
                                  DIND_CANVAS_PIXELS, file) != DIND_CANVAS_PIXELS) goto fail;
        }
    }
    if (fflush(file) != 0) goto fail;
    if (fclose(file) != 0) { remove(temporary); return 0; }
    if (!replace_utf8_file(temporary, utf8_path)) { remove(temporary); return 0; }
    return 1;
fail:
    fclose(file); remove(temporary); return 0;
}

int dind_animation_load(DindAnimationCore *core, const char *utf8_path) {
    DindAnimationCore candidate;
    FileHeader header;
    FileLayer layers[DIND_MAX_LAYERS];
    FILE *file;
    uint32_t f, l;
    if (core == NULL || !valid_utf8_path(utf8_path)) return 0;
    file = open_utf8_file(utf8_path, L"rb", "rb");
    if (file == NULL) return 0;
    if (fread(&header, sizeof(header), 1u, file) != 1u ||
        memcmp(header.magic, FILE_MAGIC, 8u) != 0 || header.version != FILE_VERSION ||
        header.width != DIND_CANVAS_WIDTH || header.height != DIND_CANVAS_HEIGHT ||
        header.frame_count == 0u || header.frame_count > DIND_MAX_FRAMES ||
        header.layer_count == 0u || header.layer_count > DIND_MAX_LAYERS) {
        fclose(file); return 0;
    }
    dind_animation_init(&candidate);
    candidate.state.frame_count = header.frame_count;
    candidate.state.layer_count = header.layer_count;
    candidate.state.fps_numerator = header.fps_numerator;
    candidate.state.fps_denominator = header.fps_denominator;
    candidate.state.current_frame = header.current_frame; candidate.state.current_layer = header.current_layer;
    candidate.state.loop_start = header.loop_start; candidate.state.loop_end = header.loop_end;
    candidate.state.primary_color = header.primary_color; candidate.state.secondary_color = header.secondary_color;
    candidate.state.previous_tint = header.previous_tint; candidate.state.next_tint = header.next_tint;
    candidate.state.previous_onion_count = header.previous_onion_count; candidate.state.next_onion_count = header.next_onion_count;
    candidate.state.onion_opacity_percent = header.onion_opacity_percent; candidate.state.tool = header.tool;
    candidate.state.loop_enabled = header.loop_enabled; candidate.state.realtime = header.realtime;
    candidate.state.onion_enabled = header.onion_enabled; candidate.state.grid_enabled = header.grid_enabled;
    candidate.state.safe_area_enabled = header.safe_area_enabled; candidate.state.camera_enabled = header.camera_enabled;
    candidate.state.flip_horizontal = header.flip_horizontal; candidate.state.grouped = header.grouped; candidate.state.zoom = header.zoom;
    if (fread(layers, sizeof(FileLayer), candidate.state.layer_count, file) != candidate.state.layer_count) goto load_fail;
    for (l = 0u; l < candidate.state.layer_count; ++l) {
        memcpy(candidate.state.layers[l].name, layers[l].name, sizeof(layers[l].name));
        candidate.state.layers[l].visible = layers[l].visible; candidate.state.layers[l].locked = layers[l].locked;
        candidate.state.layers[l].alpha_locked = layers[l].alpha_locked; candidate.state.layers[l].blend_mode = layers[l].blend_mode;
        candidate.state.layers[l].offset_x = layers[l].offset_x; candidate.state.layers[l].offset_y = layers[l].offset_y;
        candidate.state.layers[l].group_id = layers[l].group_id;
    }
    for (f = 0u; f < candidate.state.frame_count; ++f) {
        FileFrame frame;
        if (fread(&frame, sizeof(frame), 1u, file) != 1u) goto load_fail;
        candidate.state.frames[f].exposure = frame.exposure;
        for (l = 0u; l < candidate.state.layer_count; ++l) {
            uint8_t present;
            if (fread(&present, sizeof(present), 1u, file) != 1u || present > 1u) goto load_fail;
            if (present) {
                DindCel *cel = cel_create(&candidate);
                if (cel == NULL || fread(cel->pixels, sizeof(uint32_t), DIND_CANVAS_PIXELS, file) != DIND_CANVAS_PIXELS) {
                    cel_release(&candidate, cel); goto load_fail;
                }
                candidate.state.frames[f].layers[l] = cel;
            }
        }
    }
    if (!dind_animation_validate(&candidate) || fgetc(file) != EOF) goto load_fail;
    fclose(file);
    dind_animation_destroy(core);
    *core = candidate;
    return 1;
load_fail:
    fclose(file);
    dind_animation_destroy(&candidate);
    return 0;
}

int dind_animation_export_bmp(const DindAnimationCore *core, uint32_t frame_index,
                              const char *utf8_path) {
    uint32_t *pixels;
    int ok;
    if (core == NULL) return 0;
    pixels = (uint32_t *)malloc(PIXEL_BYTES);
    if (pixels == NULL) return 0;
    ok = dind_animation_compose_frame(core, frame_index, pixels) && write_bmp(utf8_path, pixels);
    free(pixels);
    return ok;
}

int dind_animation_export_sequence(const DindAnimationCore *core,
                                   const char *utf8_directory) {
    uint32_t frame;
    if (core == NULL || !valid_utf8_path(utf8_directory) ||
        !ensure_utf8_directory(utf8_directory)) return 0;
    for (frame = 0u; frame < core->state.frame_count; ++frame) {
        char path[4096];
        int written = snprintf(path, sizeof(path), "%s/frame_%04u.bmp", utf8_directory, frame + 1u);
        if (written <= 0 || (size_t)written >= sizeof(path) ||
            !dind_animation_export_bmp(core, frame, path)) return 0;
    }
    return 1;
}

const char *dind_animation_tool_name(uint32_t tool) {
    static const char *const names[] = {
        "Pencil", "Brush", "Eraser", "Fill", "Line", "Rectangle",
        "Lasso", "Move", "Rotate"
    };
    return tool < (uint32_t)(sizeof(names) / sizeof(names[0])) ? names[tool] : "Unknown";
}

const char *dind_animation_blend_name(uint32_t blend_mode) {
    static const char *const names[] = {"Normal", "Multiply", "Screen", "Add"};
    return blend_mode < DIND_BLEND_COUNT ? names[blend_mode] : "Unknown";
}
