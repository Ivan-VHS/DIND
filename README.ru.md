# DIND AI Production Studio 5.0

<p align="center"><strong>Нативная для Reaper контрольная плоскость производства AI-аниме, мультфильмов и кино.</strong></p>
<p align="center">[English (US)](README.md) · [Українська](README.uk.md) · [简体中文](README.zh-CN.md) · [Русский](README.ru.md)</p>

[Project Atlas](https://cdn.jsdelivr.net/gh/Ivan-VHS/DIND@main/PROJECT_ATLAS.html) · [Manifest](project-atlas/atlas.json) · [Atlas builder](tools/project_atlas.py)

## Обзор

DIND Studio превращает творческий запрос в типизированный проверяемый производственный план: от режиссёрского замысла, сцен и storyboard до библии персонажей, keyframe, анимации, VFX, цветокоррекции, звука и master-QC. Стабильная точка входа — `dind_studio.rpr`; orchestration реализована на Reaper, а результат оформляется как детерминированный work order `dind.job.v1`.

## Производственный pipeline

1. Режиссёрский профиль и драматический замысел.
2. Покрытие сцен, постановка кадров и storyboard-панели.
3. Версионированная character bible: модельные листы, ракурсы, эмоции и инварианты идентичности.
4. Согласованная pose-to-pose генерация keyframe (genga).
5. Управление root/body/facial motion и камерой.
6. Анимация промежуточных кадров (douga), chunked video generation и передача кадров между сегментами.
7. Проверки идентичности, анатомии, палитры, оси камеры и временной целостности; ограниченный repair и обязательный повторный QC.
8. Слои VFX/CGI, AOV и планы compositing.
9. Мотивированное освещение, color script, grade и display transform.
10. Диалоги/ADR, Foley, ambience, score, stem mix, picture encode, mux и master QC.

## Reaper API

```rpr
import "dind_studio.rpr" as dind

make result := dind["build_director_production_plan"](request)
assert(result[0] == "PLAN_READY", "DIND production plan must validate")
```

Импортируйте корневой модуль и вызывайте `build_director_production_plan`. Запрос включает project, scenes, shots, characters, director, grade, audio, provider, workflow и delivery. `tests/test_dind_studio.rpr` — исполняемый acceptance fixture для полного производственного плана. Это пример контракта, а не готовый фильм.

## Контракт Host Adapter

Модуль Reaper создаёт детерминированные work order `dind.job.v1`; он не утверждает, что фильм уже отрендерен. Отдельно установленный и авторизованный DIND Host Adapter должен проверять графы provider workflow и возможности моделей, требовать одобрения для генерации и постобработки, отправлять/опрашивать/отменять/возобновлять provider jobs с idempotency keys, передавать последний кадр предыдущего chunk следующему, получать медиа и QC-свидетельства, проверять checksums и сохранять manifest артефактов. Job остаётся host-required, пока адаптер не вернёт артефакт и доказательства.

## Расширение prompt-to-video

Расширение prompt-to-video находится в `src/ai_video_v4/dind_main.rpr` (engine 4.1.0), совместимые entry point доступны через `src/dind_main.rpr`. Оно превращает свободный prompt в утверждённый storyboard request, проверяет сгенерированные планы кадров и строит provider-neutral планы генерации, continuity, animation, VFX/compositing, NLE и delivery. Контракты провайдеров включают локальный ComfyUI, Comfy API v2 и общий асинхронный HTTP adapter. Engine планирует и проверяет задания; inference и обработка медиа выполняются Host Adapter.

## Локальная генерация изображений

DIND использует Reaper ImageForge для локального создания style frames, концепций персонажей и окружения. Установите optional extra в репозитории Reaper и запустите `reaper-imageforge serve --host 127.0.0.1 --port 8765`. Веса foundation models не поставляются. Созданные stills являются кандидатами на ресурсы, а не готовыми анимированными кадрами. DIND отвечает за творческий контекст и review, Reaper — за загрузку моделей и inference.

## Путь short-anime

Путь short-anime включает `src/dind_short_anime.rpr`, пример `examples/short_anime.rpr` и host adapter в `tools/source_bundle.part-00` … `part-04`. Установка: `python tools/assemble_source_bundle.py --extract`. ComfyUI выполняет GPU inference, FFmpeg собирает и mux-ит MP4, VentuSample предоставляет mastered WAV. Другие проекты передают только ограниченные свидетельства/metadata в пределах своих ролей. Начинайте с `--dry-run`; реальный рендер требует локального ComfyUI workflow, весов моделей, FFmpeg/ffprobe, аудио и явного `--approve`. Модели и готовый MP4 не поставляются.

## Локальная GPU-доставка

Ручной self-hosted GPU workflow `render-short-anime.yml` поддерживает локальный GPU runner; Windows-сценарий доступен через `render-short-anime-windows.yml`. Требуются настроенные ComfyUI/Wan 2.2, FFmpeg/ffprobe, Reaper runtime, конфигурация host и mastered WAV в заданной директории. По умолчанию workflow работает в dry-run; генерация требует явного подтверждения. Точные Linux/Windows пути и настройки runner описаны в setup guide.

## Проверка

```sh
python -m reaper --check dind_studio.rpr
python -m reaper tests/test_dind_studio.rpr
python -m reaper tests/test_dind_imageforge.rpr
```

`--check` анализирует структуру и контракт Reaper. Для запуска fixture нужен установленный Reaper runtime. Структурная инспекция не заменяет проверку компилятором или реальный рендер у provider.

## Важные границы

Статус `PLAN_READY` означает, что work order прошёл проверку. Он не означает, что provider сгенерировал медиа, все кадры согласованы или master прошёл QC. Perceptual continuity требует человеческого просмотра, если отдельный vision-QC workflow не установлен.

Сгенерированные stills, storyboard, dispatch manifest и утверждённый план — разные типы артефактов. Помечайте их точно. Не объявляйте job завершённым без полученного медиафайла, проверенных checksum и QC-свидетельств.

## Документация

[AI Video Engine 4.1](docs/AI_VIDEO_ENGINE_4_1.md) · [Интеграция ImageForge](docs/IMAGEFORGE_INTEGRATION_V1.md) · [Short Anime Host Adapter](docs/SHORT_ANIME_HOST_ADAPTER.md) · [Интеграция delivery-integrity](reaper-ops/delivery_integrity.rpr) · [Контракт интеграции](reaper-ops/README.md) · [Лицензирование и сотрудничество](LICENSING_AND_COLLABORATION.md)

---

<p align="center"><sub>DIND AI Production Studio · Reaper-native planning · Provider-neutral work orders · Four languages</sub></p>
