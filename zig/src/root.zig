const std = @import("std");

export fn ivhs_dind_zig_abi_version() callconv(.c) u32 {
    return 1;
}

/// Converts milliseconds to a ceiling frame count for a rational frame rate.
/// Status: 0 success, 1 null output, 2 invalid frame rate, 3 multiplication overflow.
export fn ivhs_dind_frames_from_millis(
    duration_ms: u64,
    fps_numerator: u32,
    fps_denominator: u32,
    out_frames: ?*u64,
) callconv(.c) u8 {
    const destination = out_frames orelse return 1;
    if (fps_numerator == 0 or fps_denominator == 0) return 2;

    const product = @mulWithOverflow(duration_ms, @as(u64, fps_numerator));
    if (product[1] != 0) return 3;
    const divisor = @as(u64, 1000) * @as(u64, fps_denominator);
    const whole = product[0] / divisor;
    const remainder = product[0] % divisor;
    destination.* = whole + @as(u64, if (remainder == 0) 0 else 1);
    return 0;
}

test "rational timebase converts exact frame counts" {
    var frames: u64 = 0;
    try std.testing.expectEqual(@as(u8, 0), ivhs_dind_frames_from_millis(1000, 24, 1, &frames));
    try std.testing.expectEqual(@as(u64, 24), frames);
}

test "rational timebase rounds partial frames upward" {
    var frames: u64 = 0;
    try std.testing.expectEqual(@as(u8, 0), ivhs_dind_frames_from_millis(1001, 30, 1, &frames));
    try std.testing.expectEqual(@as(u64, 31), frames);
    try std.testing.expectEqual(@as(u8, 2), ivhs_dind_frames_from_millis(100, 0, 1, &frames));
    try std.testing.expectEqual(@as(u8, 1), ivhs_dind_frames_from_millis(100, 30, 1, null));
}
