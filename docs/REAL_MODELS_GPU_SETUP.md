# DIND: подключение реальных моделей и GPU

Этот документ описывает локальную сборку для первого короткого фильма
«Last Light Courier». Reaper остаётся источником художественной логики, кадров,
персонажей, seed и маршрутов. Python здесь только инфраструктура: проверка
машины, вызов ComfyUI API, передача файлов, FFmpeg и отчёт о происхождении.

## Зафиксированный комплект моделей

| Этап | Модель | Локальные файлы | Лицензия / назначение |
|---|---|---|---|
| Первичный anime character sheet / concept | circlestone-labs/Anima, Base v1 | diffusion_models/anima-base-v1.0.safetensors; text_encoders/qwen_3_06b_base.safetensors; vae/qwen_image_vae.safetensors | Только некоммерческое использование. Нативная text-to-image модель ComfyUI. |
| Reference-conditioned keyframes | Qwen-Image-Edit-2511 Int8 Convrot | diffusion_models/qwen_image_edit_2511_int8_convrot.safetensors; text_encoders/qwen_2.5_vl_7b_fp8_scaled.safetensors; vae/qwen_image_vae.safetensors | Apache-2.0. Int8 template для image editing и более устойчивого сохранения визуальных признаков. |
| Cinema I2V / first-last frame | Wan2.2 I2V A14B | diffusion_models/wan2.2_i2v_high_noise_14B_fp16.safetensors; diffusion_models/wan2.2_i2v_low_noise_14B_fp16.safetensors; text_encoders/umt5_xxl_fp8_e4m3fn_scaled.safetensors; vae/wan_2.1_vae.safetensors | Apache-2.0. Для first/last conditioning используй официальный Wan2.2 14B FLF2V workflow; он использует ту же пару I2V diffusion weights. |
| Low-VRAM fallback (отдельный профиль) | Wan2.2 TI2V-5B | diffusion_models/wan2.2_ti2v_5B_fp16.safetensors; text_encoders/umt5_xxl_fp8_e4m3fn_scaled.safetensors; vae/wan2.2_vae.safetensors | Apache-2.0. 720p@24fps; ComfyUI native offload может работать на меньшем VRAM, но этот вариант нельзя считать first/last-frame-conditioned без соответствующего графа. |

**Лицензионный стоп-фактор:** Anima Base v1 имеет non-commercial license. Первый внутренний
proof film допустим для некоммерческого использования; монетизировать или использовать
его в коммерческом релизе нельзя без отдельного разрешения или замены Anima на модель
с подходящей коммерческой лицензией. Остальные модели в таблице указаны как Apache-2.0
в опубликованных карточках/документации. Перед публикацией перепроверь лицензию
конкретной скачанной ревизии.

## Официальные страницы и загрузка

Обнови ComfyUI до версии, в которой доступны актуальные Workflow Templates. Скачивай
веса через ссылки из официальных страниц моделей или через template UI. Не коммить
веса, приватные workflow exports, API tokens или user media в Git.

- Anima Base v1: https://docs.comfy.org/tutorials/image/anima/anima
- Qwen-Image-Edit-2511: https://docs.comfy.org/tutorials/image/qwen/qwen-image-edit-2511
- Wan2.2: https://docs.comfy.org/tutorials/video/wan/wan2_2
- Qwen-Image-Edit-2511 model card: https://huggingface.co/Qwen/Qwen-Image-Edit-2511
- Wan2.2-TI2V-5B model card: https://huggingface.co/Wan-AI/Wan2.2-TI2V-5B

## GPU и диски

Для первого production-профиля предпочтительна NVIDIA GPU с CUDA и локальной ComfyUI. AMD GPU с ROCm/HIP также допустимы, когда используемые версии ComfyUI, PyTorch и custom nodes явно поддерживают выбранную AMD GPU; проверь доступную VRAM через `amd-smi` и выполни отдельный короткий smoke render. CUDA и HIP не считаются взаимозаменяемыми runtime.
Registry рекомендует около 48 GiB VRAM как инженерную цель, а не как гарантированный
vendor minimum. Перед длинным рендером сделай smoke render на одном коротком shot;
зафиксируй реальное пиковое использование VRAM и время на кадр. Храни модели на быстром
NVMe. Нужны свободное место под веса, промежуточные кадры, video chunks, временный WAV
и master. 14B Wan + Qwen Edit требуют существенно больше места, чем итоговый MP4.

Запусти ComfyUI на loopback интерфейсе:
    python main.py --listen 127.0.0.1 --port 8188

В каталоге ComfyUI/models размести файлы в diffusion_models, text_encoders, vae и
loras (если workflow использует LoRA). API workflow JSON экспортируй непосредственно
из ComfyUI: Load workflow -> Save (API Format). Node IDs в config/hybrid.local.json
должны совпадать с реальным API export. Не копируй example node IDs вслепую.

## Workflow exports и host config

Сохрани актуальные API JSON под project root:
- workflows/character_model_sheet_api.json — Anima Base v1, text-to-image;
- workflows/keyframe_still_api.json — Qwen Edit 2511 Int8, принимает character sheet как reference;
- workflows/wan22_i2v_api.json — Wan2.2 14B FLF2V; node bindings должны иметь первый и последний кадр;
- workflows/keyframe_animation_api.json — pose/keyframe-aware граф для anticipation, peak и recovery.
  Это не тот же workflow, что обычный Wan I2V: он должен реально подключать все опорные
  кадры, которые передаёт Reaper/host. Не оставляй optional bindings неподключёнными,
  если нужен pose-conditioned результат.

В локальном config/hybrid.local.json укажи:
- project_root = /var/lib/dind/projects/hybrid-anime;
- comfyui.base_url = http://127.0.0.1:8188;
- operations с точными путями, output_nodes, node IDs и input names;
- audio.ventusample_premix = audio/short_anime_premix.wav;
- finishing LUT только при наличии законного и действительно установленного LUT.

## Проверка перед рендером

На GPU runner установи Python/Reaper runtime, ComfyUI с требуемой версией,
PyTorch CUDA build, FFmpeg и ffprobe. Зарегистрируй self-hosted runner с labels:
self-hosted, linux, x64, gpu. Переменные окружения:
- DIND_HYBRID_CONFIG=/etc/dind/hybrid.local.json
- DIND_HYBRID_PROJECT_ROOT=/var/lib/dind/projects/hybrid-anime
- COMFYUI_MODELS_ROOT=/opt/ComfyUI/models
- DIND_COMFYUI_URL=http://127.0.0.1:8188

Команды до любого инференса:
    python -m reaper --check examples/hybrid_anime.rpr
    python -m reaper tests/test_dind_hybrid_production.rpr
    python tools/dind_hybrid_gpu_preflight.py --registry config/hybrid_model_registry.v1.json --profile first_film_anime --config /etc/dind/hybrid.local.json
    python -m reaper examples/hybrid_anime.rpr > hybrid_request.json
    python tools/dind_hybrid_pipeline.py --manifest hybrid_request.json --config /etc/dind/hybrid.local.json --dry-run

Preflight требует NVIDIA GPU, наличие всех файлов моделей, рабочий ComfyUI API,
все четыре workflow exports, VentuSample premix, FFmpeg/ffprobe. Он записывает
SHA-256 весов в отчёт, но не скачивает модели и не запускает генерацию.
Dry-run проверяет графы и binding-контракт. Только после успешного preflight и
просмотра dry-run оператор отдельно разрешает реальный рендер через manual
GitHub Actions workflow input approve_generation=true.

## План первого фильма и критерии готовности

Первый рендер — короткометражный proof film, уже описанный в Reaper request:
три shots, 24 fps, 1280x720, около 10.1 секунд суммарно. Сначала создай identity sheet,
затем keyframes каждого shot, после этого генерируй motion chunks. Проведи человеческий
perceptual review лиц, рук, костюма, света, экранной оси и переходов. После исправлений
собери финальный H.264/AAC MP4 и MP3 sidecar из утверждённого VentuSample WAV.

Готовым фильм считается только если:
- все Reaper checks / acceptance tests завершились PASS;
- все workflow/model hashes записаны;
- все shot clips существуют и проходят ffprobe/decode QC;
- MP4, MP3, VentuSample WAV и QC/provenance manifest существуют;
- человек подтвердил identity, anatomy, timing, edit, sound и финальный master.

Отсутствие GPU, workflow graph, модели или master WAV — BLOCKED, а не успешный
демо-рендер. Runner не подменяет отсутствующие production assets заглушками.
