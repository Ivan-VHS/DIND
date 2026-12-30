# DIND Studio — search visibility, creator trust and growth

**Scope:** help the right creators discover the production workflow, onboard safely and understand what is implemented. This guide does not claim an increase in ranking, traffic, render quality or revenue.

## Product positioning
A Reaper-native production workspace for frame animation, anime, motion design, compositing, AI-assisted video production and delivery planning. The shipped editor is a native application workflow, not a browser editor.

**Audience:** animators, motion designers, anime production teams, compositors, video editors and technical artists.

**Search intent:** understand the Reaper-native DIND workflow, build a frame-based project, manage timelines and layers, configure the render pipeline and deliver an export with documented limits.

**Topic cluster:** native animation workstation; frame animation production; motion design and compositing; Reaper-native video workflow; AI-assisted video production.

**Product truth guardrail:** Do not market the native editor as a browser application. Distinguish implemented frame/timeline/render stages from planned or host-dependent AI/video capabilities; do not imply unlimited generative output, guaranteed quality or licensing clearance for imported assets.

## SEO and Google Visibility
- Keep README, getting-started, architecture, frame workstation docs, render/format support, release notes and the public product explanation synchronized.
- Publish practical technical guides for creating a project, managing frame timing, using timeline/layer controls, setting camera/motion, preparing an image-first pipeline, rendering and diagnosing an export.
- Distinguish native UI from browser-hosted demos. The current `app/index.html` is an application/editor surface, not a public marketing page and is marked `noindex,nofollow`.
- Use screenshots captured from the current build, not mockups presented as release behavior. Add meaningful alt text and state build/version and host requirements.
- Use distinct page titles, descriptions, semantic headings, clear H1, internal links and structured data only for verified public product facts.
- Do not create canonical URLs or a sitemap until production domain/base path and redirect behavior are confirmed. Then verify Google Search Console and monitor impressions, clicks, CTR, queries and indexing.

## Search bots and internal surfaces
Public documentation, release notes and a future product landing page can be indexed. Native editor shells, local project data, render queues, file paths, test fixtures and internal control panels should not be indexed or publicly hosted. If an internal HTML surface is accidentally deployed, keep `noindex,nofollow`; protect private data with authentication because `robots.txt` is not access control. Keep public CSS/JS accessible to crawlers.

## AMP
AMP is not appropriate for the native editing workflow or interactive timeline. Do not create a browser clone of DIND for SEO. A future tutorial article can use ordinary responsive HTML; AMP should be considered only if an independent editorial publishing need justifies the maintenance and equivalent canonical-linked content.

## SERM — production trust
Use verified support tickets, release notes, known limitations, render logs and reproducible project fixtures as the public trust record. For defects, state DIND version, host/runtime version, project settings, frame range, source media assumptions, expected and actual output, safe workaround and linked fix. Separate host-dependent capabilities from built-in features. Do not claim legal rights to imported media or guaranteed AI generation quality.

## SMM — visual demonstrations
Publish real short workflow demonstrations: timeline setup, frame interpolation stages, layer/compositing operations, color/exposure controls, and export review. Clearly label generated or imported assets and distinguish a concept preview from current software. Use relevant creator communities, direct links to technical guides and UTM parameters; avoid bulk spam and false testimonials.

## CRM and production lifecycle
Keep local projects usable without mandatory marketing signup. Collect contacts only for explicit beta, support, workshop or release-news opt-ins. Use pseudonymous IDs in the workbook. Store personal contact details only in an approved CRM with clear purpose, consent, access controls and deletion schedule. Lifecycle: viewer → opted-in creator → qualified evaluator → active artist/team → contributor / customer.

## ROI and KPIs
Measure successful first project, first export completion, repeat project sessions, render success, support resolution time and team adoption. For a commercial service, measure paid conversions and attributable gross profit separately.
- CTR = clicks / impressions.
- Activation = first successful export / eligible onboarding sessions.
- CAC = attributable sales and marketing cost / new customers.
- ROAS = attributed revenue / advertising spend.
- ROI = (attributed gross profit − attributable campaign cost) / attributable campaign cost.
Do not attribute all generated views or exports to revenue. Agree on attribution windows and account for support and compute costs where relevant.

## Google Sheets workbook
Copy `growth/google_sheets_dashboard.gs` into **Extensions → Apps Script** in a new Google Sheet and run `setupGrowthWorkbook()`. It creates Campaigns, CRM, Reputation, Content and Dashboard tabs and calculates CTR, lead rate, CAC, ROAS and gross-profit ROI. It uses only the active spreadsheet. Use stable UTM tags. Do not put project media paths, private client names, unreleased footage, credentials or personal data in this workbook.

## Audit and rollout
Run `python growth/search_visibility_audit.py` from the repository root; `--strict` makes metadata problems fail a release check. The DIND local editor is noindexed and is not included as a public landing-page candidate.

1. Verify the native start/build/export path and document host dependencies.
2. Publish one end-to-end workflow with screenshots from a verified build.
3. Create/confirm a separate public product landing page and deployment domain before adding sitemap/canonicals.
4. Publish the demonstration with tagged links in relevant creator communities.
5. Review first-export activation, render failures, retention and support costs monthly.

**Primary conversion:** A technical artist follows the native quick start, opens a project, completes a documented frame/render workflow and submits a reproducible issue when blocked.


## 2027 market positioning, enterprise offer and competitive plan

### Market position
Position DIND as a **production-orchestration layer for AI-assisted video and animation work**. It turns a creative brief into structured projects, scenes, storyboards, shot plans, typed jobs and reviewable production evidence. It is not itself a universal video-generation model or a finished nonlinear editor.

**Primary buyers:** small creative studios, animation teams, video agencies, in-house content operations and technical producers coordinating multiple AI/media providers. **Daily users:** producers, storyboard artists, editors, pipeline TDs and workflow engineers.

### Competitive frame
The market now includes Runway's generation and workflow products, collaborative production/review tools such as Frame.io, and production tracking systems such as Autodesk Flow Production Tracking. DIND should not claim the image/video quality or model breadth of generation platforms, nor the full asset-review depth of established production-management suites. Its wedge is the structured, provider-neutral production plan: a brief becomes typed scenes, shots, jobs, dependencies and quality gates, while actual rendering remains an explicit adapter/provider responsibility. References: [Runway Workflows](https://runway.com/workflows), [Runway Dev](https://runway.com/news/company-news/introducing-runway-dev), [Frame.io](https://frame.io/), [Autodesk Flow Production Tracking](https://www.autodesk.com/products/flow-production-tracking/overview).

### Enterprise packaging
- **Creator / Local Studio:** local project planning, scene/shot structures, manifests, workflow checks and exportable production plans.
- **Studio Team (future):** shared project templates, roles, approvals, shot status, provider configuration and QC evidence.
- **Enterprise (gated):** self-hosted orchestration, SSO/RBAC, audit history, data-residency controls, approved provider allowlists, cost governance, retention policy, private storage integration and support SLA.

A plan is not a rendered video. A provider adapter is not a security certification. Do not claim model availability, render SLAs, IP indemnity, zero-data retention or finished media delivery unless the provider contract and actual integration support it.

### SaaS fit and revenue model
DIND has a plausible SaaS path as a **creative workflow control plane**, but it must be validated before building a hosted dependency. Keep local project plans and provider execution adapters explicit. A future hosted service can offer team coordination, workflow templates, approval/audit history and usage visibility; media generation should be BYO-provider or pass-through with transparent cost controls. Offer private/self-hosted deployment for studios that cannot move scripts, references or media metadata to a public cloud. Start with paid studio pilots, implementation support and reusable workflow packs.

### SEO and conversion architecture
Create a pillar page for AI video production workflows, supported by pages for prompt-to-storyboard planning, AI animation production pipelines, shot-list generation, production dependency graphs, media QC evidence and provider routing. Target phrases: AI video production workflow, AI animation pipeline, storyboard production planner, video shot list automation, creative production orchestration, provider-neutral AI media workflow. Publish complete example projects with explicit labels distinguishing generated plans from rendered assets. Conversion action: import a brief → create a scene/shot plan → validate a job manifest → connect an authorized adapter → complete a reviewed production job.

### Market activity: first 90 days
1. **Days 1–30:** publish a real brief-to-shot-plan demo and one complete sample project with scene, shot, job and QC artifacts.
2. **Days 31–60:** interview producers at small studios; publish workflow templates for product video, short-form social and animation pre-production; document provider setup boundaries.
3. **Days 61–90:** run a studio pilot with one narrowly scoped production flow, publish a measured workflow case study with permission and prioritize the highest-friction handoff.

### Growth scorecard
Track brief-to-approved-plan completion, time to first valid shot plan, plan validation failures, job dispatch success, asset receipt completeness, QC pass/rework ratio, workflow reuse, provider cost visibility and qualified studio evaluations. Do not count a compiled plan as a generated deliverable.

### Proof gates
Track plan creation, provider dispatch, media receipt and QC approval as separate states. Enterprise claims require verified tenant isolation, access control, provider contracts, media-retention policy and an incident process.