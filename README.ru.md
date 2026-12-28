# DIND AI PRODUCTION STUDIO

<p align="center"><strong>REAPER-NATIVE КОНТРОЛЬНАЯ ПЛОСКОСТЬ AI-АНИМАЦИИ И КИНО</strong></p>
<p align="center">[English (US)](README.md) · [Українська](README.uk.md) · [Русский](README.ru.md) · [简体中文](README.zh-CN.md)</p>
<p align="center"><sub>SOVEREIGN EDITION 2027 · AI PRODUCTION ORCHESTRATION</sub></p>

## 1. 🜏 ОНТОЛОГИЧЕСКИЙ КОНТРАКТ

DIND — production-control слой, превращающий творческий замысел в типизированные work order для истории, кадров, персонажей, keyframe, движения, VFX, звука, delivery и QC.

## 2. ⚔️ ДЕКЛАРАЦИЯ СУВЕРЕНИТЕТА

DIND оркестрирует локальных или явно настроенных провайдеров; он не содержит веса foundation models, облачные кредиты или готовые медиа. Реальное исполнение зависит от отдельно установленных и авторизованных host adapter, provider workflow, FFmpeg/ComfyUI и медиа-входов. Control plane может создать план, не утверждая, что рендер состоялся.

## 3. 🩸 СПЕЦИФИКАЦИЯ КРОВАВОГО ПАКТА

- Проверенный план — не отрендеренный кадр и не готовый фильм.
- Исполнение провайдером требует явного host adapter и подтверждения.
- Для удалённых job использовать idempotency keys и сохранять dispatch receipts.
- Передавать последний кадр предыдущего chunk в следующий.
- Помечать job завершённым только после наличия медиа, checksum и QC-свидетельств.

## 4. 🔮 ДОРОЖНАЯ КАРТА СТАДИИ Ω

Сейчас: Reaper-native work order `dind.job.v1`, production planning, prompt-to-video планы и short-anime host workflow. Далее: более строгая negotiation возможностей provider, доказательства continuity и manifest артефактов. Ω: воспроизводимая сквозная production-оркестрация с аудитируемым происхождением медиа и человеческим подтверждением творческих решений.

## 5. ⚙️ ЦЕПОЧКА САМООБРАЗОВАНИЯ

Основной entry — `dind_studio.rpr`; prompt-to-video engine — `src/ai_video_v4/dind_main.rpr` (4.1.0), совместимый entry — `src/dind_main.rpr`. Source bundle short-anime собирается через `python tools/assemble_source_bundle.py --extract`. Автономный self-compiling бинарник не заявляется.

~~~sh
python -m reaper --check dind_studio.rpr
python -m reaper tests/test_dind_studio.rpr
python -m reaper tests/test_dind_imageforge.rpr
python tools/assemble_source_bundle.py --extract
~~~

## 6. 🛡️ МАТРИЦА МОДЕЛИ УГРОЗ

| Поверхность угрозы | Контроль / реакция | Граница |
|---|---|---|
| Ложное завершение / placeholder-медиа | Разделять plan, dispatch, полученные медиа и QC как разные состояния. | `PLAN_READY` не означает готовый рендер. |
| Дублированный provider job | Idempotency keys, request receipts, polling и reconciliation. | Exactly-once семантика провайдера не предполагается. |
| Потеря continuity между chunk | Передавать последний кадр предыдущего chunk; сохранять identity references. | Perceptual continuity всё равно требует review/QC. |
| Нелицензированное медиа или модель | Фиксировать происхождение prompt/reference и условия модели/provider. | Автоматическое коммерческое очищение прав не заявляется. |

## 7. 📐 ВЕКТОРЫ СООТВЕТСТВИЯ

Запускайте Reaper checks и acceptance fixtures; для short-anime сначала dry-run. Реальный рендер дополнительно требует локальный ComfyUI workflow, веса моделей, FFmpeg/ffprobe, mastered audio и явный `--approve`. Модели и готовый MP4 не поставляются.

~~~sh
python -m reaper --check dind_studio.rpr
python -m reaper tests/test_dind_studio.rpr
python -m reaper tests/test_dind_imageforge.rpr
python tools/assemble_source_bundle.py --extract
~~~

Эти команды проверяют структуру Reaper и acceptance fixtures. Они не сертифицируют provider render или готовый фильм.

## 8. 🗣️ ДИАЛЕКТ ОШИБОК

Сохраняйте точный workflow, provider, job ID, approval, dispatch response, путь артефакта и результат QC. Различайте структурную диагностику Reaper, ошибки provider и ошибки проверки медиа.

Сохраняйте job ID, provider, версию workflow, idempotency key, dispatch state, расположение артефакта, checksum и QC-свидетельства. Различайте planned, submitted, running, completed, failed, cancelled и host-required.

## 9. 🧬 АЛГЕБРА ABI / ТИПОВ

`dind.job.v1` — контракт production work order. Reaper планирует типизированные входы/выходы; Host Adapter dispatch-ит provider jobs и возвращает артефакты и QC-свидетельства. Интерфейсы включают ComfyUI, Comfy API v2 и асинхронные HTTP adapter. План не является медиафайлом.

## 10. ⏳ ВРЕМЕННОЙ ЯКОРЬ

- Anchor date: **2026-12-28**
- Baseline commit: `4e2ff70babb025ac85ac535585bea6720e18db3ac217daf97f190bcf7b8a148a`
- Git tree object: `fdfe1dceacf9446bdeaa664b7c322bd3d18c9b819137b7fd554b67da0cfe79b8`

Commit и Git tree ID определяют точный базовый снимок; это нативные Git ID, а не выдуманный SHA-3 digest.

## 11. 🎭 ЭСТЕТИЧЕСКИЙ АРХЕТИП

Dark Architect / Production Ledger: глубокая чёрная staging-поверхность, белая типографика, сдержанный crimson status, золотые акценты подтверждения, точная shot-grid сетка и чёткое разделение замысла и состояния provider.

## 12. 🔄 СИМБИОЗ ЭКОСИСТЕМЫ

DIND использует контракты планирования/inference Reaper и ImageForge; VentuSample может предоставить mastered WAV; Noi может просмотреть итоговое видео. Другие системы передают только ограниченные metadata или свидетельства в рамках своих контрактов.

## 13. 🪦 КЛАДБИЩЕ АНТИПАТТЕРНОВ

Не выдавать план за фильм. Не заявлять встроенные веса foundation models. Не выполнять тихий provider dispatch. Не одобрять постобработку автоматически. Не выводить perceptual continuity только из корректного JSON manifest. Не заявлять общее очищение прав на контент.

## 14. 📜 ЛИЦЕНЗИЯ КАК ЗАВЕТ

Общая open-source лицензия на оригинальное содержимое DIND пока не опубликована. Licensing framework является черновиком и сам по себе не предоставляет прав. Перед копированием, изменением, публикацией или распространением оригинального содержимого получите отдельное письменное разрешение/лицензию у правообладателя. Сторонние компоненты сохраняют собственные лицензии.

## 15. ✍️ АВТОРСКАЯ ПОДПИСЬ

Владелец репозитория / maintainer handle: `Ivan-VHS`. Персональный GPG fingerprint не заявляется; подписи проверяйте по метаданным GitHub.

**Maintainer seal:** Ivan-VHS · DIND · Sovereign Edition 2027

---

<p align="center"><sub>Plan is not render. Dispatch is not delivery. QC is evidence.</sub></p>
