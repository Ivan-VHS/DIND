#include "dind_reaper_provider.h"

#include <assert.h>
#include <stdint.h>

int main(void) {
    assert(dind_reaper_provider_abi_compatible_v1(1U) == 1U);
    assert(dind_reaper_provider_abi_compatible_v1(2U) == 0U);
    assert(dind_reaper_canvas_validate_default_v1() == 1);
    assert(dind_reaper_canvas_tick_v1(0U) == 1);
    assert(dind_reaper_canvas_tick_v1(60U) == 1);
    assert(dind_reaper_canvas_tick_v1(100001U) == -1);

    assert(dind_reaper_tool_valid_v1(0U) == 1);
    assert(dind_reaper_tool_valid_v1(8U) == 1);
    assert(dind_reaper_tool_valid_v1(9U) == 0);
    assert(dind_reaper_blend_valid_v1(0U) == 1);
    assert(dind_reaper_blend_valid_v1(3U) == 1);
    assert(dind_reaper_blend_valid_v1(4U) == 0);
    return 0;
}
