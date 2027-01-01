# Rift Warden — cinematic storyboard and motion brief v1

**Status:** authoring brief for DIND. No render, animation cache or final asset is claimed by this specification.

## Visual continuity

The game remains an orbital, phase-locked boss duel. The sequence presents one Warden changing through three masks; it must not imply that three independent boss encounters have been added. Keep Solid/Echo gameplay semantics visible and consistent.

- **Material family:** weathered stone, rusted iron, wet flagstone, aged leather, cracked enamel and translucent rift matter.
- **Color:** umber/charcoal/bone as the foundation; forge amber for practical light; rift violet for Echo; verdigris for the middle mask; restrained blood-crimson for danger.
- **Light:** visible lanterns and forge light are the warm key; moonlit fog and spectral rift glow are the cool fill.
- **Camera language:** monumental vertical silhouettes, foreground debris, mid-ground orbit, distant arches and atmosphere layers.

## Sequence / shot list

| Shot | Duration | Composition | Motion / focus | Light |
|---|---:|---|---|---|
| RW-01 — The Arena | 4 s | Wide vertical reveal with triptych-like framing | Camera descends over wet flagstones; the orbital ring appears as engraved iron | Two practical amber lanterns against cold moon haze |
| RW-02 — Hogfather Mask | 3 s | Low-angle full silhouette | The first mask leans into frame; cleaver and tusks catch a short glint | Forge amber, red reflected light, snow/ash motes |
| RW-03 — Swamp Golem Mask | 3 s | Medium-low, layered depth | Moss and roots flex; violet eyes wake; spores drift through a broken arch | Cold moonlight, green bounce, local violet emission |
| RW-04 — Clockwork Mask | 3 s | Symmetrical courtyard frame | Gear chest turns; execution blade aligns with a warning line | Warm chest glow, rain streaks, cold steel rim |
| RW-05 — Six Seals | 2 s | Front-facing iconographic insert | Six engraved marks illuminate one by one; Solid/Echo alternate | Amber and violet remain distinguishable |
| RW-06 — Counterattack | 2 s | Orbit tracking view | A line traces the next deterministic strike angle before impact | Crimson telegraph, short high-contrast flash |
| RW-07 — Final Seal | 3 s | Vertical silhouette against rift | Sixth seal breaks; fragments fall inward; world light resolves | Amber resolves the violet haze |

## Timing and hand-off

DIND's cinematic timeline is authored at 24 fps; DAK simulation remains 60 Hz. Every gameplay event marker must carry the DAK tick index alongside its timecode. Do not convert a 36-tick counterattack cadence into a loosely timed animation event. Use the game event as the source and let DIND interpolate motion between markers.

## Delivery checks

- Keep a separate source asset, animation cache, render and final-delivery record.
- Maintain material roughness and weathering detail without hiding gameplay silhouettes.
- Keep telegraph, player orbit and boss position legible at 16:9 and a 9:16 crop.
- Preserve color distinction for Solid/Echo without relying on hue alone.
- Store renders with the source scene and settings; never label a storyboard as a completed render.
