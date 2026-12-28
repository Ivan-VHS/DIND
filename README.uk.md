# DIND AI PRODUCTION STUDIO

<p align="center"><strong>REAPER-NATIVE КОНТРОЛЬНА ПЛОЩИНА AI-АНІМАЦІЇ ТА КІНО</strong></p>
<p align="center">[English (US)](README.md) · [Українська](README.uk.md) · [Русский](README.ru.md) · [简体中文](README.zh-CN.md)</p>
<p align="center"><sub>SOVEREIGN EDITION 2027 · AI PRODUCTION ORCHESTRATION</sub></p>

## 1. 🜏 ОНТОЛОГІЧНИЙ КОНТРАКТ

DIND — production-control шар, що перетворює творчий задум на типізовані work order для історії, кадрів, персонажів, keyframe, руху, VFX, звуку, delivery та QC.

## 2. ⚔️ ДЕКЛАРАЦІЯ СУВЕРЕНІТЕТУ

DIND оркеструє локальні або явно налаштовані провайдери; він не містить ваг foundation models, хмарних кредитів чи готових медіа. Реальне виконання залежить від окремо встановлених і авторизованих host adapter, provider workflow, FFmpeg/ComfyUI та медіавходів. Control plane може створити план, не стверджуючи, що рендер відбувся.

## 3. 🩸 СПЕЦИФІКАЦІЯ КРИВАВОГО ПАКТУ

- Перевірений план — не відрендерений кадр і не готовий фільм.
- Виконання провайдером потребує явного host adapter і підтвердження.
- Для віддалених job використовувати idempotency keys і зберігати dispatch receipts.
- Передавати останній кадр попереднього chunk у наступний.
- Позначати job завершеним лише після наявності медіа, checksum і QC-доказів.

## 4. 🔮 ДОРОЖНЯ КАРТА СТАДІЇ Ω

Зараз: Reaper-native work order `dind.job.v1`, production planning, prompt-to-video плани й short-anime host workflow. Далі: кращі переговори можливостей provider, докази continuity та маніфести артефактів. Ω: відтворювана наскрізна оркестрація production із аудитованим походженням медіа та людським підтвердженням творчих рішень.

## 5. ⚙️ ЛАНЦЮГ САМОЗАПУСКУ

Основний entry — `dind_studio.rpr`; prompt-to-video engine — `src/ai_video_v4/dind_main.rpr` (4.1.0), сумісний entry — `src/dind_main.rpr`. Source bundle short-anime збирається через `python tools/assemble_source_bundle.py --extract`. Автономний self-compiling бінарник не заявляється.

~~~sh
python -m reaper --check dind_studio.rpr
python -m reaper tests/test_dind_studio.rpr
python -m reaper tests/test_dind_imageforge.rpr
python tools/assemble_source_bundle.py --extract
~~~

## 6. 🛡️ МАТРИЦЯ МОДЕЛІ ЗАГРОЗ

| Поверхня загрози | Контроль / реакція | Межа |
|---|---|---|
| Хибне завершення / placeholder-медіа | Розділяти plan, dispatch, отримані медіа й QC як окремі стани. | `PLAN_READY` не означає, що рендер готовий. |
| Дубльований provider job | Idempotency keys, request receipts, polling і reconciliation. | Exactly-once семантика провайдера не припускається. |
| Втрата continuity між chunk | Передавати фінальний кадр попереднього chunk; зберігати identity references. | Perceptual continuity все одно потребує review/QC. |
| Неліцензований медіаактив або модель | Фіксувати походження prompt/reference і умови моделі/provider. | Автоматичне комерційне очищення прав не заявляється. |

## 7. 📐 ВЕКТОРИ ВІДПОВІДНОСТІ

Запускайте Reaper checks та acceptance fixtures; для short-anime спочатку dry-run. Реальний рендер додатково потребує локального ComfyUI workflow, ваг моделей, FFmpeg/ffprobe, mastered audio і явного `--approve`. Моделі та готовий MP4 не постачаються.

~~~sh
python -m reaper --check dind_studio.rpr
python -m reaper tests/test_dind_studio.rpr
python -m reaper tests/test_dind_imageforge.rpr
python tools/assemble_source_bundle.py --extract
~~~

Наведені команди перевіряють структуру Reaper та acceptance fixtures. Вони не сертифікують provider render чи готовий фільм.

## 8. 🗣️ ДІАЛЕКТ ПОМИЛОК

Зберігайте точний workflow, provider, job ID, approval, dispatch response, шлях артефакту та результат QC. Розрізняйте структурну діагностику Reaper, помилки provider і помилки перевірки медіа.

Зберігайте job ID, provider, версію workflow, idempotency key, dispatch state, місце артефакту, checksum і QC-докази. Розрізняйте planned, submitted, running, completed, failed, cancelled та host-required.

## 9. 🧬 АЛГЕБРА ABI / ТИПІВ

`dind.job.v1` — контракт production work order. Reaper планує типізовані входи/виходи; Host Adapter dispatch-ить provider jobs і повертає артефакти та QC-докази. Інтерфейси охоплюють ComfyUI, Comfy API v2 та асинхронні HTTP adapter. План — не сам медіафайл.

## 10. ⏳ ЧАСОВИЙ ЯКІР

- Anchor date: **2026-12-28**
- Baseline commit: `4e2ff70babb025ac85ac535585bea6720e18db3ac217daf97f190bcf7b8a148a`
- Git tree object: `fdfe1dceacf9446bdeaa664b7c322bd3d18c9b819137b7fd554b67da0cfe79b8`

Commit і Git tree ID визначають точний базовий знімок; це нативні Git ID, а не вигаданий SHA-3 digest.

## 11. 🎭 ЕСТЕТИЧНИЙ АРХЕТИП

Dark Architect / Production Ledger: глибока чорна staging-поверхня, біла типографіка, стриманий crimson status, золоті акценти підтвердження, точна shot-grid сітка й чітке розділення задуму та стану provider.

## 12. 🔄 СИМБІОЗ ЕКОСИСТЕМИ

DIND споживає контракти планування/inference Reaper та ImageForge; VentuSample може надати mastered WAV; Noi може переглянути готове відео. Інші системи передають лише обмежені metadata чи докази відповідно до своїх контрактів.

## 13. 🪦 КЛАДОВИЩЕ АНТИПАТЕРНІВ

Не видавати план за фільм. Не заявляти про вбудовані ваги foundation models. Не робити тихий provider dispatch. Не схвалювати постобробку автоматично. Не виводити perceptual continuity лише з коректного JSON manifest. Не заявляти загальне очищення прав на контент.

## 14. 📜 ЛІЦЕНЗІЯ ЯК ЗАВІТ

Загальна open-source ліцензія на оригінальний вміст DIND наразі не опублікована. Licensing framework є чернеткою й сам по собі не надає прав. Перед копіюванням, зміною, публікацією чи розповсюдженням оригінального вмісту отримайте окремий письмовий дозвіл/ліцензію від правовласника. Сторонні компоненти зберігають власні ліцензії.

## 15. ✍️ АВТОРСЬКИЙ ПІДПИС

Власник репозиторію / maintainer handle: `Ivan-VHS`. Персональний GPG fingerprint не заявляється; підписи перевіряйте через метадані GitHub.

**Maintainer seal:** Ivan-VHS · DIND · Sovereign Edition 2027

---

<p align="center"><sub>Plan is not render. Dispatch is not delivery. QC is evidence.</sub></p>
