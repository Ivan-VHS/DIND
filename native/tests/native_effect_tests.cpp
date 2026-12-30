#include "dind/native_effect.hpp"
#include "reaper/sha256.h"

#include <array>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <iostream>

namespace {
void require(bool condition, const char* message)
{
    if (!condition) {
        std::cerr << "FAILED: " << message << '\n';
        std::exit(EXIT_FAILURE);
    }
}

bool fileSha256(const char* path, char output[65])
{
    std::FILE* file = std::fopen(path, "rb");
    if (file == nullptr) {
        return false;
    }
    ReaperSha256Context digest;
    reaper_sha256_init(&digest);
    std::array<unsigned char, 16384u> buffer{};
    std::size_t count = 0u;
    while ((count = std::fread(buffer.data(), 1u, buffer.size(), file)) != 0u) {
        if (!reaper_sha256_update(&digest, buffer.data(), count)) {
            (void)std::fclose(file);
            return false;
        }
    }
    const bool readOk = std::ferror(file) == 0;
    (void)std::fclose(file);
    if (!readOk) {
        return false;
    }
    std::array<unsigned char, 32u> bytes{};
    reaper_sha256_final(&digest, bytes.data());
    reaper_sha256_hex(bytes.data(), output);
    return true;
}
} // namespace

int main(int argc, char** argv)
{
    require(argc == 2, "test requires the built native effect module path");
    char digest[65]{};
    require(fileSha256(argv[1], digest), "native effect digest should be readable");

    dind::NativeEffectModule effect;
    QString error;
    const QByteArray wrongPin(64, '0');
    require(!effect.load(argv[1], wrongPin, &error),
            "module with a mismatched SHA-256 pin must be rejected");
    require(!effect.isLoaded(), "rejected module must not become visible");

    require(effect.load(argv[1], QByteArray(digest), &error),
            "correctly pinned native effect should load");
    require(effect.isLoaded(), "loaded native effect should report ready");
    require(effect.moduleId() == QStringLiteral("fixture.increment-red"),
            "loaded module ID should match the plugin descriptor");

    std::array<std::uint8_t, 8u> pixels{10u, 20u, 30u, 255u, 40u, 50u, 60u, 255u};
    dind::NativeEffectFrameView frame;
    frame.pixels = pixels.data();
    frame.bufferSize = pixels.size();
    frame.width = 2u;
    frame.height = 1u;
    frame.strideBytes = 8u;
    frame.frameIndex = 9u;
    frame.deterministicSeed = 42u;
    require(effect.processFrame(frame, &error), "valid RGBA8 frame should be processed");
    require(pixels[0] == 11u && pixels[4] == 41u,
            "native effect should update the expected red channels");

    auto invalid = frame;
    invalid.strideBytes = 4u;
    require(!effect.processFrame(invalid, &error),
            "undersized stride must be rejected before calling the plugin");
    require(effect.close(&error), "native effect should unload cleanly");
    require(!effect.isLoaded(), "closed module must no longer be reported as loaded");

    std::cout << "DIND_NATIVE_EFFECT_ABI:PASS\n";
    return 0;
}
