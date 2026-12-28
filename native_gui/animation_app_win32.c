#define WIN32_LEAN_AND_MEAN
#define COBJMACROS
#include <windows.h>
#include <windowsx.h>
#include <commdlg.h>
#include <shlobj.h>
#include <vfw.h>

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>

#include "animation_core.h"
#include "animation_controls.generated.h"

#define WINDOW_CLASS "DINDStopMotionNative"
#define BUTTON_ID_BASE 4000u
#define MENU_ID_BASE 5000u
#define TIMER_PLAYBACK 1u
#define TIMER_KEY_REPEAT 2u
#define DIND_MAX_LASSO_POINTS 4096u
#define CANVAS_SCALE 2.0
#define SIDE_PANEL_WIDTH 360
#define BUTTON_ROWS 2
#define BUTTON_COLUMNS 5
#define STATUS_HEIGHT 30

static DindAnimationCore g_core;
static HWND g_window;
static HWND g_menu_buttons[10];
static RECT g_canvas_rect;
static RECT g_timeline_rect;
static RECT g_layer_rect;
static uint32_t g_canvas_pixels[DIND_CANVAS_PIXELS];
static uint32_t g_last_color = 0xff111111u;
static int g_is_stroking;
static int g_is_dragging;
static int g_line_start_x;
static int g_line_start_y;
static int g_last_x;
static int g_last_y;
static int g_pointer_start_x;
static int g_pointer_start_y;
static int g_pointer_last_x;
static int g_pointer_last_y;
static int g_selected_frame;
static int g_dirty;
static int g_lasso_x[DIND_MAX_LASSO_POINTS];
static int g_lasso_y[DIND_MAX_LASSO_POINTS];
static size_t g_lasso_count;
static UINT g_repeat_virtual_key;
static const char *g_repeat_action_id;

static const char *const g_menu_labels[DIND_ANIMATION_MENU_COUNT] = {
    "TRANSPORT", "FRAMES", "ONION", "DRAW", "SELECT",
    "COLOR", "LAYERS", "HISTORY", "PROJECT", "VIEW"
};

static COLORREF rgb(uint32_t color) {
    return RGB((BYTE)((color >> 16) & 255u),
               (BYTE)((color >> 8) & 255u),
               (BYTE)(color & 255u));
}

static int utf8_to_wide(const char *source, wchar_t *destination, int capacity) {
    if (source == NULL || destination == NULL || capacity <= 0) return 0;
    return MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, source, -1,
                               destination, capacity);
}

static int wide_to_utf8(const wchar_t *source, char *destination, int capacity) {
    if (source == NULL || destination == NULL || capacity <= 0) return 0;
    return WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, source, -1,
                               destination, capacity, NULL, NULL);
}

static const DindAnimationControl *find_control(const char *action_id) {
    uint32_t i;
    if (action_id == NULL) return NULL;
    for (i = 0u; i < DIND_ANIMATION_CONTROL_COUNT; ++i)
        if (strcmp(DIND_ANIMATION_CONTROLS[i].action_id, action_id) == 0)
            return &DIND_ANIMATION_CONTROLS[i];
    return NULL;
}

static int choose_file_utf8(wchar_t *wide_path, size_t capacity,
                            int save, const wchar_t *filter,
                            const wchar_t *default_extension) {
    OPENFILENAMEW ofn;
    if (wide_path == NULL || capacity == 0u || capacity > UINT32_MAX) return 0;
    memset(&ofn, 0, sizeof(ofn));
    wide_path[0] = L'\0';
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = g_window;
    ofn.lpstrFilter = filter;
    ofn.lpstrFile = wide_path;
    ofn.nMaxFile = (DWORD)capacity;
    ofn.lpstrDefExt = default_extension;
    ofn.Flags = OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR |
                (save ? (OFN_OVERWRITEPROMPT | OFN_PATHMUSTEXIST) :
                        (OFN_FILEMUSTEXIST | OFN_HIDEREADONLY));
    return save ? GetSaveFileNameW(&ofn) != 0 : GetOpenFileNameW(&ofn) != 0;
}

static int choose_folder_utf8(char *utf8_path, size_t capacity) {
    BROWSEINFOW info;
    LPITEMIDLIST selected;
    wchar_t wide_path[MAX_PATH];
    int ok = 0;
    memset(&info, 0, sizeof(info));
    info.hwndOwner = g_window;
    info.lpszTitle = L"Choose image sequence output folder";
    info.ulFlags = BIF_RETURNONLYFSDIRS | BIF_NEWDIALOGSTYLE;
    selected = SHBrowseForFolderW(&info);
    if (selected == NULL) return 0;
    if (SHGetPathFromIDListW(selected, wide_path) != 0 &&
        wide_to_utf8(wide_path, utf8_path, (int)capacity) > 0) ok = 1;
    CoTaskMemFree(selected);
    return ok;
}

static int pick_color(int secondary, int onion_next) {
    CHOOSECOLORW dialog;
    COLORREF custom[16] = {0};
    uint32_t initial = onion_next >= 0 ?
                       (onion_next ? g_core.state.next_tint : g_core.state.previous_tint) :
                       (secondary ? g_core.state.secondary_color : g_core.state.primary_color);
    memset(&dialog, 0, sizeof(dialog));
    dialog.lStructSize = sizeof(dialog);
    dialog.hwndOwner = g_window;
    dialog.rgbResult = rgb(initial);
    dialog.lpCustColors = custom;
    dialog.Flags = CC_FULLOPEN | CC_RGBINIT;
    if (!ChooseColorW(&dialog)) return 0;
    if (onion_next >= 0) dind_animation_set_onion_tint(&g_core, onion_next, dialog.rgbResult);
    else dind_animation_set_color(&g_core, secondary, dialog.rgbResult);
    g_dirty = 1;
    g_core.state.dirty = 1u;
    InvalidateRect(g_window, NULL, FALSE);
    return 1;
}

static int export_video_avi(const char *utf8_path) {
    wchar_t wide_path[4096];
    PAVIFILE avi = NULL;
    PAVISTREAM stream = NULL;
    AVISTREAMINFOW stream_info;
    BITMAPINFOHEADER bitmap;
    uint32_t *frame_pixels = NULL;
    uint32_t *bottom_up = NULL;
    uint32_t frame;
    int result = 0;
    LONG frame_bytes = (LONG)(DIND_CANVAS_WIDTH * DIND_CANVAS_HEIGHT * sizeof(uint32_t));

    if (utf8_to_wide(utf8_path, wide_path, (int)(sizeof(wide_path) / sizeof(wide_path[0]))) <= 0)
        return 0;

    frame_pixels = (uint32_t *)malloc((size_t)frame_bytes);
    bottom_up = (uint32_t *)malloc((size_t)frame_bytes);
    if (frame_pixels == NULL || bottom_up == NULL) goto cleanup;

    AVIFileInit();
    if (AVIFileOpenW(&avi, wide_path, OF_WRITE | OF_CREATE, NULL) != AVIERR_OK)
        goto cleanup_avi;

    memset(&stream_info, 0, sizeof(stream_info));
    stream_info.fccType = streamtypeVIDEO;
    stream_info.fccHandler = BI_RGB;
    stream_info.dwScale = g_core.state.fps_denominator;
    stream_info.dwRate = g_core.state.fps_numerator;
    stream_info.dwSuggestedBufferSize = (DWORD)frame_bytes;
    SetRect(&stream_info.rcFrame, 0, 0, (int)DIND_CANVAS_WIDTH, (int)DIND_CANVAS_HEIGHT);
    stream_info.dwQuality = (DWORD)ICQUALITY_DEFAULT;

    if (AVIFileCreateStreamW(avi, &stream, &stream_info) != AVIERR_OK)
        goto cleanup_avi;

    memset(&bitmap, 0, sizeof(bitmap));
    bitmap.biSize = sizeof(bitmap);
    bitmap.biWidth = (LONG)DIND_CANVAS_WIDTH;
    bitmap.biHeight = (LONG)DIND_CANVAS_HEIGHT;
    bitmap.biPlanes = 1;
    bitmap.biBitCount = 32;
    bitmap.biCompression = BI_RGB;
    bitmap.biSizeImage = (DWORD)frame_bytes;
    if (AVIStreamSetFormat(stream, 0, &bitmap, sizeof(bitmap)) != AVIERR_OK)
        goto cleanup_avi;

    for (frame = 0u; frame < g_core.state.frame_count; ++frame) {
        uint32_t y;
        if (!dind_animation_compose_frame(&g_core, frame, frame_pixels)) goto cleanup_avi;
        for (y = 0u; y < DIND_CANVAS_HEIGHT; ++y) {
            memcpy(bottom_up + (size_t)y * DIND_CANVAS_WIDTH,
                   frame_pixels + (size_t)(DIND_CANVAS_HEIGHT - 1u - y) * DIND_CANVAS_WIDTH,
                   (size_t)DIND_CANVAS_WIDTH * sizeof(uint32_t));
        }
        if (AVIStreamWrite(stream, (LONG)frame, 1, bottom_up, frame_bytes,
                           AVIIF_KEYFRAME, NULL, NULL) != AVIERR_OK)
            goto cleanup_avi;
    }
    result = 1;

cleanup_avi:
    if (stream != NULL) AVIStreamRelease(stream);
    if (avi != NULL) AVIFileRelease(avi);
    AVIFileExit();
cleanup:
    free(frame_pixels);
    free(bottom_up);
    return result;
}

static void set_playback_timer(void) {
    UINT interval = 10u;
    if (g_core.state.playing != 0u) {
        if (g_core.state.realtime != 0u) {
            uint64_t value = (uint64_t)1000u * g_core.state.fps_denominator;
            interval = (UINT)(value / g_core.state.fps_numerator);
            if (interval == 0u) interval = 1u;
        } else {
            interval = 60u;
        }
        (void)SetTimer(g_window, TIMER_PLAYBACK, interval, NULL);
    } else {
        (void)KillTimer(g_window, TIMER_PLAYBACK);
    }
}

static void mark_changed(void) {
    g_dirty = 1;
    g_core.state.dirty = 1u;
    InvalidateRect(g_window, NULL, FALSE);
}

static int is_playhead_action(const char *action_id) {
    return action_id != NULL &&
        (strcmp(action_id, "transport.play_forward") == 0 ||
         strcmp(action_id, "transport.play_backward") == 0 ||
         strcmp(action_id, "timeline.step_next_frame") == 0 ||
         strcmp(action_id, "timeline.step_prev_frame") == 0 ||
         strcmp(action_id, "timeline.go_first_frame") == 0 ||
         strcmp(action_id, "timeline.go_last_frame") == 0);
}

static int handle_action(const char *action_id) {
    int result;
    if (action_id == NULL) return 0;
    if (strcmp(action_id, "layer.delete") == 0 &&
        MessageBoxW(g_window, L"Delete the selected layer and all its drawings?",
                    L"Confirm layer deletion", MB_YESNO | MB_ICONWARNING | MB_DEFBUTTON2) != IDYES)
        return 0;
    result = dind_animation_dispatch(&g_core, action_id);
    if (result < 0) {
        MessageBoxW(g_window, L"This command is not available in the current project state.",
                    L"DIND Animation", MB_OK | MB_ICONINFORMATION);
        return 0;
    }
    if (result == 1) {
        if (strcmp(action_id, "color.primary_pick") == 0) return pick_color(0, -1);
        if (strcmp(action_id, "color.secondary_pick") == 0) return pick_color(1, -1);
        if (strcmp(action_id, "onion.tint_previous") == 0) return pick_color(0, 0);
        if (strcmp(action_id, "onion.tint_next") == 0) return pick_color(0, 1);
        if (strcmp(action_id, "project.save") == 0) {
            wchar_t path[4096];
            char utf8_path[4096];
            if (!choose_file_utf8(path, 4096u, 1,
                L"DIND Animation Project (*.dindanim)\0*.dindanim\0All files (*.*)\0*.*\0", L"dindanim"))
                return 0;
            if (wide_to_utf8(path, utf8_path, (int)sizeof(utf8_path)) <= 0 ||
                !dind_animation_save(&g_core, utf8_path)) {
                MessageBoxW(g_window, L"Could not save the animation project.",
                            L"DIND Save", MB_OK | MB_ICONERROR);
                return 0;
            }
            g_core.state.dirty = 0u;
            g_dirty = 0;
            return 1;
        }
        if (strcmp(action_id, "export.sequence") == 0) {
            char directory[4096];
            if (!choose_folder_utf8(directory, sizeof(directory))) return 0;
            if (!dind_animation_export_sequence(&g_core, directory)) {
                MessageBoxW(g_window, L"Image sequence export failed. Check folder permissions and free space.",
                            L"DIND Export", MB_OK | MB_ICONERROR);
                return 0;
            }
            MessageBoxW(g_window, L"Image sequence exported as numbered BMP frames.",
                        L"DIND Export", MB_OK | MB_ICONINFORMATION);
            return 1;
        }
        if (strcmp(action_id, "export.video") == 0) {
            wchar_t path[4096];
            char utf8_path[4096];
            if (!choose_file_utf8(path, 4096u, 1,
                L"AVI Video (*.avi)\0*.avi\0All files (*.*)\0*.*\0", L"avi"))
                return 0;
            if (wide_to_utf8(path, utf8_path, (int)sizeof(utf8_path)) <= 0 ||
                !export_video_avi(utf8_path)) {
                MessageBoxW(g_window, L"Uncompressed AVI export failed. The selected folder may be read-only or out of space.",
                            L"DIND Video Export", MB_OK | MB_ICONERROR);
                return 0;
            }
            MessageBoxW(g_window, L"Uncompressed AVI video exported. This export is lossless and may be large.",
                        L"DIND Video Export", MB_OK | MB_ICONINFORMATION);
            return 1;
        }
        return 0;
    }

    if (strcmp(action_id, "timeline.step_next_frame") == 0 ||
        strcmp(action_id, "timeline.step_prev_frame") == 0 ||
        strcmp(action_id, "timeline.go_first_frame") == 0 ||
        strcmp(action_id, "timeline.go_last_frame") == 0) {
        g_core.state.playback_ticks_remaining = 0u;
    }
    set_playback_timer();
    if (!is_playhead_action(action_id)) {
        g_dirty = 1;
        g_core.state.dirty = 1u;
    }
    InvalidateRect(g_window, NULL, FALSE);
    return 1;
}

static void open_action_menu(HWND button, uint32_t menu_index) {
    HMENU menu;
    RECT rect;
    const DindAnimationMenu *definition;
    uint32_t i;
    if (menu_index >= DIND_ANIMATION_MENU_COUNT) return;
    definition = &DIND_ANIMATION_MENUS[menu_index];
    menu = CreatePopupMenu();
    if (menu == NULL) return;

    for (i = 0u; i < definition->action_count; ++i) {
        const DindAnimationControl *control = find_control(definition->actions[i]);
        UINT flags = MF_STRING;
        char label[256];
        int id = 0;
        uint32_t j;
        if (control == NULL) continue;
        for (j = 0u; j < DIND_ANIMATION_CONTROL_COUNT; ++j) {
            if (&DIND_ANIMATION_CONTROLS[j] == control) {
                id = (int)(MENU_ID_BASE + j);
                break;
            }
        }
        if (id == 0) continue;
        (void)snprintf(label, sizeof(label), "%s\t%s", control->caption, control->shortcut);
        if (dind_animation_action_active(&g_core, control->action_id)) flags |= MF_CHECKED;
        if (!dind_animation_action_enabled(&g_core, control->action_id)) flags |= MF_GRAYED;
        (void)AppendMenuA(menu, flags, (UINT_PTR)id, label);
    }

    GetWindowRect(button, &rect);
    (void)TrackPopupMenu(menu, TPM_LEFTALIGN | TPM_TOPALIGN | TPM_RIGHTBUTTON,
                         rect.left, rect.bottom, 0, g_window, NULL);
    DestroyMenu(menu);
}

static void layout_controls(HWND window) {
    RECT client;
    int width, button_width, x, y;
    uint32_t i;
    GetClientRect(window, &client);
    width = client.right - client.left;
    button_width = (width - 32 - 4 * 8) / BUTTON_COLUMNS;
    if (button_width < 110) button_width = 110;
    for (i = 0u; i < DIND_ANIMATION_MENU_COUNT; ++i) {
        x = 16 + (int)(i % BUTTON_COLUMNS) * (button_width + 8);
        y = 16 + (int)(i / BUTTON_COLUMNS) * 42;
        MoveWindow(g_menu_buttons[i], x, y, button_width, 36, TRUE);
    }
    g_canvas_rect.left = 24;
    g_canvas_rect.top = 124;
    g_canvas_rect.right = g_canvas_rect.left + (LONG)(DIND_CANVAS_WIDTH * CANVAS_SCALE);
    g_canvas_rect.bottom = g_canvas_rect.top + (LONG)(DIND_CANVAS_HEIGHT * CANVAS_SCALE);
    g_layer_rect.left = g_canvas_rect.right + 32;
    g_layer_rect.right = client.right - 20;
    g_layer_rect.top = g_canvas_rect.top;
    g_layer_rect.bottom = client.bottom - 170;
    g_timeline_rect.left = 24;
    g_timeline_rect.right = client.right - 24;
    g_timeline_rect.top = g_canvas_rect.bottom + 22;
    g_timeline_rect.bottom = client.bottom - STATUS_HEIGHT - 12;
    InvalidateRect(window, NULL, FALSE);
}

static RECT canvas_image_rect(void) {
    RECT image = g_canvas_rect;
    double zoom = g_core.state.zoom;
    LONG width = (LONG)((double)DIND_CANVAS_WIDTH * CANVAS_SCALE * zoom + 0.5);
    LONG height = (LONG)((double)DIND_CANVAS_HEIGHT * CANVAS_SCALE * zoom + 0.5);
    LONG center_x = (g_canvas_rect.left + g_canvas_rect.right) / 2;
    LONG center_y = (g_canvas_rect.top + g_canvas_rect.bottom) / 2;
    image.left = center_x - width / 2;
    image.top = center_y - height / 2;
    image.right = image.left + width;
    image.bottom = image.top + height;
    return image;
}

static void draw_canvas(HDC dc) {
    BITMAPINFO info;
    uint32_t x, y;
    RECT image_rect = canvas_image_rect();
    int saved_dc = SaveDC(dc);
    HBRUSH background = CreateSolidBrush(RGB(23, 23, 23));
    if (!dind_animation_compose_view(&g_core, g_canvas_pixels)) return;
    /* GDI ignores the fourth byte of BI_RGB pixels. Composite transparency
       against a subtle checkerboard here so onion-skin opacity remains visible. */
    for (y = 0u; y < DIND_CANVAS_HEIGHT; ++y) {
        for (x = 0u; x < DIND_CANVAS_WIDTH; ++x) {
            size_t index = (size_t)y * DIND_CANVAS_WIDTH + x;
            uint32_t pixel = g_canvas_pixels[index];
            uint32_t alpha = (pixel >> 24) & 255u;
            uint32_t base = (((x / 12u) + (y / 12u)) & 1u) ? 0xff252525u : 0xff303030u;
            uint32_t inverse = 255u - alpha;
            uint32_t r = (((pixel >> 16) & 255u) * alpha + ((base >> 16) & 255u) * inverse) / 255u;
            uint32_t green = (((pixel >> 8) & 255u) * alpha + ((base >> 8) & 255u) * inverse) / 255u;
            uint32_t b = ((pixel & 255u) * alpha + (base & 255u) * inverse) / 255u;
            g_canvas_pixels[index] = 0xff000000u | (r << 16) | (green << 8) | b;
        }
    }
    FillRect(dc, &g_canvas_rect, background);
    DeleteObject(background);
    memset(&info, 0, sizeof(info));
    info.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    info.bmiHeader.biWidth = (LONG)DIND_CANVAS_WIDTH;
    info.bmiHeader.biHeight = -(LONG)DIND_CANVAS_HEIGHT;
    info.bmiHeader.biPlanes = 1;
    info.bmiHeader.biBitCount = 32;
    info.bmiHeader.biCompression = BI_RGB;
    SetStretchBltMode(dc, HALFTONE);
    (void)IntersectClipRect(dc, g_canvas_rect.left, g_canvas_rect.top,
                            g_canvas_rect.right, g_canvas_rect.bottom);
    (void)StretchDIBits(dc,
        image_rect.left, image_rect.top,
        image_rect.right - image_rect.left,
        image_rect.bottom - image_rect.top,
        0, 0, (int)DIND_CANVAS_WIDTH, (int)DIND_CANVAS_HEIGHT,
        g_canvas_pixels, &info, DIB_RGB_COLORS, SRCCOPY);

    if (g_core.state.grid_enabled != 0u) {
        HPEN pen = CreatePen(PS_DOT, 1, RGB(70, 70, 70));
        HGDIOBJ old = SelectObject(dc, pen);
        for (x = 1u; x < 8u; ++x) {
            int px = image_rect.left + (int)((image_rect.right - image_rect.left) * x / 8u);
            MoveToEx(dc, px, image_rect.top, NULL);
            LineTo(dc, px, image_rect.bottom);
        }
        for (y = 1u; y < 5u; ++y) {
            int py = image_rect.top + (int)((image_rect.bottom - image_rect.top) * y / 5u);
            MoveToEx(dc, image_rect.left, py, NULL);
            LineTo(dc, image_rect.right, py);
        }
        SelectObject(dc, old);
        DeleteObject(pen);
    }
    if (g_core.state.safe_area_enabled != 0u || g_core.state.camera_enabled != 0u) {
        HPEN pen = CreatePen(PS_DASH, 1, RGB(244, 210, 31));
        HGDIOBJ old = SelectObject(dc, pen);
        HGDIOBJ old_brush = SelectObject(dc, GetStockObject(HOLLOW_BRUSH));
        RECT safe = image_rect;
        InflateRect(&safe, -((safe.right - safe.left) / 10),
                    -((safe.bottom - safe.top) / 10));
        Rectangle(dc, safe.left, safe.top, safe.right, safe.bottom);
        if (g_core.state.camera_enabled != 0u) {
            RECT camera = image_rect;
            InflateRect(&camera, -((camera.right - camera.left) / 20),
                        -((camera.bottom - camera.top) / 20));
            Rectangle(dc, camera.left, camera.top, camera.right, camera.bottom);
        }
        SelectObject(dc, old_brush);
        SelectObject(dc, old);
        DeleteObject(pen);
    }
    if (g_core.state.selection_enabled != 0u) {
        uint32_t sy, sx;
        double scale = CANVAS_SCALE * g_core.state.zoom;
        COLORREF marker = RGB(245, 210, 40);
        for (sy = 0u; sy < DIND_CANVAS_HEIGHT; ++sy) {
            for (sx = 0u; sx < DIND_CANVAS_WIDTH; ++sx) {
                size_t index = (size_t)sy * DIND_CANVAS_WIDTH + sx;
                int selected = (g_core.state.selection_mask[index >> 3u] &
                                (uint8_t)(1u << (index & 7u))) != 0u;
                int edge;
                POINT point;
                if (!selected) continue;
                edge = sx == 0u || sy == 0u ||
                    sx + 1u == DIND_CANVAS_WIDTH || sy + 1u == DIND_CANVAS_HEIGHT;
                if (!edge && (g_core.state.selection_mask[(index - 1u) >> 3u] &
                    (uint8_t)(1u << ((index - 1u) & 7u))) == 0u) edge = 1;
                if (!edge && (g_core.state.selection_mask[(index + 1u) >> 3u] &
                    (uint8_t)(1u << ((index + 1u) & 7u))) == 0u) edge = 1;
                if (!edge && (g_core.state.selection_mask[(index - DIND_CANVAS_WIDTH) >> 3u] &
                    (uint8_t)(1u << ((index - DIND_CANVAS_WIDTH) & 7u))) == 0u) edge = 1;
                if (!edge && (g_core.state.selection_mask[(index + DIND_CANVAS_WIDTH) >> 3u] &
                    (uint8_t)(1u << ((index + DIND_CANVAS_WIDTH) & 7u))) == 0u) edge = 1;
                if (!edge) continue;
                point.x = image_rect.left + (LONG)(((double)sx + 0.5) * scale);
                point.y = image_rect.top + (LONG)(((double)sy + 0.5) * scale);
                (void)SetPixelV(dc, point.x, point.y, marker);
            }
        }
    }
    if (g_lasso_count > 1u) {
        POINT points[DIND_MAX_LASSO_POINTS];
        size_t i;
        double scale = CANVAS_SCALE * g_core.state.zoom;
        size_t count = g_lasso_count > DIND_MAX_LASSO_POINTS ?
                       DIND_MAX_LASSO_POINTS : g_lasso_count;
        for (i = 0u; i < count; ++i) {
            int x = g_core.state.flip_horizontal ?
                (int)DIND_CANVAS_WIDTH - 1 - g_lasso_x[i] : g_lasso_x[i];
            points[i].x = image_rect.left + (LONG)(((double)x + 0.5) * scale);
            points[i].y = image_rect.top + (LONG)(((double)g_lasso_y[i] + 0.5) * scale);
        }
        {
            HPEN pen = CreatePen(PS_DOT, 1, RGB(245, 210, 40));
            HGDIOBJ old_pen = SelectObject(dc, pen);
            (void)Polyline(dc, points, (int)count);
            SelectObject(dc, old_pen);
            DeleteObject(pen);
        }
    }
    {
        HPEN border = CreatePen(PS_SOLID, 1, RGB(196, 164, 70));
        HGDIOBJ old = SelectObject(dc, border);
        HGDIOBJ old_brush = SelectObject(dc, GetStockObject(HOLLOW_BRUSH));
        Rectangle(dc, g_canvas_rect.left, g_canvas_rect.top,
                  g_canvas_rect.right, g_canvas_rect.bottom);
        SelectObject(dc, old_brush);
        SelectObject(dc, old);
        DeleteObject(border);
    }
    if (saved_dc != 0) RestoreDC(dc, saved_dc);
}

static void draw_layer_panel(HDC dc) {
    int y = g_layer_rect.top;
    int i;
    SetBkMode(dc, TRANSPARENT);
    SetTextColor(dc, RGB(242, 242, 237));
    TextOutW(dc, g_layer_rect.left, y, L"LAYERS", 6);
    y += 30;
    for (i = 0; i < (int)g_core.state.layer_count; ++i) {
        RECT item;
        wchar_t label[128];
        HBRUSH brush;
        item.left = g_layer_rect.left;
        item.right = g_layer_rect.right;
        item.top = y;
        item.bottom = y + 38;
        brush = CreateSolidBrush(i == (int)g_core.state.current_layer ?
                                 RGB(65, 57, 26) : RGB(30, 30, 30));
        FillRect(dc, &item, brush);
        DeleteObject(brush);
        (void)MultiByteToWideChar(CP_UTF8, 0, g_core.state.layers[i].name, -1,
                                  label, (int)(sizeof(label) / sizeof(label[0])));
        SetTextColor(dc, i == (int)g_core.state.current_layer ?
                     RGB(244, 210, 31) : RGB(205, 205, 200));
        TextOutW(dc, item.left + 10, item.top + 10, label, (int)wcslen(label));
        if (g_core.state.layers[i].locked) {
            SetTextColor(dc, RGB(220, 90, 90));
            TextOutW(dc, item.right - 54, item.top + 10, L"LOCK", 4);
        }
        if (!g_core.state.layers[i].visible) {
            SetTextColor(dc, RGB(150, 150, 150));
            TextOutW(dc, item.right - 100, item.top + 10, L"HIDDEN", 6);
        }
        y += 44;
    }
    y += 18;
    SetTextColor(dc, RGB(165, 165, 160));
    {
        wchar_t status[256];
        (void)swprintf(status, 256, L"TOOL  %S", dind_animation_tool_name(g_core.state.tool));
        TextOutW(dc, g_layer_rect.left, y, status, (int)wcslen(status));
        y += 24;
        (void)swprintf(status, 256, L"ONION  %s   %u%%",
            g_core.state.onion_enabled ? L"ON" : L"OFF",
            g_core.state.onion_opacity_percent);
        TextOutW(dc, g_layer_rect.left, y, status, (int)wcslen(status));
        y += 24;
        (void)swprintf(status, 256, L"ZOOM  %.0f%%   FPS  %u/%u",
            g_core.state.zoom * 100.0,
            g_core.state.fps_numerator, g_core.state.fps_denominator);
        TextOutW(dc, g_layer_rect.left, y, status, (int)wcslen(status));
    }
}

static void draw_timeline(HDC dc) {
    int width = g_timeline_rect.right - g_timeline_rect.left;
    int count = (int)g_core.state.frame_count;
    int cell_width = count > 0 ? width / count : width;
    int frame;
    RECT panel = g_timeline_rect;
    HBRUSH background = CreateSolidBrush(RGB(17, 17, 17));
    FillRect(dc, &panel, background);
    DeleteObject(background);
    SetTextColor(dc, RGB(170, 170, 164));
    TextOutW(dc, panel.left, panel.top - 18, L"EXPOSURE / FRAME TIMELINE", 24);
    for (frame = 0; frame < count; ++frame) {
        RECT box;
        wchar_t number[16];
        HBRUSH brush;
        box.left = panel.left + frame * cell_width;
        box.right = frame == count - 1 ? panel.right : box.left + cell_width - 2;
        box.top = panel.top + 12;
        box.bottom = panel.bottom - 8;
        brush = CreateSolidBrush(frame == (int)g_core.state.current_frame ?
                                 RGB(79, 65, 24) : RGB(38, 38, 37));
        FillRect(dc, &box, brush);
        DeleteObject(brush);
        SetTextColor(dc, frame == (int)g_core.state.current_frame ?
                     RGB(255, 224, 75) : RGB(180, 180, 172));
        (void)swprintf(number, 16, L"%02d", frame + 1);
        DrawTextW(dc, number, -1, &box, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    }
}

static void draw_status(HDC dc, const RECT *client) {
    RECT bar = *client;
    wchar_t status[256];
    bar.top = bar.bottom - STATUS_HEIGHT;
    HBRUSH brush = CreateSolidBrush(RGB(9, 9, 9));
    FillRect(dc, &bar, brush);
    DeleteObject(brush);
    SetTextColor(dc, RGB(185, 185, 178));
    (void)swprintf(status, 256, L"FRAME %u/%u   EXPOSURE %u   %u/%u FPS   %s",
        g_core.state.current_frame + 1u, g_core.state.frame_count,
        g_core.state.frames[g_core.state.current_frame].exposure,
        g_core.state.fps_numerator, g_core.state.fps_denominator,
        g_dirty ? L"UNSAVED" : L"SAVED");
    TextOutW(dc, 16, bar.top + 8, status, (int)wcslen(status));
}

static void draw_button(const DRAWITEMSTRUCT *item) {
    HBRUSH brush;
    HPEN pen;
    HGDIOBJ old_brush, old_pen;
    RECT rect = item->rcItem;
    wchar_t *caption = NULL;
    char text[64];
    UINT length = (UINT)GetWindowTextA(item->hwndItem, text, (int)sizeof(text));
    if (length > 0u) {
        int needed = MultiByteToWideChar(CP_UTF8, 0, text, -1, NULL, 0);
        caption = (wchar_t *)calloc((size_t)needed + 1u, sizeof(wchar_t));
        if (caption != NULL) (void)MultiByteToWideChar(CP_UTF8, 0, text, -1, caption, needed);
    }
    brush = CreateSolidBrush((item->itemState & ODS_SELECTED) ?
                             RGB(244, 210, 31) : RGB(36, 36, 34));
    pen = CreatePen(PS_SOLID, 1, (item->itemState & ODS_FOCUS) ?
                    RGB(255, 225, 90) : RGB(83, 77, 53));
    old_brush = SelectObject(item->hDC, brush);
    old_pen = SelectObject(item->hDC, pen);
    RoundRect(item->hDC, rect.left, rect.top, rect.right, rect.bottom, 5, 5);
    SelectObject(item->hDC, old_brush);
    SelectObject(item->hDC, old_pen);
    SetBkMode(item->hDC, TRANSPARENT);
    SetTextColor(item->hDC, (item->itemState & ODS_SELECTED) ?
                 RGB(10, 10, 10) : RGB(244, 210, 31));
    if (caption != NULL) {
        DrawTextW(item->hDC, caption, -1, &rect, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        free(caption);
    }
    DeleteObject(brush);
    DeleteObject(pen);
}

static int canvas_point(int client_x, int client_y, int *canvas_x, int *canvas_y) {
    double scale = CANVAS_SCALE * g_core.state.zoom;
    RECT image_rect = canvas_image_rect();
    int x, y;
    if (scale <= 0.0 ||
        client_x < g_canvas_rect.left || client_x >= g_canvas_rect.right ||
        client_y < g_canvas_rect.top || client_y >= g_canvas_rect.bottom) return 0;
    x = (int)((double)(client_x - image_rect.left) / scale);
    y = (int)((double)(client_y - image_rect.top) / scale);
    if (g_core.state.flip_horizontal != 0u) x = (int)DIND_CANVAS_WIDTH - 1 - x;
    if (x < 0 || y < 0 || x >= (int)DIND_CANVAS_WIDTH || y >= (int)DIND_CANVAS_HEIGHT)
        return 0;
    *canvas_x = x;
    *canvas_y = y;
    return 1;
}

static void handle_canvas_down(int x, int y) {
    int cx, cy;
    if (!canvas_point(x, y, &cx, &cy)) return;
    g_pointer_start_x = cx;
    g_pointer_start_y = cy;
    g_pointer_last_x = cx;
    g_pointer_last_y = cy;
    g_is_dragging = 1;
    if (g_core.state.tool == DIND_TOOL_FILL) {
        (void)dind_animation_fill(&g_core, cx, cy);
        g_is_dragging = 0;
        mark_changed();
    } else if (g_core.state.tool == DIND_TOOL_ROTATE) {
        if (dind_animation_rotate_layer(&g_core)) mark_changed();
        g_is_dragging = 0;
    } else if (g_core.state.tool == DIND_TOOL_LASSO) {
        g_lasso_count = 1u;
        g_lasso_x[0] = cx;
        g_lasso_y[0] = cy;
    } else if (g_core.state.tool == DIND_TOOL_PENCIL ||
               g_core.state.tool == DIND_TOOL_BRUSH ||
               g_core.state.tool == DIND_TOOL_ERASER) {
        g_is_stroking = dind_animation_begin_stroke(&g_core);
        if (g_is_stroking)
            (void)dind_animation_draw_segment(&g_core, cx, cy, cx, cy);
        mark_changed();
    }
}

static void handle_canvas_move(int x, int y) {
    int cx, cy;
    if (!g_is_dragging || !canvas_point(x, y, &cx, &cy)) return;
    if (g_core.state.tool == DIND_TOOL_LASSO) {
        if (g_lasso_count < DIND_MAX_LASSO_POINTS &&
            (abs(cx - g_pointer_last_x) + abs(cy - g_pointer_last_y) >= 2)) {
            g_lasso_x[g_lasso_count] = cx;
            g_lasso_y[g_lasso_count] = cy;
            ++g_lasso_count;
            g_pointer_last_x = cx;
            g_pointer_last_y = cy;
        }
        InvalidateRect(g_window, &g_canvas_rect, FALSE);
        return;
    }
    if (g_is_stroking) {
        (void)dind_animation_draw_segment(&g_core,
            g_pointer_last_x, g_pointer_last_y, cx, cy);
        g_pointer_last_x = cx;
        g_pointer_last_y = cy;
        InvalidateRect(g_window, &g_canvas_rect, FALSE);
    }
}

static void handle_canvas_up(int x, int y) {
    int cx, cy;
    if (!g_is_dragging) return;
    if (!canvas_point(x, y, &cx, &cy)) {
        cx = g_pointer_last_x;
        cy = g_pointer_last_y;
    }
    if (g_is_stroking) {
        dind_animation_end_stroke(&g_core);
        g_is_stroking = 0;
    } else if (g_core.state.tool == DIND_TOOL_LINE) {
        if (dind_animation_begin_stroke(&g_core)) {
            (void)dind_animation_draw_segment(&g_core,
                g_pointer_start_x, g_pointer_start_y, cx, cy);
            dind_animation_end_stroke(&g_core);
        }
    } else if (g_core.state.tool == DIND_TOOL_RECT) {
        (void)dind_animation_set_selection(&g_core,
            g_pointer_start_x, g_pointer_start_y, cx, cy);
    } else if (g_core.state.tool == DIND_TOOL_LASSO) {
        if (g_lasso_count < DIND_MAX_LASSO_POINTS &&
            (g_lasso_count == 0u ||
             g_lasso_x[g_lasso_count - 1u] != cx ||
             g_lasso_y[g_lasso_count - 1u] != cy)) {
            g_lasso_x[g_lasso_count] = cx;
            g_lasso_y[g_lasso_count] = cy;
            ++g_lasso_count;
        }
        if (g_lasso_count >= 3u)
            (void)dind_animation_set_lasso_selection(&g_core, g_lasso_x, g_lasso_y, g_lasso_count);
        g_lasso_count = 0u;
    } else if (g_core.state.tool == DIND_TOOL_MOVE) {
        (void)dind_animation_move_layer(&g_core,
            cx - g_pointer_start_x, cy - g_pointer_start_y);
    }
    g_is_dragging = 0;
    mark_changed();
}

static void handle_shortcut(WPARAM key, LPARAM flags) {
    char chord[64] = "";
    const char *key_name = NULL;
    int control = (GetKeyState(VK_CONTROL) & 0x8000) != 0;
    int shift = (GetKeyState(VK_SHIFT) & 0x8000) != 0;
    int alt = (GetKeyState(VK_MENU) & 0x8000) != 0;
    char letter[2] = {0, 0};
    (void)flags;

    if (control && !shift && !alt && key == 'O') {
        wchar_t path[4096];
        char utf8_path[4096];
        if (g_dirty && MessageBoxW(g_window, L"Discard current unsaved changes and open another project?",
                                   L"Open DIND Project", MB_YESNO | MB_ICONWARNING | MB_DEFBUTTON2) != IDYES)
            return;
        if (!choose_file_utf8(path, 4096u, 0,
            L"DIND Animation Project (*.dindanim)\0*.dindanim\0All files (*.*)\0*.*\0", L"dindanim"))
            return;
        if (wide_to_utf8(path, utf8_path, (int)sizeof(utf8_path)) <= 0 ||
            !dind_animation_load(&g_core, utf8_path)) {
            MessageBoxW(g_window, L"The selected file is not a valid DIND animation project.",
                        L"Open DIND Project", MB_OK | MB_ICONERROR);
            return;
        }
        g_dirty = 0;
        g_core.state.dirty = 0u;
        set_playback_timer();
        InvalidateRect(g_window, NULL, FALSE);
        return;
    }
    if (control && !shift && !alt && key == 'N') {
        if (g_dirty && MessageBoxW(g_window, L"Discard current unsaved changes and create a new project?",
                                   L"New DIND Project", MB_YESNO | MB_ICONWARNING | MB_DEFBUTTON2) != IDYES)
            return;
        dind_animation_destroy(&g_core);
        dind_animation_init(&g_core);
        g_dirty = 0;
        set_playback_timer();
        InvalidateRect(g_window, NULL, FALSE);
        return;
    }

    if (key == VK_SPACE) key_name = "SPACE";
    else if (key == VK_LEFT) key_name = "LEFT";
    else if (key == VK_RIGHT) key_name = "RIGHT";
    else if (key == VK_HOME) key_name = "HOME";
    else if (key == VK_END) key_name = "END";
    else if (key == VK_DELETE) key_name = "DELETE";
    else if (key == VK_BACK) key_name = "BACKSPACE";
    else if (key == VK_OEM_4) key_name = "[";
    else if (key == VK_OEM_6) key_name = "]";
    else if (key == VK_OEM_7) key_name = "'";
    else if (key == VK_OEM_PLUS) key_name = "=";
    else if (key == VK_OEM_MINUS) key_name = "-";
    else if (key == VK_RETURN) key_name = "ENTER";
    else if (key >= 'A' && key <= 'Z') {
        letter[0] = (char)key;
        key_name = letter;
    }
    if (key_name == NULL) return;
    if (control) strcat_s(chord, sizeof(chord), "CTRL+");
    if (shift) strcat_s(chord, sizeof(chord), "SHIFT+");
    if (alt) strcat_s(chord, sizeof(chord), "ALT+");
    strcat_s(chord, sizeof(chord), key_name);

    {
        uint32_t i;
        int is_repeat_message = (flags & (1L << 30)) != 0;
        for (i = 0u; i < DIND_ANIMATION_CONTROL_COUNT; ++i) {
            const DindAnimationControl *control = &DIND_ANIMATION_CONTROLS[i];
            if (_stricmp(chord, control->shortcut) == 0) {
                if (control->repeat_delay_ms > 0u) {
                    if (!is_repeat_message) {
                        g_repeat_virtual_key = (UINT)key;
                        g_repeat_action_id = control->action_id;
                        (void)handle_action(control->action_id);
                        (void)SetTimer(g_window, TIMER_KEY_REPEAT, control->repeat_delay_ms, NULL);
                    }
                } else if (!is_repeat_message) {
                    (void)handle_action(control->action_id);
                }
                return;
            }
        }
    }
}

static LRESULT CALLBACK window_proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam) {
    switch (message) {
        case WM_CREATE: {
            uint32_t i;
            for (i = 0u; i < DIND_ANIMATION_MENU_COUNT; ++i) {
                g_menu_buttons[i] = CreateWindowExA(
                    0, "BUTTON", g_menu_labels[i],
                    WS_CHILD | WS_VISIBLE | BS_OWNERDRAW | WS_TABSTOP,
                    0, 0, 120, 36, window,
                    (HMENU)(UINT_PTR)(BUTTON_ID_BASE + i),
                    GetModuleHandleW(NULL), NULL
                );
                if (g_menu_buttons[i] == NULL) return -1;
            }
            layout_controls(window);
            return 0;
        }
        case WM_SIZE:
            if (wparam != SIZE_MINIMIZED) layout_controls(window);
            return 0;
        case WM_DRAWITEM:
            draw_button((const DRAWITEMSTRUCT *)lparam);
            return TRUE;
        case WM_COMMAND: {
            UINT id = LOWORD(wparam);
            if (id >= BUTTON_ID_BASE && id < BUTTON_ID_BASE + DIND_ANIMATION_MENU_COUNT) {
                open_action_menu(g_menu_buttons[id - BUTTON_ID_BASE],
                                 (uint32_t)(id - BUTTON_ID_BASE));
                InvalidateRect(window, NULL, FALSE);
                return 0;
            }
            if (id >= MENU_ID_BASE && id < MENU_ID_BASE + DIND_ANIMATION_CONTROL_COUNT) {
                (void)handle_action(DIND_ANIMATION_CONTROLS[id - MENU_ID_BASE].action_id);
                return 0;
            }
            return 0;
        }
        case WM_LBUTTONDOWN: {
            int x = GET_X_LPARAM(lparam), y = GET_Y_LPARAM(lparam);
            if (PtInRect(&g_canvas_rect, (POINT){x, y})) {
                SetCapture(window);
                handle_canvas_down(x, y);
                return 0;
            }
            if (PtInRect(&g_timeline_rect, (POINT){x, y})) {
                int width = g_timeline_rect.right - g_timeline_rect.left;
                int count = (int)g_core.state.frame_count;
                int frame = (x - g_timeline_rect.left) * count / width;
                if (frame >= 0 && frame < count) {
                    g_core.state.current_frame = (uint32_t)frame;
                    g_core.state.playing = 0u;
                    set_playback_timer();
                    InvalidateRect(window, NULL, FALSE);
                }
                return 0;
            }
            if (x >= g_layer_rect.left && x <= g_layer_rect.right) {
                int row = (y - g_layer_rect.top - 30) / 44;
                if (row >= 0 && row < (int)g_core.state.layer_count) {
                    g_core.state.current_layer = (uint32_t)row;
                    InvalidateRect(window, NULL, FALSE);
                }
                return 0;
            }
            break;
        }
        case WM_MOUSEMOVE:
            if (GetCapture() == window) handle_canvas_move(GET_X_LPARAM(lparam), GET_Y_LPARAM(lparam));
            return 0;
        case WM_LBUTTONUP:
            if (GetCapture() == window) {
                handle_canvas_up(GET_X_LPARAM(lparam), GET_Y_LPARAM(lparam));
                ReleaseCapture();
            }
            return 0;
        case WM_MOUSEWHEEL:
            if (GET_WHEEL_DELTA_WPARAM(wparam) > 0)
                (void)handle_action("viewport.zoom_in");
            else
                (void)handle_action("viewport.zoom_out");
            return 0;
        case WM_KEYDOWN:
            if (wparam == VK_ESCAPE && g_core.state.playing) {
                g_core.state.playing = 0u;
                set_playback_timer();
                InvalidateRect(window, NULL, FALSE);
                return 0;
            }
            handle_shortcut(wparam, lparam);
            return 0;
        case WM_KEYUP:
            if ((UINT)wparam == g_repeat_virtual_key) {
                (void)KillTimer(window, TIMER_KEY_REPEAT);
                g_repeat_virtual_key = 0u;
                g_repeat_action_id = NULL;
            }
            return 0;
        case WM_KILLFOCUS:
            (void)KillTimer(window, TIMER_KEY_REPEAT);
            g_repeat_virtual_key = 0u;
            g_repeat_action_id = NULL;
            return 0;
        case WM_TIMER:
            if (wparam == TIMER_KEY_REPEAT) {
                if (g_repeat_action_id != NULL) (void)handle_action(g_repeat_action_id);
                else (void)KillTimer(window, TIMER_KEY_REPEAT);
                return 0;
            }
            if (wparam == TIMER_PLAYBACK) {
                if (dind_animation_tick(&g_core)) InvalidateRect(window, NULL, FALSE);
                else set_playback_timer();
                return 0;
            }
            break;
        case WM_PAINT: {
            PAINTSTRUCT paint;
            RECT client;
            HDC dc = BeginPaint(window, &paint);
            GetClientRect(window, &client);
            FillRect(dc, &client, (HBRUSH)GetStockObject(BLACK_BRUSH));
            draw_canvas(dc);
            draw_layer_panel(dc);
            draw_timeline(dc);
            draw_status(dc, &client);
            EndPaint(window, &paint);
            return 0;
        }
        case WM_CLOSE:
            if (g_dirty && MessageBoxW(window, L"The project has unsaved changes. Close without saving?",
                                       L"DIND StopMotion Core", MB_YESNO | MB_ICONWARNING | MB_DEFBUTTON2) != IDYES)
                return 0;
            DestroyWindow(window);
            return 0;
        case WM_DESTROY:
            KillTimer(window, TIMER_PLAYBACK);
            KillTimer(window, TIMER_KEY_REPEAT);
            g_repeat_virtual_key = 0u;
            g_repeat_action_id = NULL;
            PostQuitMessage(0);
            return 0;
    }
    return DefWindowProcW(window, message, wparam, lparam);
}

int WINAPI wWinMain(HINSTANCE instance, HINSTANCE previous,
                    PWSTR command_line, int show_command) {
    WNDCLASSW window_class;
    MSG message;
    int result;
    (void)previous;
    (void)command_line;
    g_core.state.dirty = 0u;
    dind_animation_init(&g_core);
    g_dirty = 0;
    memset(&window_class, 0, sizeof(window_class));
    window_class.lpfnWndProc = window_proc;
    window_class.hInstance = instance;
    window_class.hCursor = LoadCursorW(NULL, IDC_ARROW);
    window_class.hIcon = LoadIconW(NULL, IDI_APPLICATION);
    window_class.hbrBackground = (HBRUSH)GetStockObject(BLACK_BRUSH);
    window_class.lpszClassName = L"DINDStopMotionNative";
    if (RegisterClassW(&window_class) == 0u && GetLastError() != ERROR_CLASS_ALREADY_EXISTS) {
        dind_animation_destroy(&g_core);
        return 2;
    }
    g_window = CreateWindowExW(
        WS_EX_APPWINDOW, window_class.lpszClassName,
        L"DIND — StopMotion Core",
        WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN,
        CW_USEDEFAULT, CW_USEDEFAULT, 1500, 940,
        NULL, NULL, instance, NULL
    );
    if (g_window == NULL) {
        dind_animation_destroy(&g_core);
        return 3;
    }
    ShowWindow(g_window, show_command);
    UpdateWindow(g_window);
    while ((result = (int)GetMessageW(&message, NULL, 0u, 0u)) > 0) {
        TranslateMessage(&message);
        DispatchMessageW(&message);
    }
    dind_animation_destroy(&g_core);
    return result < 0 ? 4 : (int)message.wParam;
}
