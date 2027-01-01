#ifndef DIND_NATIVE_EFFECT_API_H
#define DIND_NATIVE_EFFECT_API_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define DIND_NATIVE_EFFECT_ABI_VERSION 1U
#define DIND_NATIVE_EFFECT_ENTRYPOINT "dind_native_effect_v1"
#define DIND_NATIVE_EFFECT_PIXEL_RGBA8 1U
#define DIND_NATIVE_EFFECT_FLAG_DETERMINISTIC 0x00000001U

typedef struct {
    uint32_t struct_size;
    uint32_t width;
    uint32_t height;
    uint32_t pixel_format;
    uint64_t stride_bytes;
    uint64_t buffer_size;
    uint64_t frame_index;
    uint64_t deterministic_seed;
    uint8_t *pixels;
} DindNativeEffectFrameV1;

typedef struct {
    uint32_t abi_version;
    uint32_t struct_size;
    uint32_t flags;
    const char *module_id;
    int (*process_frame)(DindNativeEffectFrameV1 *frame, char *error, size_t error_capacity);
    void (*shutdown)(void);
} DindNativeEffectApiV1;

#ifdef __cplusplus
}
#endif

#endif
