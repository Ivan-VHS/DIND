<div align="center">
<img src="DIND_PRODUCTION_FLOW.svg" alt="DIND 制作规划与交付流程" width="100%" />

# DIND — 基于 Reaper 的视频与动画制作工作室

**将创意简报转化为结构化、可审查的制作计划。**

[English](README.md) · [Українська](README.uk.md) · [Русский](README.ru.md) · [简体中文](README.zh-CN.md)

<img src="https://img.shields.io/badge/Workflow-brief%20to%20production-171717?style=for-the-badge" alt="从简报到制作" />
<img src="https://img.shields.io/badge/Source-Reaper%20.rpr-f0c94a?style=for-the-badge" alt="Reaper 源文件" />
<img src="https://img.shields.io/badge/Planning-typed%20job%20manifests-171717?style=for-the-badge" alt="类型化任务清单" />
<img src="https://img.shields.io/badge/README-4_languages-f0c94a?style=for-the-badge" alt="四种语言" />
</div>

DIND 是一套本地优先的制作控制平台，面向视频、动画、分镜与电影化项目。它将项目、场景、镜头、时间线、角色、动作、合成与交付建模为具有显式依赖关系的类型化数据。Reaper `.rpr` 源文件是应用与工作流的规范定义。

## 制作流程

- **简报转计划：**将创意简报转换为经过验证的项目、场景、分镜和镜头计划。
- **制作拆解：**组织角色、关键帧、动作、摄影机、合成、渲染与交付任务。
- **类型化任务清单：**定义任务输入、依赖、预期输出和阶段契约。
- **媒体与资产记录：**管理导入、资产清单、时间线模型和渲染配置。
- **提供方边界：**将提供方分发、接收媒体和质量控制证据分别管理。
- **宿主集成：**为获准的本地或外部执行适配器提供显式桥接契约。

## 从简报到可审查计划

创意简报 → 项目与场景结构 → 分镜和镜头拆解 → 类型化制作任务 → 依赖与输出审查 → 授权执行 → 质量控制证据。

<img src="DIND_PRODUCTION_FLOW.svg" alt="DIND 制作阶段与依赖关系" width="100%" />

## 快速开始

要求：兼容的 Reaper 参考运行环境，以及用于辅助源代码工具的 Python 3.10+。

检查 Studio 主定义：

```bash
python -m reaper --check dind_studio.rpr
```

运行项目验收程序：

```bash
python -m reaper tests/test_dind_studio.rpr
python -m reaper tests/test_dind_imageforge.rpr
```

检查并执行提示词到制作计划的入口：

```bash
python -m reaper --check DIND.rpr
python -m reaper DIND.rpr
```

最后一条命令会编译并报告制作计划，并不表示视频文件已经完成渲染。

## 执行边界

计划与编排逻辑和提供方执行、导入媒体、质量控制相互分离。经过验证的计划描述工作及依赖；渲染或外部生成仅通过已配置的执行路径发生，其结果必须根据独立输出证据评估。

## 项目导航

- [Studio 入口](dind_studio.rpr)
- [提示词到制作模块](src/dind_main.rpr)
- [Reaper 项目定义](README.rpr)
- [文档索引](docs/README.md)
- [源代码模块](src/)
- [测试](tests/)

## 项目维护者

[ Ivan-VHS ](https://github.com/Ivan-VHS) · [贡献指南](CONTRIBUTING.md) · [许可证](LICENSE)
