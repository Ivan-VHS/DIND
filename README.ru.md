# DIND — Reaper-only AI Production Studio 5.1

DIND — единая Reaper-native среда для режиссуры, раскадровки, аниме, анимации, мультфильмов и кинематографичного видео. **Весь исполняемый код приложения и доменная логика написаны только на Reaper (`.rpr`).** Параллельного редактора на Python/JavaScript и web-runtime в проекте нет.

## Точка входа

~~~sh
python -m reaper --check DIND.rpr
python -m reaper DIND.rpr
python -m reaper tests/test_dind_studio.rpr
python -m reaper tests/test_prompt_to_video.rpr
python -m reaper tests/generation_smoke.rpr
~~~

`python -m reaper` запускает внешний Reaper runtime, а не Python-реализацию DIND. Для исполнения тестов нужен настроенный Reaper compiler/runtime.

## Что входит в Reaper-ядро

- Режиссура, сценарная декомпозиция, сцены, shot-листы и раскадровка.
- Закреплённые версии дизайна персонажей и окружения.
- Генерация ключевых кадров (genga), управляемое движение и douga/inbetween.
- Разбиение длинного видео на зависимые чанки и передача последнего кадра.
- Проверки идентичности, анатомии, палитры, оси камеры и temporal flicker.
- Ограниченный цикл точечного ремонта с обязательным повторным QC.
- VFX/CGI, AOV, композитинг, свет, цвет и ACES/OCIO finishing-контракты.
- Picture master, визуальный QC и проверка контрольных сумм.
- Нативный GUI-контракт и Reaper acceptance-тесты.

## Граница звука

В DIND нет генерации речи, музыки и эффектов, DSP, playback engine или аудиомикшера. Этим занимается **VentuSample**. DIND может хранить ссылку на внешний WAV stem manifest через `integrations/ventusample/audio-exchange.v1.json`, но не создаёт и не обрабатывает звук. Дорожки стемов в таймлайне — только внешние ссылки.

## Исполнение ИИ и рендера

Reaper формирует проверяемые work orders. Для реального inference, GPU-композитинга, рендера и кодирования требуется permissioned DIND Host Adapter, квалифицированный провайдер и подтверждённые артефакты. План задания не считается готовым видеороликом. API-ключи в `.rpr` не хранятся.

## Структура

- `DIND.rpr` — каноническая точка входа.
- `src/`, `generation/`, `director.rpr`, `pipeline/`, `animation/`, `compositing/`, `render/` — прикладная логика Reaper.
- `native_gui/` и `studio/` — нативный GUI и интерфейсные контракты.
- `tests/`, `examples/` — Reaper-тесты и примеры.
- `integrations/` — версионированные data-контракты.
- `docs/` — архитектура, критерии качества и инструкции.

JSON, Markdown и YAML используются только как данные, документация и конфигурация CI; они не содержат альтернативную прикладную реализацию DIND.

Текущая зрелость интеграций описана в `docs/INTEGRATION_MATRIX.md`. Наличие контракта не означает, что GPU-рендер или модельный провайдер уже подключены и проверены на целевом оборудовании.