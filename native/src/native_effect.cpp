#include "dind/native_effect.hpp"

#include "reaper/native_module.h"

#include <algorithm>
#include <array>
#include <cstring>
#include <utility>

namespace dind {
namespace {

using EntryPoint = const DindNativeEffectApiV1* (*)(void);

void setError(QString* output, const QString& message)
{
    if (output != nullptr) {
        *output = message;
    }
}

bool validDigest(const QByteArray& value)
{
    if (value.size() != static_cast<qsizetype>(REAPER_NATIVE_MODULE_SHA256_LENGTH)) {
        return false;
    }
    for (const char ch : value) {
        const bool digit = ch >= '0' && ch <= '9';
        const bool lower = ch >= 'a' && ch <= 'f';
        if (!digit && !lower) {
            return false;
        }
    }
    return true;
}

bool validModuleId(const char* value)
{
    if (value == nullptr) {
        return false;
    }
    const auto* terminator = static_cast<const char*>(std::memchr(value, '\0', 129u));
    if (terminator == nullptr || terminator == value) {
        return false;
    }
    for (auto* cursor = value; cursor != terminator; ++cursor) {
        const unsigned char ch = static_cast<unsigned char>(*cursor);
        const bool alpha = (ch >= 'a' && ch <= 'z');
        const bool digit = (ch >= '0' && ch <= '9');
        if (!alpha && !digit && ch != '.' && ch != '-' && ch != '_') {
            return false;
        }
    }
    return true;
}

QString loaderError(const char* detail, const char* fallback)
{
    const char* message = detail != nullptr && detail[0] != '\0' ? detail : fallback;
    return QString::fromUtf8(message);
}

} // namespace

struct NativeEffectModule::State final {
    ReaperNativeModule module{};
    const DindNativeEffectApiV1* api{nullptr};
    QString id;
    bool shutdownCalled{false};
};

NativeEffectModule::~NativeEffectModule()
{
    (void)close();
}

NativeEffectModule::NativeEffectModule(NativeEffectModule&& other) noexcept = default;
NativeEffectModule& NativeEffectModule::operator=(NativeEffectModule&& other) noexcept = default;

bool NativeEffectModule::load(
    const std::filesystem::path& modulePath,
    const QByteArray& expectedSha256,
    QString* error)
{
    if (state_ != nullptr) {
        setError(error, QStringLiteral("a native effect is already loaded"));
        return false;
    }
    if (modulePath.empty() || !validDigest(expectedSha256)) {
        setError(error, QStringLiteral("module path and lowercase 64-character SHA-256 pin are required"));
        return false;
    }

    const auto utf8Path = modulePath.u8string();
    const auto* pathBytes = reinterpret_cast<const char*>(utf8Path.c_str());
    std::array<char, REAPER_NATIVE_MODULE_PATH_CAPACITY> errorText{};
    auto candidate = std::make_unique<State>();
    std::array<char, REAPER_NATIVE_MODULE_SHA256_LENGTH + 1u> digest{};
    std::memcpy(digest.data(), expectedSha256.constData(), REAPER_NATIVE_MODULE_SHA256_LENGTH);

    if (!reaper_native_module_open(
            &candidate->module, pathBytes, digest.data(),
            errorText.data(), errorText.size())) {
        setError(error, loaderError(errorText.data(), "Reaper rejected the native effect module"));
        return false;
    }

    void* symbol = reaper_native_module_symbol(
        &candidate->module, DIND_NATIVE_EFFECT_ENTRYPOINT,
        errorText.data(), errorText.size());
    if (symbol == nullptr) {
        (void)reaper_native_module_close(&candidate->module);
        setError(error, loaderError(errorText.data(), "native effect ABI entrypoint was not found"));
        return false;
    }

    EntryPoint entrypoint = nullptr;
    static_assert(sizeof(entrypoint) == sizeof(symbol),
        "the host ABI requires equal-sized function and data pointers");
    std::memcpy(&entrypoint, &symbol, sizeof(entrypoint));
    const auto* api = entrypoint();
    if (api == nullptr
        || api->abi_version != AbiVersion
        || api->struct_size < sizeof(DindNativeEffectApiV1)
        || (api->flags & Deterministic) == 0u
        || !validModuleId(api->module_id)
        || api->process_frame == nullptr) {
        (void)reaper_native_module_close(&candidate->module);
        setError(error, QStringLiteral(
            "native effect must expose ABI v1, a bounded module ID, a frame callback and deterministic flag"));
        return false;
    }

    candidate->api = api;
    candidate->id = QString::fromUtf8(api->module_id);
    state_ = std::move(candidate);
    setError(error, QString());
    return true;
}

bool NativeEffectModule::processFrame(
    const NativeEffectFrameView& frame,
    QString* error)
{
    if (state_ == nullptr || state_->api == nullptr) {
        setError(error, QStringLiteral("no native effect is loaded"));
        return false;
    }
    if (frame.pixels == nullptr
        || frame.width == 0u || frame.height == 0u
        || frame.width > MaximumDimension || frame.height > MaximumDimension
        ) {
        setError(error, QStringLiteral("frame dimensions or pixel buffer are invalid"));
        return false;
    }
    if (frame.strideBytes < static_cast<std::size_t>(frame.width) * 4u
        || frame.strideBytes > MaximumFrameBytes
        || frame.height > MaximumFrameBytes / frame.strideBytes
        || frame.bufferSize < frame.strideBytes * frame.height
        || frame.bufferSize > MaximumFrameBytes) {
        setError(error, QStringLiteral("RGBA8 frame buffer is outside the supported memory bounds"));
        return false;
    }

    DindNativeEffectFrameV1 nativeFrame{};
    nativeFrame.struct_size = static_cast<std::uint32_t>(sizeof(nativeFrame));
    nativeFrame.width = frame.width;
    nativeFrame.height = frame.height;
    nativeFrame.pixel_format = DIND_NATIVE_EFFECT_PIXEL_RGBA8;
    nativeFrame.stride_bytes = frame.strideBytes;
    nativeFrame.buffer_size = frame.bufferSize;
    nativeFrame.frame_index = frame.frameIndex;
    nativeFrame.deterministic_seed = frame.deterministicSeed;
    nativeFrame.pixels = frame.pixels;

    std::array<char, 512u> errorText{};
    if (state_->api->process_frame(&nativeFrame, errorText.data(), errorText.size()) != 0) {
        setError(error, loaderError(errorText.data(), "native effect rejected the frame"));
        return false;
    }
    setError(error, QString());
    return true;
}

bool NativeEffectModule::close(QString* error)
{
    if (state_ == nullptr) {
        setError(error, QString());
        return true;
    }
    if (!state_->shutdownCalled && state_->api != nullptr && state_->api->shutdown != nullptr) {
        state_->api->shutdown();
        state_->shutdownCalled = true;
    }
    if (!reaper_native_module_close(&state_->module)) {
        setError(error, QStringLiteral("Reaper could not unload the native effect module"));
        return false;
    }
    state_.reset();
    setError(error, QString());
    return true;
}

bool NativeEffectModule::isLoaded() const noexcept
{
    return state_ != nullptr && state_->api != nullptr;
}

QString NativeEffectModule::moduleId() const
{
    return state_ != nullptr ? state_->id : QString();
}

} // namespace dind
