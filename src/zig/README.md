# DIND Zig timeline math

The Zig native module converts millisecond durations to frame counts using a
rational frame rate. It avoids floating-point drift and rounds partial frames
upward, which is useful for bounded timeline extents. It does not own timeline
state, render scheduling or media resources.

Compiler: Zig 0.17.1 (stable). Run `zig fmt --check build.zig src/root.zig`,
`zig build test` and `zig build`. The C ABI is in
`include/ivhs_dind_zig.h`; callers own timeline and media buffers.
