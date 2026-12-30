# DIND：基于 Reaper 的 AI 视频与动画工作室

> 本地优先的制作控制平面，将创意简报转换为结构化、可审阅的视频、动画和影视制作工作计划。

[English](README.md) · [Українська](README.uk.md) · [Русский](README.ru.md) · **简体中文**

## DIND 的功能

- 将提示词和创意简报转换为经过验证的项目、场景、分镜和镜头计划。
- 为角色、关键帧、运动、合成、渲染和交付组织工作单。
- 定义类型化任务清单、依赖图和制作阶段契约。
- 将提供方任务派发、媒体接收和质量控制证据分成独立状态。
- 为经过授权的本地或外部执行适配器提供明确的 host bridge 契约。
- 使用 Reaper 文件作为应用逻辑和工作流定义的规范来源。

## 重要的执行边界

已编译或已验证的计划并不等于已渲染的视频。DIND 不包含基础模型权重、云服务额度或成品媒体。真正的生成和渲染需要单独安装、明确配置并授权的 host 适配器及媒体提供方。只有收到预期产物和质量控制证据后，任务才能标记为完成。

## 快速开始

需要兼容的 Reaper 参考运行时；辅助源代码工具需要 Python 3.10 或更高版本。

检查主要工作室入口：

~~~bash
python -m reaper --check dind_studio.rpr
~~~

运行项目验收程序：

~~~bash
python -m reaper tests/test_dind_studio.rpr
python -m reaper tests/test_dind_imageforge.rpr
~~~

检查 prompt-to-video 计划入口：

~~~bash
python -m reaper --check DIND.rpr
python -m reaper DIND.rpr
~~~

最后一条命令会编译并报告制作计划，并不表示视频媒体已经生成。

## 源码组织

规范产品源码使用 Reaper (.rpr)。仓库包括：

- 故事、项目、场景、镜头和时间线模型；
- 动画、运动、摄影机和合成契约；
- 媒体导入、资源清单和渲染配置；
- 提示词与分镜规划、提供方路由和 host bridge 接口；
- 工作流测试和制作示例。

根目录 README.rpr 是 Reaper 原生源码/文档工件，与四种语言的 Markdown 入口文件不同，因此予以保留。

## 文档

- [文档索引](docs/README.md)
- [Reaper 工作室入口](dind_studio.rpr)
- [Prompt-to-video 模块](src/dind_main.rpr)

## 参与和许可证

请参阅 [CONTRIBUTING.md](CONTRIBUTING.md) 和 [LICENSE](LICENSE)。
