# DIND AI Production Studio 5.0

<p align="center"><strong>Нативна для Reaper контрольна площина виробництва AI-аніме, мультфільмів та кіно.</strong></p>
<p align="center">[English (US)](README.md) · [Українська](README.uk.md) · [简体中文](README.zh-CN.md) · [Русский](README.ru.md)</p>

[Project Atlas](https://cdn.jsdelivr.net/gh/Ivan-VHS/DIND@main/PROJECT_ATLAS.html) · [Manifest](project-atlas/atlas.json) · [Atlas builder](tools/project_atlas.py)

## Огляд

DIND Studio перетворює творчий запит на типізований і перевірюваний план виробництва: від режисерського задуму, сцен і storyboard до персонажних біблій, keyframe, анімації, VFX, кольорокорекції, звуку та master-QC. Основна точка входу — `dind_studio.rpr`; orchestration реалізовано на Reaper, а результати оформлюються як детерміновані work order `dind.job.v1`.

## Виробничий pipeline

1. Режисерський профіль і драматичний задум.
2. Покриття сцен, постановка кадрів і storyboard-панелі.
3. Версійована character bible: моделі, ракурси, емоції та інваріанти ідентичності.
4. Погоджена pose-to-pose keyframe-генерація (genga).
5. Керування root/body/facial motion та камерою.
6. Inbetween-анімація (douga), chunked video generation і передавання кадрів між сегментами.
7. Перевірки ідентичності, анатомії, палітри, осі камери й часової цілісності з обмеженим repair та повторним QC.
8. Шари VFX/CGI, AOV і плани compositing.
9. Мотивоване освітлення, color script, grade і display transform.
10. Діалог/ADR, Foley, ambience, score, stem mix, picture encode, mux і master QC.

## API Reaper

```rpr
import "dind_studio.rpr" as dind

make result := dind["build_director_production_plan"](request)
assert(result[0] == "PLAN_READY", "DIND production plan must validate")
```

Імпортуйте кореневий модуль і викликайте `build_director_production_plan`. Запит містить проєкт, сцени, кадри, персонажів, режисерський профіль, grade, audio, provider, workflow і delivery. Файл `tests/test_dind_studio.rpr` є виконуваним acceptance-fixture для повного production plan. Це приклад контракту, а не готовий фільм.

## Контракт Host Adapter

Модуль Reaper створює детерміновані work order `dind.job.v1`; він не стверджує, що фільм уже відрендерено. Окремо встановлений і авторизований DIND Host Adapter має перевіряти графи workflow і можливості моделей, вимагати погодження для генерації та постобробки, надсилати/опитувати/скасовувати/відновлювати provider jobs з idempotency keys, передавати фінальний кадр попереднього chunk у наступний, отримувати медіа й QC-докази, перевіряти checksums та зберігати manifest артефактів. Job залишається host-required, доки адаптер не поверне артефакт і докази.

## Розширення prompt-to-video

Розширення prompt-to-video розміщено в `src/ai_video_v4/dind_main.rpr` (engine 4.1.0), із сумісними entry point у `src/dind_main.rpr`. Воно перетворює текстовий prompt на погоджений storyboard request, перевіряє згенеровані плани кадрів і створює provider-neutral плани для генерації, continuity, animation, VFX/compositing, NLE та delivery. Контракти охоплюють локальний ComfyUI, Comfy API v2 і загальні асинхронні HTTP-адаптери. Engine планує та перевіряє завдання; inference і медіапроцесинг виконує Host Adapter.

## Локальна генерація зображень

Для локальних style frames, концептів персонажів і середовищ DIND використовує Reaper ImageForge. Установіть optional extra в репозиторії Reaper та запустіть `reaper-imageforge serve --host 127.0.0.1 --port 8765`. Ваги foundation models не постачаються. Згенеровані stills є кандидатами на активи, а не готовими анімованими кадрами. DIND володіє творчим контекстом і review, Reaper — завантаженням моделей та inference.

## Шлях short-anime

Шлях short-anime включає `src/dind_short_anime.rpr`, приклад `examples/short_anime.rpr` і host adapter у `tools/source_bundle.part-00` … `part-04`. Встановлення пакета: `python tools/assemble_source_bundle.py --extract`. ComfyUI виконує GPU inference, FFmpeg збирає й mux-ить MP4, VentuSample надає mastered WAV. Інші проєкти можуть передавати лише обмежені докази/metadata згідно з їхніми ролями. Починайте з `--dry-run`; реальний рендер потребує локального ComfyUI workflow, ваг моделей, FFmpeg/ffprobe, аудіо та явного `--approve`. Моделі й готовий MP4 не постачаються.

## Локальний GPU delivery

Ручний self-hosted GPU workflow `render-short-anime.yml` підтримує локальний GPU runner; Windows-сценарій доступний через `render-short-anime-windows.yml`. Потрібні налаштовані ComfyUI/Wan 2.2, FFmpeg/ffprobe, Reaper runtime, конфігурація host і mastered WAV у визначеній директорії. Workflow працює в dry-run режимі за замовчуванням; генерація потребує явного прапорця підтвердження. Перевіряйте setup guide для точних Linux/Windows шляхів і секретів runner.

## Перевірка

```sh
python -m reaper --check dind_studio.rpr
python -m reaper tests/test_dind_studio.rpr
python -m reaper tests/test_dind_imageforge.rpr
```

Перевірка `--check` аналізує структуру й контракт Reaper. Виконання fixture потребує встановленого Reaper runtime. Структурна інспекція не замінює compiler validation або реальний render у provider.

## Важливі межі

План готовності `PLAN_READY` означає, що work order пройшов перевірку. Він не означає, що провайдер згенерував медіа, що всі кадри узгоджені або що master пройшов QC. Perceptual continuity потребує людського перегляду, якщо окремий vision-QC workflow не встановлено.

Згенеровані stills, storyboard, dispatch manifest і схвалений план — це різні типи артефактів. Позначайте їх точно. Не оголошуйте job завершеним без отриманого медіафайлу, перевірених checksum і QC-доказів.

## Документація

[AI Video Engine 4.1](docs/AI_VIDEO_ENGINE_4_1.md) · [ImageForge integration](docs/IMAGEFORGE_INTEGRATION_V1.md) · [Short Anime Host Adapter](docs/SHORT_ANIME_HOST_ADAPTER.md) · [Delivery-integrity integration](reaper-ops/delivery_integrity.rpr) · [Contract](reaper-ops/README.md) · [Licensing & collaboration](LICENSING_AND_COLLABORATION.md)

---

<p align="center"><sub>DIND AI Production Studio · Reaper-native planning · Provider-neutral work orders · Four languages</sub></p>
