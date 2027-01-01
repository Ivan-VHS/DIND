#include "dind_reaper_provider.h"
#include "animation_core.h"

#include <stdint.h>

uint32_t dind_reaper_provider_abi_compatible_v1(uint32_t requested_abi) {
    return requested_abi == DIND_REAPER_PROVIDER_ABI_VERSION ? UINT32_C(1) : UINT32_C(0);
}

int32_t dind_reaper_canvas_validate_default_v1(void) {
    DindAnimationCore core;
    int valid;
    dind_animation_init(&core);
    valid = dind_animation_validate(&core);
    dind_animation_destroy(&core);
    return valid == 1 ? 1 : 0;
}

int32_t dind_reaper_canvas_tick_v1(uint32_t ticks) {
    DindAnimationCore core;
    uint32_t index;
    int result = 1;
    if (ticks > 100000U) return -1;
    dind_animation_init(&core);
    if (dind_animation_validate(&core) != 1) {
        dind_animation_destroy(&core);
        return -2;
    }
    for (index = 0U; index < ticks; ++index) {
        if (dind_animation_tick(&core) < 0 || dind_animation_validate(&core) != 1) {
            result = 0;
            break;
        }
    }
    dind_animation_destroy(&core);
    return result;
}

int32_t dind_reaper_tool_valid_v1(uint32_t tool_id) {
    return tool_id < 9U && dind_animation_tool_name(tool_id) != NULL ? 1 : 0;
}

int32_t dind_reaper_blend_valid_v1(uint32_t blend_id) {
    return blend_id < 4U && dind_animation_blend_name(blend_id) != NULL ? 1 : 0;
}
