#include "animation_core.h"
#include "animation_controls.generated.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#if defined(_WIN32)
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#else
#include <sys/stat.h>
#include <unistd.h>
#endif

#if defined(_WIN32)
static int test_utf8_to_wide(const char *source, wchar_t *destination, int capacity) {
    return MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, source, -1,
                               destination, capacity);
}
#endif

static void test_catalog(void) {
    uint32_t menu, command, routed = 0u;
    assert(DIND_ANIMATION_CONTROL_COUNT == 50u);
    assert(DIND_ANIMATION_MENU_COUNT == 10u);
    for (menu = 0u; menu < DIND_ANIMATION_MENU_COUNT; ++menu) {
        assert(DIND_ANIMATION_MENUS[menu].action_count > 0u);
        assert(DIND_ANIMATION_MENUS[menu].action_id[0] != '\0');
        for (command = 0u; command < DIND_ANIMATION_MENUS[menu].action_count; ++command) {
            const char *action = DIND_ANIMATION_MENUS[menu].actions[command];
            uint32_t matches = 0u;
            uint32_t other_menu, other_command;
            for (uint32_t i = 0u; i < DIND_ANIMATION_CONTROL_COUNT; ++i)
                if (strcmp(DIND_ANIMATION_CONTROLS[i].action_id, action) == 0) ++matches;
            assert(matches == 1u);
            for (other_menu = 0u; other_menu <= menu; ++other_menu) {
                uint32_t limit = other_menu == menu ? command : DIND_ANIMATION_MENUS[other_menu].action_count;
                for (other_command = 0u; other_command < limit; ++other_command)
                    assert(strcmp(DIND_ANIMATION_MENUS[other_menu].actions[other_command], action) != 0);
            }
            ++routed;
        }
    }
    assert(routed == 50u);
}

static void test_raster_history_and_frames(void) {
    DindAnimationCore core;
    uint32_t *pixels = (uint32_t *)calloc(DIND_CANVAS_PIXELS, sizeof(uint32_t));
    assert(pixels != NULL);
    dind_animation_init(&core);
    assert(dind_animation_validate(&core));
    assert(core.state.frame_count == 24u);

    assert(dind_animation_begin_stroke(&core));
    assert(dind_animation_draw_segment(&core, 10, 10, 20, 10));
    dind_animation_end_stroke(&core);
    assert(dind_animation_compose_frame(&core, 0u, pixels));
    assert((pixels[10u * DIND_CANVAS_WIDTH + 10u] >> 24) == 255u);

    assert(dind_animation_dispatch(&core, "edit.undo") == 0);
    assert(dind_animation_compose_frame(&core, 0u, pixels));
    assert(pixels[10u * DIND_CANVAS_WIDTH + 10u] == 0u);
    assert(dind_animation_dispatch(&core, "edit.redo") == 0);
    assert(dind_animation_compose_frame(&core, 0u, pixels));
    assert((pixels[10u * DIND_CANVAS_WIDTH + 10u] >> 24) == 255u);

    assert(dind_animation_dispatch(&core, "timeline.duplicate_frame") == 0);
    assert(core.state.frame_count == 25u);
    assert(core.state.current_frame == 1u);
    assert(core.state.frames[0].layers[0] == core.state.frames[1].layers[0]);

    assert(dind_animation_begin_stroke(&core));
    assert(dind_animation_draw_segment(&core, 40, 40, 45, 40));
    dind_animation_end_stroke(&core);
    assert(core.state.frames[0].layers[0] != core.state.frames[1].layers[0]);
    assert(dind_animation_compose_frame(&core, 0u, pixels));
    assert(pixels[40u * DIND_CANVAS_WIDTH + 40u] == 0u);
    assert(dind_animation_compose_frame(&core, 1u, pixels));
    assert((pixels[40u * DIND_CANVAS_WIDTH + 40u] >> 24) == 255u);

    assert(dind_animation_dispatch(&core, "timeline.hold_frame") == 0);
    assert(core.state.frames[core.state.current_frame].exposure == 2u);
    assert(dind_animation_dispatch(&core, "drawing.clear_frame") == 0);
    assert(dind_animation_compose_frame(&core, 1u, pixels));
    assert(pixels[40u * DIND_CANVAS_WIDTH + 40u] == 0u);

    free(pixels);
    dind_animation_destroy(&core);
}

static void test_fill_onion_layers_and_tools(void) {
    DindAnimationCore core;
    uint32_t *pixels = (uint32_t *)calloc(DIND_CANVAS_PIXELS, sizeof(uint32_t));
    assert(pixels != NULL);
    dind_animation_init(&core);

    assert(dind_animation_dispatch(&core, "tool.fill") == 0);
    dind_animation_set_color(&core, 0, 0xffd02030u);
    assert(dind_animation_fill(&core, 0, 0));
    assert(dind_animation_compose_frame(&core, 0u, pixels));
    assert(pixels[0] == 0xffd02030u);
    assert(pixels[DIND_CANVAS_PIXELS - 1u] == 0xffd02030u);

    assert(dind_animation_dispatch(&core, "layer.add") == 0);
    assert(core.state.layer_count == 2u);
    assert(dind_animation_dispatch(&core, "layer.lock_toggle") == 0);
    assert(dind_animation_action_active(&core, "layer.lock_toggle"));
    assert(!dind_animation_begin_stroke(&core));
    assert(dind_animation_dispatch(&core, "layer.lock_toggle") == 0);

    assert(dind_animation_dispatch(&core, "layer.alpha_lock") == 0);
    assert(dind_animation_dispatch(&core, "tool.pencil") == 0);
    assert(dind_animation_begin_stroke(&core));
    assert(dind_animation_draw_segment(&core, 10, 10, 10, 10));
    dind_animation_end_stroke(&core);
    assert(core.state.frames[0].layers[1] != NULL);
    assert(core.state.frames[0].layers[1]->pixels[10u * DIND_CANVAS_WIDTH + 10u] == 0u);
    assert(dind_animation_dispatch(&core, "layer.alpha_lock") == 0);

    assert(dind_animation_dispatch(&core, "layer.visibility_toggle") == 0);
    assert(!dind_animation_action_active(&core, "layer.visibility_toggle"));
    assert(dind_animation_dispatch(&core, "layer.visibility_toggle") == 0);
    assert(dind_animation_dispatch(&core, "layer.blend_mode_cycle") == 0);
    assert(core.state.layers[1].blend_mode == DIND_BLEND_MULTIPLY);
    assert(dind_animation_dispatch(&core, "layer.group_toggle") == 0);
    assert(core.state.layers[1].group_id != 0u);
    assert(dind_animation_dispatch(&core, "layer.merge_down") == 0);
    assert(core.state.layer_count == 1u);

    assert(dind_animation_dispatch(&core, "timeline.duplicate_frame") == 0);
    assert(dind_animation_dispatch(&core, "onion.enable_toggle") == 0);
    assert(dind_animation_action_active(&core, "onion.enable_toggle"));
    assert(dind_animation_dispatch(&core, "onion.previous_count_decrease") == 0);
    assert(core.state.previous_onion_count == 1u);
    assert(dind_animation_dispatch(&core, "onion.next_count_increase") == 0);
    assert(core.state.next_onion_count == 3u);
    assert(dind_animation_dispatch(&core, "onion.opacity_decrease") == 0);
    assert(core.state.onion_opacity_percent == 30u);
    assert(dind_animation_dispatch(&core, "onion.opacity_increase") == 0);
    assert(core.state.onion_opacity_percent == 35u);
    dind_animation_set_onion_tint(&core, 0, 0xffee0000u);
    dind_animation_set_onion_tint(&core, 1, 0xff00ee00u);
    assert(dind_animation_compose_view(&core, pixels));

    free(pixels);
    dind_animation_destroy(&core);
}

static void test_transport_and_view(void) {
    DindAnimationCore core;
    dind_animation_init(&core);
    assert(dind_animation_dispatch(&core, "transport.play_forward") == 0);
    assert(core.state.playing && core.state.playback_direction == 1);
    assert(dind_animation_tick(&core) == 1);
    assert(core.state.current_frame == 1u);
    assert(dind_animation_dispatch(&core, "transport.play_backward") == 0);
    assert(core.state.playing && core.state.playback_direction == -1);
    assert(dind_animation_tick(&core) == 1);
    assert(core.state.current_frame == 0u);
    assert(dind_animation_dispatch(&core, "transport.realtime_toggle") == 0);
    assert(core.state.realtime == 1u);
    assert(dind_animation_dispatch(&core, "timeline.loop_toggle") == 0);
    assert(core.state.loop_enabled == 1u);
    assert(dind_animation_dispatch(&core, "viewport.grid_toggle") == 0);
    assert(core.state.grid_enabled == 1u);
    assert(dind_animation_dispatch(&core, "viewport.safe_area_toggle") == 0);
    assert(core.state.safe_area_enabled == 1u);
    assert(dind_animation_dispatch(&core, "viewport.camera_toggle") == 0);
    assert(core.state.camera_enabled == 1u);
    assert(dind_animation_dispatch(&core, "viewport.flip_horizontal") == 0);
    assert(core.state.flip_horizontal == 1u);
    assert(dind_animation_dispatch(&core, "viewport.zoom_in") == 0);
    assert(core.state.zoom > 1.0);
    assert(dind_animation_dispatch(&core, "viewport.zoom_out") == 0);
    assert(dind_animation_dispatch(&core, "viewport.fit_to_screen") == 0);
    assert(core.state.zoom == 1.0);
    assert(dind_animation_dispatch(&core, "color.primary_pick") == 1);
    assert(dind_animation_dispatch(&core, "color.secondary_pick") == 1);
    assert(dind_animation_dispatch(&core, "onion.tint_previous") == 1);
    assert(dind_animation_dispatch(&core, "onion.tint_next") == 1);
    assert(dind_animation_dispatch(&core, "project.save") == 1);
    assert(dind_animation_dispatch(&core, "export.sequence") == 1);
    assert(dind_animation_dispatch(&core, "export.video") == 1);
    assert(dind_animation_dispatch(&core, "not.registered") == -1);
    assert(dind_animation_validate(&core));
    dind_animation_destroy(&core);
}

static void test_save_load_and_exports(void) {
    DindAnimationCore core, loaded;
    char directory[4096];
    char project_path[4096];
    char bmp_path[4096];
    uint32_t *pixels = (uint32_t *)calloc(DIND_CANVAS_PIXELS, sizeof(uint32_t));
    assert(pixels != NULL);
#if defined(_WIN32)
    {
        wchar_t wide_directory[MAX_PATH];
        wchar_t wide_file[MAX_PATH];
        assert(GetTempPathW(MAX_PATH, wide_directory) > 0u);
        assert(GetTempFileNameW(wide_directory, L"DND", 0u, wide_file) != 0u);
        DeleteFileW(wide_file);
        assert(CreateDirectoryW(wide_file, NULL) != 0);
        assert(WideCharToMultiByte(CP_UTF8, 0, wide_file, -1, directory,
                                   (int)sizeof(directory), NULL, NULL) > 0);
    }
#else
    (void)snprintf(directory, sizeof(directory), "/tmp/dind-animation-test-%ld", (long)getpid());
    (void)mkdir(directory, 0700);
#endif
    (void)snprintf(project_path, sizeof(project_path), "%s/project.dindanim", directory);
    (void)snprintf(bmp_path, sizeof(bmp_path), "%s/frame.bmp", directory);

    dind_animation_init(&core);
    dind_animation_init(&loaded);
    assert(dind_animation_begin_stroke(&core));
    assert(dind_animation_draw_segment(&core, 1, 2, 8, 2));
    dind_animation_end_stroke(&core);
    assert(dind_animation_save(&core, project_path));
    assert(dind_animation_load(&loaded, project_path));
    assert(dind_animation_validate(&loaded));
    assert(dind_animation_compose_frame(&loaded, 0u, pixels));
    assert((pixels[2u * DIND_CANVAS_WIDTH + 1u] >> 24) == 255u);
    assert(dind_animation_export_bmp(&loaded, 0u, bmp_path));

    dind_animation_destroy(&core);
    dind_animation_destroy(&loaded);
    free(pixels);
    remove(project_path);
    remove(bmp_path);
#if defined(_WIN32)
    {
        wchar_t wide_directory[MAX_PATH];
        assert(test_utf8_to_wide(directory, wide_directory, MAX_PATH) > 0);
        RemoveDirectoryW(wide_directory);
    }
#else
    (void)rmdir(directory);
#endif
}

int main(void) {
    test_catalog();
    test_raster_history_and_frames();
    test_fill_onion_layers_and_tools();
    test_transport_and_view();
    test_save_load_and_exports();
    puts("DIND native animation core: PASS (50 actions / 10 menus)");
    return 0;
}
