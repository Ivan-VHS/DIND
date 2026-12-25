# DIND Host Adapter 1.0

This process is the **transport/media boundary**, not the application layer. Reaper creates the project, shot order, prompts, character locks, task dependencies, approval flags and versioned execution request. The host adapter reads that request, submits image/video tasks to ComfyUI, retrieves generated files, performs deterministic FFmpeg stitching/encoding, and writes a render receipt. It does not invent shots or rewrite the Reaper task graph.

## Requirements

- Python 3.10 or newer (standard library only).
- Reaper runtime from \`Ivan-VHS/Reaper\`, with the DIND sources on the module path.
- ComfyUI reachable over HTTP(S), with the required image/video workflow nodes and model weights installed.
- FFmpeg with \`libx264\`; \`ffprobe\` is strongly recommended for master inspection.
- Enough disk space for source chunks, normalized segments, handoff frames and the MP4 master.

## Configure ComfyUI

1. In ComfyUI, build two workflows: an image workflow (character model sheet + approved keyframes) and a video workflow (shot chunk generation).
2. Export each workflow as **API format** and place them at \`workflows/dind-image-api.json\` and \`workflows/dind-video-api.json\`.
3. Copy \`config/comfyui-bindings.example.json\` to \`config/comfyui-bindings.json\`.
4. Edit every \`node_id\` and \`input\` mapping to match your exported workflow. The IDs in the example are illustrative; they are not guaranteed to match an installed graph. The video workflow should expose prompt/negative prompt, seed, dimensions, FPS, requested frame count, a start/reference image, and a video output node. It should accept the uploaded preceding-chunk final frame for continuity.
5. Ensure the output node returns a video artifact (\`videos\`, \`gifs\`, or the configured output key) for video jobs and an image artifact for image jobs. The adapter fails closed when output type or configured node mapping is wrong.

For a local ComfyUI instance, the default URL is \`http://127.0.0.1:8188\`. Set \`DIND_COMFYUI_URL\` to use another address and \`DIND_COMFYUI_API_KEY\` when the endpoint requires bearer authentication. Never commit API keys or private workflows containing credentials.

## Run the short anime sample

From the DIND repository root:

\`\`\`sh
mkdir -p output
python -m reaper --check dind_studio.rpr
python -m reaper tests/test_dind_studio.rpr
python -m reaper examples/short-anime/short_anime.rpr
python host/dind_host.py doctor
\`\`\`

The sample writes \`output/moon_signal.execution.json\`. Generation is intentionally disabled by default. Review the ComfyUI graphs, local model choices, costs and destination first; then change all four \`approvals\` fields in the sample to \`true\` and regenerate the execution JSON:

- \`image_generation\`
- \`video_generation\`
- \`master_encode\`
- \`external_provider_calls\`

Only then run:

\`\`\`sh
python host/dind_host.py render output/moon_signal.execution.json \\
  --bindings config/comfyui-bindings.json \\
  --execute
\`\`\`

To attach audio, first export a mastered WAV from VentuSample and pass it explicitly:

\`\`\`sh
python host/dind_host.py render output/moon_signal.execution.json \\
  --bindings config/comfyui-bindings.json \\
  --audio-file /absolute/path/to/ventusample-master.wav \\
  --execute
\`\`\`

The adapter checks all requested workflows and input mappings before contacting ComfyUI, enforces contiguous chunk ranges and sequential handoffs, persists completed job outputs for reruns, removes declared overlap frames, encodes H.264 MP4, checks dimensions and frame count with \`ffprobe\` when available, and writes \`render-receipt.json\`. A receipt status of \`MP4_MASTER_ENCODED_QC_REVIEW_REQUIRED\` means the file exists and technical checks ran; it does **not** mean artistic, identity, anatomy, temporal or director sign-off passed. Publication remains disabled.

## Subsystem boundaries

- **Reaper** owns all application logic and authors the request. This host adapter is not a second scripting language or alternate planner.
- **VentuSample** owns audio synthesis, DSP, audio graph and mastering. DIND accepts a WAV export; it does not copy VentuSample's DSP or claim its CINEFORGE descriptive prompt is neural text-to-audio.
- **Potreby** can supply source-attributed motion clips. The optional \`--motion-clip\` importer currently accepts an already normalized \`dind.motion-clip.v1\` file; the Potreby-to-DIND converter remains a separate integration task. Potreby's skeletal/vector motion declarations are not raster sprite-sheet assets.
- **Pytyliki**, **OPlague** and **Kaskad** are read-only evidence imports. They inform host characterization/provenance; they do not silently tune the machine, install drivers, or certify visual quality.
- **DAK/Mora** is a future local launch/capability boundary; **SAM** remains the independent fail-closed release gate; **Kungen** is the learning/documentation surface. They are mapped by contracts, not falsely represented as active calls from this adapter.

## Limits

The bridge is usable only after a matching ComfyUI API graph, models, node mappings and FFmpeg are installed. It currently executes image and video tasks; VFX simulation, final shot grading, temporal vision QC, audio generation/mix and advanced compositing stay delegated. \`--audio-file\` is a manual file exchange with VentuSample, not an automatic VentuSample process launch. A real MP4 can be produced with this pipeline, but its creative quality still needs human review and the full delegated stages need their own adapters for a complete studio-grade finish.
