<!-- DIND README · 简体中文 · top-tier repository identity v1 -->
<!-- DIND / editorial README identity 2027 -->
<div align="center">
<img src="docs/brand/readme-cover-2027.svg" alt="DIND editorial identity cover" width="100%" />
<h1>DIND — Reaper 原生视频与动画制作工作室</h1>
<p><strong>将创意简报转化为结构化、可审查的制作计划。</strong></p>
<p><a href="README.md">English</a> · <a href="README.uk.md">Українська</a> · <a href="README.ru.md">Русский</a> · <a href="README.zh-CN.md">简体中文</a></p>
</div>

## 项目概览

DIND 是面向视频、动画、分镜和电影制作的本地优先生产控制平面。它将项目、场景、镜头、时间线、角色、动作、合成与交付建模为带有显式依赖关系的类型化数据。Reaper `.rpr` 源码是应用和工作流定义的规范来源。

## 制作规划能力

- 从简报到计划：将创意简报转换为经过验证的项目、场景、分镜和镜头计划。
- 制作拆解：组织角色、关键帧、动作、摄影机、合成、渲染与交付工作。
- 类型化任务清单：定义任务输入、依赖、预期输出和阶段契约。
- 媒体与资产记录：管理导入、资产清单、时间线模型和渲染配置。
- 提供程序边界：将任务分发、接收媒体与质量控制证据保持为独立状态。
- 宿主集成：为获授权的本地或外部执行适配器提供显式桥接契约。

## 从简报到交付的流程

```text
创意简报 → 项目与场景结构 → 分镜与镜头拆解 → 类型化制作任务 → 审查依赖与输出 → 授权执行 → 质量控制证据。
```

## 快速开始与检查

运行 `.rpr` 源码需要 Reaper CLI/runtime。需要渲染适配器时，应单独安装原生媒体提供程序。建议先检查 Studio 入口并运行项目验收程序。

```bash
reaper --check dind_studio.rpr
reaper tests/test_dind_studio.rpr
reaper tests/test_dind_imageforge.rpr
reaper --check DIND.rpr
reaper DIND.rpr
```

The final `reaper DIND.rpr` command compiles and reports a production plan; it does not mean that media has already been rendered.

## 执行边界

计划与编排和提供程序执行、导入媒体及质量控制相互分离。经过验证的计划描述工作与依赖关系，并不意味着视频文件已经渲染。渲染或外部生成只会通过已配置的执行路径发生，并必须根据其独立输出证据进行评估。

## 架构职责

Reaper 负责创意意图、项目结构、类型化任务图、验证和交付策略。媒体提供程序只执行已授权且经过验证的计划，并报告可核验的输出。宿主适配器负责实际媒体执行。

## 文档

- [Studio entry point](scripts/dind_studio.rpr)
- [Prompt-to-production module](src/dind_main.rpr)
- [Reaper project definition](scripts/README.rpr)
- [Documentation index](docs/README.md)
- [Source modules](src/)
- [Tests](tests/)
- [Contributing](docs/CONTRIBUTING.md)

## 验收命令

The checks above validate planning and application contracts. Render outputs, provider results and quality-control evidence must be checked separately for each execution path.

## 参与贡献与许可

Contributions should preserve the distinction between validated plans and completed media output. See [CONTRIBUTING.md](docs/CONTRIBUTING.md).

---

<sub>Maintained by [Ivan-VHS](https://github.com/Ivan-VHS). A valid production plan is not represented as a completed render.</sub>

## 视觉识别与证据

封面是品牌编辑视觉，并非正在运行的制作软件截图。分镜、镜头图和管线图属于规划说明材料。真实的 Studio 截图必须注明应用构建版本、提交、媒体提供程序版本、场景或项目测试夹具以及采集环境。通过验证的任务图并不等于影片已经渲染、动画已经完成或质量检查已经通过。

---

> 意在先，制有序。
