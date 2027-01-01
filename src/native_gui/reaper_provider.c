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


#include "reaper/provider_sdk_v1.h"

static ReaperTypedStatus dind_canvas_tick_handler(
    void *context, const ReaperTypedValue *arguments, size_t count, ReaperTypedValue *result
) {
    (void)context;
    if (arguments == NULL || result == NULL || count != 1U ||
        arguments[0].kind != REAPER_TYPED_U64 || arguments[0].as.u64 > UINT32_MAX)
        return REAPER_TYPED_INVALID_ARGUMENT;
    const int32_t status = dind_reaper_canvas_tick_v1((uint32_t)arguments[0].as.u64);
    if (status < 0) return REAPER_TYPED_HANDLER_ERROR;
    result->kind = REAPER_TYPED_I64;
    result->flags = 0U;
    result->as.i64 = status;
    return REAPER_TYPED_OK;
}

int32_t reaper_provider_register_v1(const ReaperProviderHostV1 *host) {
    static const ReaperTypedArgumentSpec args[] = {{.kind = REAPER_TYPED_U64}};
    static const ReaperTypedOperationSpec operation = {
        .domain = "canvas", .name = "tick",
        .abi_major = 1U, .abi_minor = 0U, .required_capabilities = 0U,
        .arguments = args, .argument_count = 1U,
        .result = {.kind = REAPER_TYPED_I64},
        .handler = dind_canvas_tick_handler, .context = NULL
    };
    static const ReaperProviderExportV1 provider_export = {
        .struct_size = (uint32_t)sizeof(ReaperProviderExportV1),
        .contract_suffix = "canvas.tick",
        .domain = "canvas", .name = "tick",
        .abi_major = 1U, .abi_minor = 0U, .effects = 0U,
        .operation = &operation
    };
    if (host == NULL || host->struct_size < (uint32_t)sizeof(*host) ||
        host->abi_version != REAPER_PROVIDER_SDK_ABI_VERSION ||
        host->identity == NULL || host->register_export == NULL)
        return REAPER_PROVIDER_SDK_ABI_MISMATCH;
    return host->register_export(host->context, &provider_export);
}
