#ifndef IVHS_DIND_ZIG_H
#define IVHS_DIND_ZIG_H
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
/* ABI v1: 0 success, 1 null output, 2 invalid frame rate, 3 overflow. */
uint32_t ivhs_dind_zig_abi_version(void);
uint8_t ivhs_dind_frames_from_millis(uint64_t duration_ms, uint32_t fps_numerator, uint32_t fps_denominator, uint64_t *out_frames);
#ifdef __cplusplus
}
#endif
#endif
