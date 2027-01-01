<!-- DIND README · Українська · top-tier repository identity v1 -->
<div align="center">
<img src="config/DIND_PRODUCTION_FLOW.svg" alt="DIND production planning and delivery flow" width="100%" />

# DIND — студія виробництва відео й анімації на Reaper

**Перетворюйте творчий задум на структурований виробничий план, готовий до перевірки.**

[English](README.md) · [Українська](README.uk.md) · [Русский](README.ru.md) · [简体中文](README.zh-CN.md)

<img src="https://img.shields.io/badge/Workflow-Brief%20to%20production-171717?style=for-the-badge" alt="Brief to production workflow" />
<img src="https://img.shields.io/badge/Source-Reaper%20.rpr-d4af37?style=for-the-badge" alt="Reaper source" />
<img src="https://img.shields.io/badge/Planning-Typed%20job%20manifests-171717?style=for-the-badge" alt="Typed job manifests" />
</div>

## Огляд

DIND — локальна система керування виробництвом відео, анімації, розкадрувань і кінематографічних робіт. Вона моделює проєкти, сцени, кадри, часові шкали, персонажів, рух, композитинг і доставлення як типізовані дані з явними залежностями. Вихідний код Reaper `.rpr` є канонічним визначенням застосунку та його робочих процесів.

## Можливості виробничого планування

- Від задуму до плану: перетворення творчого брифу на перевірені плани проєкту, сцен, розкадрування й кадрів.
- Розбивка виробництва: організація роботи з персонажами, ключовими кадрами, рухом, камерою, композитингом, рендерингом і доставленням.
- Типізовані маніфести завдань: визначення вхідних даних, залежностей, очікуваних результатів і контрактів етапів.
- Облік медіа й ресурсів: імпорт, маніфести ресурсів, моделі часових шкал і профілі рендерингу.
- Межі провайдерів: окремі стани диспетчеризації, отриманого медіа та доказів контролю якості.
- Хост-інтеграції: явні контракти мостів для авторизованих локальних або зовнішніх виконавчих адаптерів.

## Процес від брифу до доставлення

```text
Творчий бриф → структура проєкту й сцен → розкадрування та план кадрів → типізовані виробничі завдання → перевірка залежностей і результатів → авторизоване виконання → докази контролю якості.
```

## Швидкий старт і перевірки

Для `.rpr` потрібен CLI/runtime Reaper. Нативні медіапровайдери встановлюються окремо, коли потрібен адаптер рендерингу. Почніть із перевірки точки входу Studio та запуску програм приймання проєкту.

```bash
reaper --check dind_studio.rpr
reaper tests/test_dind_studio.rpr
reaper tests/test_dind_imageforge.rpr
reaper --check DIND.rpr
reaper DIND.rpr
```

The final `reaper DIND.rpr` command compiles and reports a production plan; it does not mean that media has already been rendered.

## Межа виконання

Планування й оркестрація відокремлені від виконання провайдерами, імпортованого медіа та контролю якості. Перевірений план описує роботу й залежності, але не означає, що відеофайли вже відрендерено. Рендеринг або зовнішня генерація відбувається лише через налаштований шлях виконання та оцінюється за власними доказами результату.

## Розподіл відповідальності

Reaper відповідає за творчий задум, структуру проєкту, типізовані графи завдань, перевірку й політики доставлення. Медіапровайдери виконують лише авторизовані перевірені плани та повертають результати, які можна перевірити. Хост-адаптер відповідає за фактичне виконання медіаоперацій.

## Документація

- [Studio entry point](scripts/dind_studio.rpr)
- [Prompt-to-production module](src/dind_main.rpr)
- [Reaper project definition](scripts/README.rpr)
- [Documentation index](docs/README.md)
- [Source modules](src/)
- [Tests](tests/)
- [Contributing](docs/CONTRIBUTING.md)

## Команди приймання

The checks above validate planning and application contracts. Render outputs, provider results and quality-control evidence must be checked separately for each execution path.

## Участь і ліцензія

Contributions should preserve the distinction between validated plans and completed media output. See [CONTRIBUTING.md](docs/CONTRIBUTING.md).

---

<sub>Maintained by [Ivan-VHS](https://github.com/Ivan-VHS). A valid production plan is not represented as a completed render.</sub>
