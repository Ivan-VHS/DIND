# Imported DIND studio archive review

Reviewed attachments:

- `DIND_pure_rpr_v2_66MB.zip`
- `DIND_rpr_studio_66MB.zip`

## Rewritten into canonical Reaper source

The useful, bounded design data from the supplied studio files is integrated into the existing DIND Reaper application:

- lens metadata for Helios-44-2, Helios-40, Industar-50-2 and Industar-61 L/Z;
- explicit optical character tags and mount metadata;
- editorial audio roles and frame-ranged cue records;
- deterministic 2D point-particle kinematics under constant acceleration.

These are data/logic contracts. They do not claim optical ray tracing, PCM processing or GPU particle rendering.

## Why the 66 MiB table was not copied

The supplied `dind_animation_video_anime_v2.rpr` file begins with pseudo-language declarations (`module`, `config`, `tool`) rather than the current Reaper grammar. It contains 512,610 `anim_frame_lut` records, with 7,768 distinct complete rows and a dangling incomplete `anim_` at EOF. The rows are repeated opaque symbolic tuples; no pixel layout, LUT encoding, color transform or interpolation contract is defined. Copying those rows into the application would add a large inert data table, not a functioning renderer.

The companion `dind_lut_lut_bank.bin` is 69,206,016 bytes, has no documented binary schema or recognizable image/LUT header, and cannot safely be interpreted as a LUT bank. It is not included as runtime data.

The supplied `dind_studio.rpr` and `optics_profiles.rpr` contain pseudo-declarations such as `pipeline`, `stage` and `preset`. Their supported intent has been rewritten as ordinary Reaper modules with validation.

## Integration boundaries

DIND's existing foundation remains the canonical source of project, timeline, storyboard, rig, compositor, render-profile and studio-shell semantics. No parallel replacement timeline or project model is introduced here.

A lens catalogue is not a physical optical simulation. Audio cue metadata is not an audio engine. A point-particle equation is not a production VFX solver. The compositor graph and render preflight still require real host engines before media can be rendered or encoded.
