# Rift Warden presentation timeline

DIND owns presentation sequencing and media handoff, not gameplay timing. This contract admits bounded deterministic cue descriptors for orbit easing, phase flash, parry freeze, overheat burst and the victory finale. Each event references a simulation tick and uses a bounded duration/easing value.

The presentation queue may read gameplay snapshots but cannot advance, pause or rewrite the simulation tick. This is a timeline contract; it is not a rendered video, shader or animation backend.