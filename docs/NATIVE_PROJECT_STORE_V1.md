# DIND native project store v1

**Implementation:** `native/src/project.cpp`  
**Public API:** `native/include/dind/project.hpp`  
**Build target:** `dind_project_model`  
**Test:** `dind.project-model`

## Role and format boundary

The Qt 6 C++20 `ProjectDocument` is the native project's lightweight media/track/clip store. Its current `schemaVersion: 1` JSON format is a native model format with millisecond time fields and flat asset, track and clip arrays.

It is **not** the richer production-planner contract `dind.project.v1` in `contracts/dind.project.v1.schema.json`, which uses a project object, rational frame rate, frame-based duration and nested track clips/keyframes. These formats have different owners and must not be silently treated as interchangeable. A migration requires an explicit versioned adapter and round-trip compatibility tests.

## Native store v1 shape

```json
{
  "schemaVersion": 1,
  "name": "Untitled film",
  "width": 1920,
  "height": 1080,
  "frameRate": 24,
  "assets": [],
  "tracks": [],
  "clips": []
}
```

- Project name is non-empty; width and height are 1–16384; frame rate is 1–240.
- Each asset has a unique ID, non-empty path, media kind and non-negative integer `durationMs`.
- Each track has a unique ID, non-empty name/kind and explicit boolean `muted`/`locked`.
- Each clip has a unique ID, references an existing asset and track, has a non-negative `positionMs` and positive `durationMs`.
- Duration and clip time values are bounded to the exact-integer range of JSON numbers (2^53−1); clip end time may not exceed that limit.
- Both load and save are limited to 32 MiB; a document written by this store can therefore be read by the same version. Unknown fields are rejected for schema version 1.

## Load transaction

The loader parses into a temporary candidate. It validates the top-level shape, scalar types, arrays, entry objects, exact integer values, media kind, object references and semantic time bounds before assigning the candidate to the caller's project.

```text
read bounded file
      |
      v
parse JSON object
      |
      v
check v1 keys and field types
      |
      v
build temporary project
      |
      v
validate unique IDs and references
      |
      +---- failure ---> return error; caller's project is unchanged
      |
      v
commit candidate to caller
```

Saving validates first and uses Qt `QSaveFile` to write and commit the replacement atomically.

## Verification

The native CTest covers default project creation, media extension classification, valid model validation, save/load round-trip, invalid clip references, wrong JSON types, fractional milliseconds, wrong boolean types, unknown top-level fields, out-of-range exact JSON integers, oversized save rejection and load failure without mutating the already loaded project.

Run from the repository root:

```sh
cmake -S . -B build -DBUILD_TESTING=ON
cmake --build build --target dind-project-tests --parallel
ctest --test-dir build -R "^dind.project-model$" --output-on-failure
```

Assertions are enabled for this test target in Debug and Release builds.

## Non-goals

This module does not decode video/audio, render a timeline, execute inference, composite frames, encode or mux a delivery master. It persists and validates the native media/track/clip model only.
