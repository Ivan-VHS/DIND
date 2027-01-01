# DIND — Reaper 原生 AI 视频与动画制作工作室

> 以本地优先的制作控制平面，将创意简报转化为结构化、可审查的视频、动画、分镜和电影制作计划。

[English (US)](README.md) · [Українська](README.uk.md) · [Русский](README.ru.md) · **简体中文**

DIND 负责组织从创意简报到可执行制作计划的流程。项目、场景、镜头、时间线、角色、运动、合成和交付都以带有明确依赖关系的类型化数据表示。Reaper `.rpr` 源码是应用逻辑与工作流定义的规范来源。

## 制作工作流

- **从简报生成计划：** 将 prompt 或创意简报转化为经过验证的项目、场景、分镜和镜头计划。
- **制作任务拆分：** 组织角色、关键帧、运动、摄影机、合成、渲染和交付任务。
- **类型化作业清单：** 定义任务输入、依赖关系、预期输出和制作阶段契约。
- **媒体与资产记录：** 管理媒体导入、资产清单、时间线模型和渲染配置。
- **Provider 边界：** 将 provider 调度、接收的媒体和质量控制证据分别记录。
- **主机集成：** 为经过授权的本地或外部执行适配器提供明确的 bridge 契约。

## 快速开始

需要兼容的 Reaper reference runtime，以及用于辅助源码工具的 Python 3.10+。

检查 Studio 主入口：

```bash
python -m reaper --check dind_studio.rpr
```

运行项目验收程序：

```bash
python -m reaper tests/test_dind_studio.rpr
python -m reaper tests/test_dind_imageforge.rpr
```

检查 prompt-to-video 规划入口：

```bash
python -m reaper --check DIND.rpr
python -m reaper DIND.rpr
```

最后一条命令会编译并输出制作计划。它**不代表**视频文件已经生成或渲染完成。

## 执行边界

经过验证的计划不等于最终视频。DIND 不附带模型权重、云服务额度或已经制作完成的媒体文件。实际生成和渲染需要单独安装、明确配置并授权的主机适配器与媒体 provider。只有在收到预期产物和质量控制证据后，任务才算完成。

## 源码组织

产品逻辑的规范来源是 Reaper（`.rpr`）。仓库包括：

- 项目、故事、场景、镜头和时间线模型；
- 动画、运动、摄影机和合成契约；
- 媒体导入、资产清单和渲染配置；
- prompt 与分镜规划、provider 路由和 host-bridge 接口；
- 工作流测试和制作示例。

根目录的 [README.rpr](README.rpr) 是 Reaper 原生源码/文档资产，特意与四种语言的 Markdown 入口分开。

## 文档

- [文档索引](docs/README.md)
- [Studio 主入口](dind_studio.rpr)
- [Prompt-to-video 模块](src/dind_main.rpr)
- [贡献指南](CONTRIBUTING.md) · [许可证](LICENSE)

## 搜索关键词

AI 视频制作工作流 · 动画制作计划 · prompt 转分镜 · 镜头列表生成 · 电影制作流程 · Reaper 语言 · 类型化作业清单 · 渲染编排 · 本地优先媒体工作流
