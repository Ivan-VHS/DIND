#pragma once

#include "dind/native_effect_api.h"

#include <QByteArray>
#include <QString>

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <memory>

namespace dind {

struct NativeEffectFrameView final {
    std::uint8_t* pixels{nullptr};
    std::size_t bufferSize{0};
    std::uint32_t width{0};
    std::uint32_t height{0};
    std::size_t strideBytes{0};
    std::uint64_t frameIndex{0};
    std::uint64_t deterministicSeed{0};
};

class NativeEffectModule final {
public:
    static constexpr std::uint32_t AbiVersion = DIND_NATIVE_EFFECT_ABI_VERSION;
    static constexpr std::uint32_t Deterministic = DIND_NATIVE_EFFECT_FLAG_DETERMINISTIC;
    static constexpr std::size_t MaximumFrameBytes = 512u * 1024u * 1024u;
    static constexpr std::uint32_t MaximumDimension = 16384u;

    NativeEffectModule() = default;
    ~NativeEffectModule();

    NativeEffectModule(const NativeEffectModule&) = delete;
    NativeEffectModule& operator=(const NativeEffectModule&) = delete;
    NativeEffectModule(NativeEffectModule&&) = delete;
    NativeEffectModule& operator=(NativeEffectModule&&) = delete;

    [[nodiscard]] bool load(
        const std::filesystem::path& modulePath,
        const QByteArray& expectedSha256,
        QString* error = nullptr);

    [[nodiscard]] bool processFrame(
        const NativeEffectFrameView& frame,
        QString* error = nullptr);

    [[nodiscard]] bool close(QString* error = nullptr);
    [[nodiscard]] bool isLoaded() const noexcept;
    [[nodiscard]] QString moduleId() const;

private:
    struct State;
    std::unique_ptr<State> state_;
};

} // namespace dind
