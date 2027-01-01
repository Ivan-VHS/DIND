<!-- DIND README · Русский · top-tier repository identity v1 -->
<div align="center">
<img src="config/DIND_PRODUCTION_FLOW.svg" alt="DIND production planning and delivery flow" width="100%" />

# DIND — студия видеопроизводства и анимации на Reaper

**Преобразуйте творческий замысел в структурированный производственный план для проверки.**

[English](README.md) · [Українська](README.uk.md) · [Русский](README.ru.md) · [简体中文](README.zh-CN.md)

<img src="https://img.shields.io/badge/Workflow-Brief%20to%20production-171717?style=for-the-badge" alt="Brief to production workflow" />
<img src="https://img.shields.io/badge/Source-Reaper%20.rpr-d4af37?style=for-the-badge" alt="Reaper source" />
<img src="https://img.shields.io/badge/Planning-Typed%20job%20manifests-171717?style=for-the-badge" alt="Typed job manifests" />
</div>

## Обзор

DIND — локальная система управления производством видео, анимации, раскадровок и кинематографических работ. Она моделирует проекты, сцены, планы, таймлайны, персонажей, движение, композитинг и доставку как типизированные данные с явными зависимостями. Исходный код Reaper `.rpr` является каноническим определением приложения и его процессов.

## Возможности производственного планирования

- От брифа к плану: преобразование творческого задания в проверенные планы проекта, сцен, раскадровок и кадров.
- Разбивка производства: организация работы с персонажами, ключевыми кадрами, движением, камерой, композитингом, рендерингом и доставкой.
- Типизированные манифесты задач: определение входов, зависимостей, ожидаемых результатов и контрактов этапов.
- Учёт медиа и ресурсов: импорт, манифесты ресурсов, модели таймлайнов и профили рендеринга.
- Границы провайдеров: отдельные состояния диспетчеризации, полученного медиа и свидетельств контроля качества.
- Хост-интеграции: явные контракты мостов для авторизованных локальных или внешних исполнительных адаптеров.

## Процесс от брифа до доставки

```text
Творческий бриф → структура проекта и сцен → раскадровка и план кадров → типизированные производственные задачи → проверка зависимостей и результатов → авторизованное выполнение → свидетельства контроля качества.
```

## Быстрый старт и проверки

Для `.rpr` требуется CLI/runtime Reaper. Нативные медиапровайдеры устанавливаются отдельно, когда нужен адаптер рендеринга. Начните с проверки точки входа Studio и запуска приёмочных программ проекта.

```bash
reaper --check dind_studio.rpr
reaper tests/test_dind_studio.rpr
reaper tests/test_dind_imageforge.rpr
reaper --check DIND.rpr
reaper DIND.rpr
```

The final `reaper DIND.rpr` command compiles and reports a production plan; it does not mean that media has already been rendered.

## Граница исполнения

Планирование и оркестрация отделены от исполнения провайдерами, импортированного медиа и контроля качества. Проверенный план описывает работу и зависимости, но не означает, что видео уже отрендерено. Рендеринг или внешняя генерация выполняются только через настроенный путь исполнения и оцениваются по собственным свидетельствам результата.

## Распределение ответственности

Reaper отвечает за творческий замысел, структуру проекта, типизированные графы задач, проверки и политику доставки. Медиапровайдеры выполняют только авторизованные проверенные планы и возвращают проверяемые результаты. Хост-адаптер отвечает за фактическое выполнение медиаопераций.

## Документация

- [Studio entry point](scripts/dind_studio.rpr)
- [Prompt-to-production module](src/dind_main.rpr)
- [Reaper project definition](scripts/README.rpr)
- [Documentation index](docs/README.md)
- [Source modules](src/)
- [Tests](tests/)
- [Contributing](docs/CONTRIBUTING.md)

## Приёмочные команды

The checks above validate planning and application contracts. Render outputs, provider results and quality-control evidence must be checked separately for each execution path.

## Участие и лицензия

Contributions should preserve the distinction between validated plans and completed media output. See [CONTRIBUTING.md](docs/CONTRIBUTING.md).

---

<sub>Maintained by [Ivan-VHS](https://github.com/Ivan-VHS). A valid production plan is not represented as a completed render.</sub>
