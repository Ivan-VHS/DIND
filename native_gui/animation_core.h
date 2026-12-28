#ifndef DIND_ANIMATION_CORE_H
#define DIND_ANIMATION_CORE_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define DIND_CANVAS_WIDTH 480u
#define DIND_CANVAS_HEIGHT 270u
#define DIND_CANVAS_PIXELS (DIND_CANVAS_WIDTH * DIND_CANVAS_HEIGHT)
#define DIND_MAX_FRAMES 240u
#define DIND_MAX_LAYERS 8u
#define DIND_HISTORY_LIMIT 16u
#define DIND_PROJECT_MEMORY_LIMIT (256u * 1024u * 1024u)

typedef enum {
    DIND_TOOL_PENCIL = 0,
    DIND_TOOL_BRUSH,
    DIND_TOOL_ERASER,
    DIND_TOOL_FILL,
    DIND_TOOL_LINE,
    DIND_TOOL_RECT,
    DIND_TOOL_LASSO,
    DIND_TOOL_MOVE,
    DIND_TOOL_ROTATE
} DindTool;

typedef enum {
    DIND_BLEND_NORMAL = 0,
    DIND_BLEND_MULTIPLY,
    DIND_BLEND_SCREEN,
    DIND_BLEND_ADD,
    DIND_BLEND_COUNT
} DindBlendMode;

typedef struct DindCel {
    uint32_t references;
    size_t bytes;
    uint32_t *pixels;
} DindCel;

typedef struct {
    char name[32];
    uint8_t visible;
    uint8_t locked;
    uint8_t alpha_locked;
    uint8_t blend_mode;
    int32_t offset_x;
    int32_t offset_y;
    uint32_t group_id;
} DindLayer;

typedef struct {
    DindCel *layers[DIND_MAX_LAYERS];
    uint16_t exposure;
} DindFrame;

typedef struct {
    DindFrame frames[DIND_MAX_FRAMES];
    DindLayer layers[DIND_MAX_LAYERS];
    uint32_t frame_count;
    uint32_t layer_count;
    uint32_t current_frame;
    uint32_t current_layer;
    uint32_t fps_numerator;
    uint32_t fps_denominator;
    uint32_t loop_start;
    uint32_t loop_end;
    uint32_t playback_ticks_remaining;
    uint32_t primary_color;
    uint32_t secondary_color;
    uint32_t previous_tint;
    uint32_t next_tint;
    uint32_t previous_onion_count;
    uint32_t next_onion_count;
    uint32_t onion_opacity_percent;
    uint32_t hold_cycle_index;
    uint32_t tool;
    uint32_t playing;
    int32_t playback_direction;
    uint32_t loop_enabled;
    uint32_t realtime;
    uint32_t onion_enabled;
    uint32_t grid_enabled;
    uint32_t safe_area_enabled;
    uint32_t camera_enabled;
    uint32_t flip_horizontal;
    uint32_t grouped;
    uint32_t selection_enabled;
    uint8_t selection_mask[(DIND_CANVAS_PIXELS + 7u) / 8u];
    int32_t selection_left;
    int32_t selection_top;
    int32_t selection_right;
    int32_t selection_bottom;
    double zoom;
    uint32_t dirty;
} DindAnimationState;

typedef struct DindAnimationSnapshot DindAnimationSnapshot;

typedef struct {
    DindAnimationState state;
    DindAnimationSnapshot *undo[DIND_HISTORY_LIMIT];
    DindAnimationSnapshot *redo[DIND_HISTORY_LIMIT];
    size_t undo_count;
    size_t redo_count;
    size_t allocated_bytes;
} DindAnimationCore;

/* Core lifecycle and state queries. */
void dind_animation_init(DindAnimationCore *core);
void dind_animation_destroy(DindAnimationCore *core);
int dind_animation_validate(const DindAnimationCore *core);
int dind_animation_can_undo(const DindAnimationCore *core);
int dind_animation_can_redo(const DindAnimationCore *core);
int dind_animation_action_enabled(const DindAnimationCore *core, const char *action_id);
int dind_animation_action_active(const DindAnimationCore *core, const char *action_id);

/* Action dispatch returns 0 on success, 1 for an OS dialog/encoder action,
 * and -1 when the action cannot be completed in the current project state. */
int dind_animation_dispatch(DindAnimationCore *core, const char *action_id);
int dind_animation_tick(DindAnimationCore *core);
void dind_animation_set_color(DindAnimationCore *core, int secondary, uint32_t rgb);
void dind_animation_set_onion_tint(DindAnimationCore *core, int next, uint32_t rgb);

/* Drawing/editing operations. Coordinates are canvas-space integer pixels. */
int dind_animation_begin_stroke(DindAnimationCore *core);
int dind_animation_draw_segment(DindAnimationCore *core, int x1, int y1, int x2, int y2);
void dind_animation_end_stroke(DindAnimationCore *core);
int dind_animation_fill(DindAnimationCore *core, int x, int y);
int dind_animation_set_selection(DindAnimationCore *core, int left, int top,
                                 int right, int bottom);
int dind_animation_set_lasso_selection(DindAnimationCore *core,
                                       const int *x_points, const int *y_points,
                                       size_t point_count);
int dind_animation_move_layer(DindAnimationCore *core, int dx, int dy);
int dind_animation_rotate_layer(DindAnimationCore *core);

/* Frame composition and persistence. Caller supplies DIND_CANVAS_PIXELS pixels. */
int dind_animation_compose_frame(const DindAnimationCore *core, uint32_t frame_index,
                                 uint32_t *output_pixels);
int dind_animation_compose_view(const DindAnimationCore *core, uint32_t *output_pixels);
int dind_animation_save(const DindAnimationCore *core, const char *utf8_path);
int dind_animation_load(DindAnimationCore *core, const char *utf8_path);
int dind_animation_export_bmp(const DindAnimationCore *core, uint32_t frame_index,
                              const char *utf8_path);
int dind_animation_export_sequence(const DindAnimationCore *core,
                                   const char *utf8_directory);

/* Stable values for UI status reporting. */
const char *dind_animation_tool_name(uint32_t tool);
const char *dind_animation_blend_name(uint32_t blend_mode);

#ifdef __cplusplus
}
#endif

#endif /* DIND_ANIMATION_CORE_H */
