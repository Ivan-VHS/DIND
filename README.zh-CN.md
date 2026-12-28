# DIND AI Production Studio 5.0

<p align="center"><strong>面向 AI 动画、动漫、卡通和电影制作的 Reaper 原生控制平面。</strong></p>
<p align="center">[English (US)](README.md) · [Українська](README.uk.md) · [简体中文](README.zh-CN.md) · [Русский](README.ru.md)</p>

[Project Atlas](https://cdn.jsdelivr.net/gh/Ivan-VHS/DIND@main/PROJECT_ATLAS.html) · [Manifest](project-atlas/atlas.json) · [Atlas builder](tools/project_atlas.py)

## 项目概览

DIND Studio 将创作请求转换为类型化、可验证的制作计划：从导演意图、场景和 storyboard，到角色设定、关键帧、动画、VFX、调色、声音和最终母版 QC。稳定入口为 `dind_studio.rpr`；编排逻辑使用 Reaper，输出确定性的 `dind.job.v1` work order。

## 制作流程

1. 导演配置与戏剧意图。
2. 场景覆盖、镜头设计和 storyboard 面板。
3. 带版本的角色 Bible：模型表、转面图、表情和身份不变量。
4. 经批准的 pose-to-pose 关键帧生成（genga）。
5. Root、身体、面部运动和摄影机控制。
6. 姿态条件化的中间帧动画（douga）、分块视频生成和帧交接。
7. 身份、解剖、调色板、摄影机轴线和时间连续性检查；执行有限的两轮修复并强制重新 QC。
8. 分层 VFX/CGI、AOV 和合成计划。
9. 动机化灯光、色彩脚本、调色和显示变换。
10. 对白/ADR、Foley、环境声、配乐、stem 混音、画面编码、mux 和最终 QC。

## Reaper API

```rpr
import "dind_studio.rpr" as dind

make result := dind["build_director_production_plan"](request)
assert(result[0] == "PLAN_READY", "DIND production plan must validate")
```

导入根模块并调用 `build_director_production_plan`。请求对象包含 project、scenes、shots、characters、director、grade、audio、provider、workflow 和 delivery。`tests/test_dind_studio.rpr` 是完整制作计划的可执行 acceptance fixture。这是契约示例，不是已经完成的影片。

## Host Adapter 契约

Reaper 模块生成确定性的 `dind.job.v1` work order；它不会声称影片已经渲染。单独安装并获授权的 DIND Host Adapter 负责验证 provider workflow 图和模型能力，对生成与后期处理要求审批，使用 idempotency key 提交/轮询/取消/恢复 provider job，将前一 chunk 的最后一帧传给下一段，获取媒体和 QC 证据，验证 checksum 并保存产物 manifest。在适配器返回媒体产物与证据前，job 状态仍为 host-required。

## Prompt-to-video 扩展

Prompt-to-video 扩展位于 `src/ai_video_v4/dind_main.rpr`（engine 4.1.0），并通过 `src/dind_main.rpr` 暴露兼容入口。它将自由文本 prompt 转换为经批准的 storyboard request，验证生成的镜头计划，然后构建 provider-neutral 的生成、连续性、动画、VFX/合成、NLE 和交付计划。provider 契约包括本地 ComfyUI、Comfy API v2 和通用异步 HTTP adapter。Engine 负责规划和验证；实际推理与媒体处理由 Host Adapter 执行。

## 本地图像生成

DIND 使用 Reaper ImageForge 为风格帧、角色和环境概念生成本地图像。请在 Reaper 仓库安装 optional extra，并启动 `reaper-imageforge serve --host 127.0.0.1 --port 8765`。项目不附带基础模型权重。生成的 still 只是候选素材，并非完成的动画镜头。DIND 管理创意上下文与审核；Reaper 管理模型加载和推理。

## Short-anime 流程

Short-anime 路径包括 `src/dind_short_anime.rpr`、示例 `examples/short_anime.rpr`，以及位于 `tools/source_bundle.part-00` 至 `part-04` 的 host adapter。使用 `python tools/assemble_source_bundle.py --extract` 安装。ComfyUI 执行 GPU 推理，FFmpeg 组装并 mux MP4，VentuSample 提供 mastered WAV。其他项目仅按其职责提供范围受限的证据或元数据。先运行 `--dry-run`；真实渲染需要本地 ComfyUI workflow、模型权重、FFmpeg/ffprobe、音频和显式 `--approve`。仓库不附带模型或已完成 MP4。

## 本地 GPU 交付

手动触发的 self-hosted GPU workflow `render-short-anime.yml` 支持本地 GPU runner；Windows workflow 为 `render-short-anime-windows.yml`。需要配置 ComfyUI/Wan 2.2、FFmpeg/ffprobe、Reaper runtime、host 配置以及指定目录中的 mastered WAV。workflow 默认 dry-run；生成操作需要显式批准。Linux/Windows 路径和 runner 设置请参考 setup guide。

## 验证

```sh
python -m reaper --check dind_studio.rpr
python -m reaper tests/test_dind_studio.rpr
python -m reaper tests/test_dind_imageforge.rpr
```

`--check` 检查 Reaper 结构与契约。执行 fixture 需要安装 Reaper runtime。结构检查不能替代编译器验证或 provider 的真实渲染。

## 重要边界

`PLAN_READY` 表示 work order 已通过验证，并不表示 provider 已生成媒体、所有镜头已保持连续或最终母版已通过 QC。如果没有单独安装 vision-QC workflow，视觉连续性仍需人工审核。

生成的 still、storyboard、dispatch manifest 和已批准计划是不同类型的产物。请准确标记。未获取媒体文件、验证 checksum 和 QC 证据前，不要将 job 标记为完成。

## 文档导航

[AI Video Engine 4.1](docs/AI_VIDEO_ENGINE_4_1.md) · [ImageForge 集成](docs/IMAGEFORGE_INTEGRATION_V1.md) · [Short Anime Host Adapter](docs/SHORT_ANIME_HOST_ADAPTER.md) · [交付完整性集成](reaper-ops/delivery_integrity.rpr) · [集成契约](reaper-ops/README.md) · [许可与协作](LICENSING_AND_COLLABORATION.md)

---

<p align="center"><sub>DIND AI Production Studio · Reaper-native planning · Provider-neutral work orders · Four languages</sub></p>
