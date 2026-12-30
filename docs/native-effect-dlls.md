# Native effect modules (DLL / SO / dylib)

DIND can host trusted native image-effect modules through a versioned C ABI. This is an optional render-worker extension point; it is not a second compositor, a media decoder, or a general-purpose plugin manager.

## Build integration

Native effects are disabled by default. Enable them only when a local Reaper checkout provides the shared, SHA-256-pinned native-module loader:

```sh
cmake -S . -B build \
  -DDIND_ENABLE_NATIVE_EFFECTS=ON \
  -DDIND_REAPER_SOURCE_DIR=/path/to/Reaper
cmake --build build
ctest --test-dir build --output-on-failure
```

The feature builds the `dind_native_effects` target. Without a compatible `reaper_native_module` target, configuration fails rather than falling back to an unpinned loader.

## ABI v1

A module exports one entrypoint:

```c
const DindNativeEffectApiV1 *dind_native_effect_v1(void);
```

The descriptor must declare ABI version 1, its full structure size, a stable module ID, a frame callback and `DIND_NATIVE_EFFECT_FLAG_DETERMINISTIC`. The callback receives a bounded RGBA8 frame view containing dimensions, stride, byte length, frame index and deterministic seed.

DIND checks the descriptor before publishing the module. Each frame is checked for non-null pixels, non-zero dimensions, the 16,384-pixel dimension limit, adequate stride and a buffer no larger than 512 MiB. A module that does not declare deterministic processing is rejected.

## Trust and lifecycle

- The caller supplies the exact module path and pinned lowercase SHA-256 digest. DIND does not scan project directories or load DLLs automatically.
- Reaper verifies the module digest before loading and resolves only the requested ABI entrypoint.
- A native effect executes inside the DIND process. A digest pins bytes; it does not sandbox code or prove publisher identity. Only load modules whose source and provenance are trusted.
- Module loading, processing and unloading belong to the render worker. Do not call them from the UI or audio callback.
- The caller must serialize processing against unload and keep frame memory alive for the complete callback.
- The plugin may mutate only the supplied frame buffer. Project state, media paths, audio, host settings and delivery state remain owned by DIND.

## Verification

The optional CTest fixture exercises a pinned module, descriptor validation, deterministic frame metadata, bounded RGBA8 processing, SHA mismatch rejection and unload. A test target being present is not evidence that a render has been produced or visually approved.
