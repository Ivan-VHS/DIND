# DIND AI 制作工作室

<p align="center"><strong>REAPER 原生 AI 动画 / 影视制作控制平面</strong></p>
<p align="center">[English (US)](README.md) · [Українська](README.uk.md) · [Русский](README.ru.md) · [简体中文](README.zh-CN.md)</p>
<p align="center"><sub>SOVEREIGN EDITION 2027 · AI PRODUCTION ORCHESTRATION</sub></p>

## 1. 🜏 本体契约

DIND 是制作控制层，将创作意图转换为类型化、可审查的 work order，覆盖故事、镜头、角色、关键帧、动作、VFX、声音、交付和质量控制。

## 2. ⚔️ 主权宣言

DIND 编排本地或明确配置的 provider；不附带基础模型权重、云端额度或完成的媒体。真实执行依赖单独安装且获授权的 host adapter、provider workflow、FFmpeg/ComfyUI 和媒体输入。控制平面可以生成计划，但不能声称渲染已经发生。

## 3. 🩸 血契规范

- 通过验证的计划不是已渲染画面或成片。
- Provider 执行需要明确的 host adapter 和批准。
- 远程 job 使用幂等键并保留 dispatch 回执。
- 将前一 chunk 的最后一帧传递给下一段。
- 只有在媒体、checksum 和 QC 证据齐备后才标记完成。

## 4. 🔮 Ω 阶段路线图

当前：Reaper 原生 `dind.job.v1` work order、制作规划、prompt-to-video 计划和 short-anime host workflow。下一阶段：更强的 provider 能力协商、连续性证据和产物 manifest。Ω：可复现的端到端制作编排，具备可审计的媒体来源和人工批准的创作决策。

## 5. ⚙️ 自举链

主要入口为 `dind_studio.rpr`；prompt-to-video engine 位于 `src/ai_video_v4/dind_main.rpr`（4.1.0），兼容入口为 `src/dind_main.rpr`。Short-anime source bundle 使用 `python tools/assemble_source_bundle.py --extract` 组装。不宣称独立自编译二进制。

~~~sh
python -m reaper --check dind_studio.rpr
python -m reaper tests/test_dind_studio.rpr
python -m reaper tests/test_dind_imageforge.rpr
python tools/assemble_source_bundle.py --extract
~~~

## 6. 🛡️ 威胁模型矩阵

| 威胁面 | 控制 / 响应 | 边界 |
|---|---|---|
| 虚假完成 / 占位媒体 | 将计划、dispatch、收到的媒体和 QC 分成独立状态。 | `PLAN_READY` 不代表渲染完成。 |
| 重复 provider job | 使用幂等键、请求回执、轮询和状态协调。 | 不假设 provider 提供 exactly-once。 |
| Chunk 连续性丢失 | 将上一 chunk 的最后一帧传给下一段并保留身份参考。 | 感知连续性仍需 review/QC。 |
| 未获许可的媒体/模型输入 | 记录 prompt/reference 来源及模型/provider 条款。 | 不自动声称商业权利已清理。 |

## 7. 📐 一致性向量

运行 Reaper 检查和 acceptance fixture；short-anime 先执行 dry-run。真实渲染还需要本地 ComfyUI workflow、模型权重、FFmpeg/ffprobe、mastered 音频和显式 `--approve`。仓库不附带模型或完成的 MP4。

~~~sh
python -m reaper --check dind_studio.rpr
python -m reaper tests/test_dind_studio.rpr
python -m reaper tests/test_dind_imageforge.rpr
python tools/assemble_source_bundle.py --extract
~~~

这些命令验证 Reaper 源结构和 acceptance fixture，不会认证 provider 已经完成渲染或影片已经完成。

## 8. 🗣️ 错误方言

保留确切 workflow、provider、job ID、审批、dispatch 响应、产物路径和 QC 结果。区分 Reaper 结构诊断、provider 错误和媒体验证失败。

保留 job ID、provider、workflow 版本、幂等键、dispatch 状态、产物位置、checksum 和 QC 证据。区分 planned、submitted、running、completed、failed、cancelled 与 host-required。

## 9. 🧬 ABI / 类型代数

`dind.job.v1` 是制作 work-order 契约。Reaper 规划类型化输入/输出；Host Adapter 调度 provider job 并返回产物/QC 证据。接口覆盖 ComfyUI、Comfy API v2 和异步 HTTP adapter。计划不是媒体文件。

## 10. ⏳ 时间锚点

- Anchor date: **2026-12-28**
- Baseline commit: `4e2ff70babb025ac85ac535585bea6720e18db3ac217daf97f190bcf7b8a148a`
- Git tree object: `fdfe1dceacf9446bdeaa664b7c322bd3d18c9b819137b7fd554b67da0cfe79b8`

Commit 和 Git tree ID 标识精确基线快照，是原生 Git 对象 ID，不是虚构的 SHA-3 摘要。

## 11. 🎭 美学原型

Dark Architect / Production Ledger：深黑 staging 表面、白色字体、克制的深红状态、金色审批强调、精确镜头网格，并明确区分创作意图与 provider 状态。

## 12. 🔄 生态共生

DIND 消费 Reaper 和 ImageForge 的规划/推理契约；VentuSample 可提供 mastered WAV；Noi 可审看最终视频。其他系统只按自身契约提供有限元数据或证据。

## 13. 🪦 反模式墓园

不把计划说成影片。不宣称附带基础模型权重。不静默 dispatch provider。不自动批准后期处理。不能仅凭有效 JSON manifest 声称视觉连续性。不声称已自动清理所有内容权利。

## 14. 📜 许可证即契约

目前未为 DIND 原始仓库内容发布通用开源许可。Licensing framework 只是草案，本身不授予任何权利。复制、修改、发布或再分发原创内容前，须向相关权利人取得单独书面许可。第三方组件仍遵循各自许可证。

## 15. ✍️ 作者签名

仓库所有者 / 维护者标识：`Ivan-VHS`。本文不声明个人 GPG 指纹；请通过 GitHub 元数据核验签名。

**Maintainer seal:** Ivan-VHS · DIND · Sovereign Edition 2027

---

<p align="center"><sub>Plan is not render. Dispatch is not delivery. QC is evidence.</sub></p>
