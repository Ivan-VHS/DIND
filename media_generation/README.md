# DIND: media-generation quality lane

A production workflow for higher-quality images, animated GIFs, video shots and sound, with continuity and verifiable delivery.

## Quick use

Build a structured ChatGPT prompt:

```bash
python media_generation/prompt_builder.py --modality image --brief "Describe the key visual"
python media_generation/prompt_builder.py --modality gif --brief "One continuous readable motion" --motion "Stable framing; return to first pose"
python media_generation/prompt_builder.py --modality video --brief "Describe the sequence" --camera "One motivated camera move per shot"
python media_generation/prompt_builder.py --modality audio --brief "Describe the sound cue" --audio "Separate ambience, effects and score"
```

Generate a PNG or GIF directly with the GPT Image API (API billing is separate from a ChatGPT subscription):

```bash
set OPENAI_API_KEY=your_key
python media_generation/dind_openai_imageforge.py --kind image --prompt "Production-ready concept art" --output artifacts/concept.png --quality max
python media_generation/dind_openai_imageforge.py --kind gif --prompt "A character waves, fixed camera, loop cleanly" --output artifacts/wave.gif --frames 16 --delay-ms 80
```

Use `--dry-run` to inspect a request without sending it. Keys must stay in environment variables or secret storage.

## Quality and provenance

```bash
python media_generation/quality_gate.py
python media_generation/quality_gate.py --manifest media_generation/assets.manifest.v1.json
python media_generation/quality_gate.py --manifest media_generation/assets.manifest.v1.json --require-approved
python -m unittest discover -s tests -p 'test_media_generation*.py' -v
```

Each manifest record tracks the exact prompt, provider/model, UTC timestamp, rights note, human-review state and SHA-256. The gate rejects path traversal and hash mismatches, and checks available dimensions, frame rates, audio sample rate, channels and bit depth. Install FFmpeg/ffprobe for complete GIF/video/audio inspection.

## Provider boundaries (verified 2027-01-01)

- GPT Image 2.6 can generate still images and animated GIFs; the GIF endpoint accepts 2–16 frames and 20–2,000 ms per frame.
- Sora Web/App and the Sora API were discontinued in 2026. Video generation therefore requires a separately configured provider or a local rendering pipeline; this repository does not pretend a Sora endpoint exists.
- ChatGPT Work sound generation is an interactive workflow, not a public API. It supports instrumental music, sound effects, ambience and speech; sung songs, lyrics and artist-style imitation are not supported.

DIND remains the production authority: a validated plan is not a completed render. Technical checks are necessary but do not replace human visual, editorial or musical review.
