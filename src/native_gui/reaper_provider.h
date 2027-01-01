#ifndef DIND_REAPER_PROVIDER_H
#define DIND_REAPER_PROVIDER_H

#include <stdint.h>

#if defined(_WIN32)
#  if defined(DIND_REAPER_PROVIDER_BUILD)
#    define DIND_REAPER_PROVIDER_API __declspec(dllexport)
#  else
#    define DIND_REAPER_PROVIDER_API __declspec(dllimport)
#  endif
#else
#  define DIND_REAPER_PROVIDER_API __attribute__((visibility("default")))
#endif

#ifdef __cplusplus
extern "C" {
#endif

#define DIND_REAPER_PROVIDER_ABI_VERSION UINT32_C(1)

DIND_REAPER_PROVIDER_API uint32_t dind_reaper_provider_abi_compatible_v1(uint32_t requested_abi);
DIND_REAPER_PROVIDER_API int32_t dind_reaper_canvas_validate_default_v1(void);
DIND_REAPER_PROVIDER_API int32_t dind_reaper_canvas_tick_v1(uint32_t ticks);
DIND_REAPER_PROVIDER_API int32_t dind_reaper_tool_valid_v1(uint32_t tool_id);
DIND_REAPER_PROVIDER_API int32_t dind_reaper_blend_valid_v1(uint32_t blend_id);

#ifdef __cplusplus
}
#endif

#endif
