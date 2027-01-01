# DIND cinematic shot handoff for HopeYouRise

DIND owns the editorial timeline, shot ranges, authored camera keyframes and media handoff. HYR owns runtime camera evaluation and render execution; it does not become a non-linear editor.

A shot descriptor binds a source revision, rational timebase, inclusive frame range, camera projection/keyframes, rack-focus points and a named render-quality profile. Optional LUT and post-processing names are requests only. They are resolved against runtime capability and accessibility settings before the render graph is compiled.

The handoff preserves an important separation: a shot's frame index is presentation time, not an authoritative gameplay tick. For replay-based capture, the integration must explicitly map recorded simulation ticks to shot frames and report the mapping in capture provenance. Editing a shot cannot rewrite the underlying simulation log.

The schema validates structure and bounds; no video render, GPU capture or cinematic playback is claimed by adding it.
