#include "dind/native_effect_api.h"

#include <stdio.h>

#if defined(_WIN32)
#define DIND_EXPORT __declspec(dllexport)
#else
#define DIND_EXPORT __attribute__((visibility("default")))
#endif

static int process_frame(DindNativeEffectFrameV1 *frame, char *error, size_t error_capacity)
{
    uint32_t y;
    if (frame == NULL || frame->struct_size < sizeof(*frame)
        || frame->pixel_format != DIND_NATIVE_EFFECT_PIXEL_RGBA8
        || frame->pixels == NULL || frame->width == 0u || frame->height == 0u
        || frame->stride_bytes < (uint64_t)frame->width * 4u
        || frame->buffer_size < frame->stride_bytes * frame->height
        || frame->frame_index != 9u || frame->deterministic_seed != 42u) {
        if (error != NULL && error_capacity != 0u) {
            (void)snprintf(error, error_capacity, "frame contract mismatch");
        }
        return 1;
    }
    for (y = 0u; y < frame->height; ++y) {
        uint32_t x;
        uint8_t *row = frame->pixels + (size_t)y * (size_t)frame->stride_bytes;
        for (x = 0u; x < frame->width; ++x) {
            uint8_t *red = &row[(size_t)x * 4u];
            if (*red < 255u) {
                ++*red;
            }
        }
    }
    return 0;
}

static const DindNativeEffectApiV1 API = {
    DIND_NATIVE_EFFECT_ABI_VERSION,
    (uint32_t)sizeof(DindNativeEffectApiV1),
    DIND_NATIVE_EFFECT_FLAG_DETERMINISTIC,
    "fixture.increment-red",
    process_frame,
    NULL
};

DIND_EXPORT const DindNativeEffectApiV1 *dind_native_effect_v1(void)
{
    return &API;
}
