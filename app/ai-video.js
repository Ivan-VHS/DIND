/* DIND local AI-generation request handoff.
 * This creates a request manifest only; it never calls a model or claims a render.
 */
(function () {
  "use strict";

  const byId = (id) => document.getElementById(id);
  const form = byId("ai-generation-form");
  if (!form) return;

  const output = byId("ai-generation-output");
  const status = byId("ai-generation-status");
  const exportButton = byId("btn-ai-export");
  let latestManifest = null;

  function makeRequest() {
    const genre = byId("ai-genre").value;
    const prompt = byId("ai-prompt").value.trim();
    const width = Number(byId("ai-width").value);
    const height = Number(byId("ai-height").value);
    const fps = Number(byId("ai-fps").value);
    const seconds = Number(byId("ai-duration").value);
    const seed = Number(byId("ai-seed").value);
    const styleByGenre = {
      anime: "anime_cinematic",
      film: "live_action_cinema",
      cartoon: "stylized_3d"
    };

    if (!prompt) throw new Error("Enter a visual prompt before building the request.");
    if (!Number.isInteger(width) || !Number.isInteger(height) || width < 256 || height < 256 || width > 8192 || height > 8192) {
      throw new Error("Frame dimensions must be integers between 256 and 8192.");
    }
    if (![12, 15, 24, 25, 30, 48, 50, 60].includes(fps)) {
      throw new Error("Choose a supported integer frame rate.");
    }
    if (!Number.isFinite(seconds) || seconds <= 0 || seconds > 3600) {
      throw new Error("Duration must be greater than zero and no more than 3600 seconds.");
    }
    if (!Number.isInteger(seed) || seed < 0 || seed > 4294967295) {
      throw new Error("Seed must be an unsigned 32-bit integer.");
    }

    const projectName = (byId("project-name")?.value || "dind-project")
      .toLowerCase().replace(/[^a-z0-9]+/g, "-").replace(/^-|-$/g, "") || "dind-project";

    return {
      schema: "dind.video_request.v1",
      project_id: projectName,
      request_id: "web-" + Date.now().toString(36),
      prompt,
      negative_prompt: "identity drift, malformed anatomy, missing frames, flicker, watermark, unreadable text",
      mode: "text_to_video",
      style_id: styleByGenre[genre],
      production_genre: genre,
      provider_id: "auto",
      model_id: "auto",
      width,
      height,
      fps,
      fps_num: fps,
      fps_den: 1,
      duration_frames: Math.round(seconds * fps),
      seed,
      auto_storyboard: true,
      shot_plan: [],
      references: [],
      camera_prompt: "motivated camera movement, stable horizon, coherent parallax",
      lens_profile: "auto",
      lighting_prompt: "motivated, coherent lighting with stable direction",
      motion_prompt: "natural motion with consistent identity and anatomy",
      color_prompt: "consistent shot-to-shot color script",
      mood: "cinematic",
      audio_mode: "none",
      consistency_check: true,
      repair_flicker: false,
      upscale: false,
      captions: false,
      output_format: "mp4",
      output_path: "deliveries/" + projectName + ".mp4",
      max_retries: 2
    };
  }

  form.addEventListener("submit", function (event) {
    event.preventDefault();
    try {
      const request = makeRequest();
      latestManifest = {
        schema: "dind.web_generation_handoff.v1",
        execution_status: "PLAN_ONLY_REAPER_HOST_ADAPTER_REQUIRED",
        host_execution_required: true,
        request
      };
      output.textContent = JSON.stringify(latestManifest, null, 2);
      status.textContent = "Request validated locally. No model was contacted and no video was rendered.";
      exportButton.disabled = false;
    } catch (error) {
      latestManifest = null;
      output.textContent = "";
      status.textContent = error && error.message ? error.message : "Could not build request.";
      exportButton.disabled = true;
    }
  });

  exportButton.addEventListener("click", function () {
    if (!latestManifest) return;
    const blob = new Blob([JSON.stringify(latestManifest, null, 2)], { type: "application/json" });
    const url = URL.createObjectURL(blob);
    const link = document.createElement("a");
    link.href = url;
    link.download = "dind-generation-request.dind.request.json";
    document.body.appendChild(link);
    link.click();
    link.remove();
    URL.revokeObjectURL(url);
    status.textContent = "Request manifest exported for the Reaper/host pipeline. Inference has not started.";
  });
})();
