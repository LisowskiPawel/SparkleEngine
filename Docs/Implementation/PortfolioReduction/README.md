# Portfolio reduction: implementation order and module plans

[Final scope decisions](../PortfolioScopeDecisions.md) | [Engineering](../../Engineering.md) | [Goals](../../Goals.md) | [References](../../References.md) | [Roadmap](../../Roadmap.md) | [Code style](../../CodeStyle.md)

**Purpose:** deliver a functioning, substantially smaller engine whose retained source you can read, modify and explain. This is a staged refactor and complete-system retirement, not a filename purge. Sparkle stays the main portfolio piece: one maintainer at 10–15 hours/week; reviewer opens the prepared Launcher/Editor/Game bundle, explores ten scenes and inspects matching source. No new renderer, neural integration or developer SDK is added by this plan.

Decision selection is finished. Implementation and qualification are open. The worksheet's 194 stable IDs have exactly one dominant delivery owner below; recommendations are not silently promoted to user answers. Cross-module changes belong to the complete system owner. A touched module does not start a duplicate removal stage for that system.

## Authority and non-negotiable retained behavior

- [Goals / North Star](../../Goals.md#north-star): real results, understood math/data, proved claims, explicit ownership, usable evidence and less complexity. Keep personally reviewed source, not a generic rewrite generated to meet a size number.
- [Engineering / module boundaries](../../Engineering.md#module-boundaries), [data/lifetime](../../Engineering.md#data-and-lifetime) and [compatibility](../../Engineering.md#compatibility): keep narrow owners and dependency direction explicit. Use one current internal contract and update its producers and consumers together.
- [References / integration precedents](../../References.md#integration-precedents), [production studies](../../References.md#nvidia-production-studies) and [code style](../../References.md#code-style): use retained library/native mechanisms; own integration, invariants and maintenance. They motivate comparison/reuse, not imitation of every NVIDIA subsystem or a universal company tool standard.
- Separate game and render threads; bounded parallel world/load/cook/compile/recording work; data-oriented ranges/storage; Editor/UI affinity and game-owned mutation; immutable handoffs; both APIs, multiple GPU queues and fence-governed lifetime. One coordinator never means one worker. No serial replacement or coarse global lock as simplification.
- Real-time PT only; owned RHI/frame graph, both GBuffer routes, ReSTIR indirect, TLAS refit, DLSS SR/RR, subsurface, exposure/signals, basic Knight/Cesium animation, source cameras/lights/tangents, typed ECS, material variants and authored instance capability stay. Shared native capture/readback/EXR input is not Reference-only.
- Launcher iteration GUI/CLI, visual character, concurrent independent actions, actual-artifact readiness, path overrides and scene-ready handshake stay. Local style tooling stays; hosted source checks and sanitizer mode are selected for removal. Source/dependency/content sync is distinct from the undecided prepared-product import.
- Preserve native breadcrumbs/semantic markers, DRED, supported Vulkan checkpoints, Aftermath callbacks/sidecars/dumps and bounded completion, matched shader/native identity and tool launch. Remove only the extra managed incident workflow. A source check or successful launch never qualifies crash output.

This produces reviewer-ready engineering evidence, not a guarantee of a principal-level hiring outcome. The [role and professional studies](../../References.md#role-sources) stay dated; current job-market requirements were not resurveyed here. More readable ownership and measured correct behavior matter more than resemblance to sample code.

## Footprint and size targets

Live source basis: `039d7b802fbf2f3f46a076a4157c8e43ee27f662`, 25 November 2026, with the finalized documentation working tree. All **2,201 counted code/script files / 159,223 physical lines** still match their earlier file hashes. Renderer/RHI contain 74,620 lines together; the other counted code contains 84,603. Shader source (7,544 lines) and maintained patch text (1,071 lines) are separate. Fetched vendors, generated products, raw assets and these docs are not authored engine-code savings.

The frozen inventory of approved cuts identifies **137 distinct whole-file candidates / 9,488 existing lines**, plus **416 distinct lines in shared files**, before replacement/caller cleanup. Whole-file candidates split into **8,909 code/script lines** and **579 shader lines**. Do not subtract shader/data lines from the code-only 159,223 baseline. Candidates include gated cuts: they are a gross retirement pool, not a promised final reduction or permission to delete the file without checking remaining consumers.

Completed scene/KTX cuts are excluded. Reference/Application exports, PLY/RV-05 and other aliases are counted once. Containing rewrite scopes in module docs overlap and must never be added as guaranteed savings.

**Planning objective:** first close complete removals and use the resulting architecture to pursue substantial net reduction in the largest support owners. A useful stretch review target is **20% of the 84,603 non-Renderer/RHI lines (about 16,900)**; this is a design target, not an evidence-backed forecast. A 50% repository reduction is not supported by the present choices: much Renderer/RHI and several support capabilities are explicitly retained. Do not promise that number or remove multithreading/features to manufacture it.

For sizing designs, use these provisional review ceilings: Launcher about 14,000 lines (from 19,662), Editor about 9,500 (12,005), GameFramework about 10,000 (12,223), ShaderCompiler about 6,500 (7,938), Core about 6,300 (7,278). They are deliberate pressure on replacement complexity, not blind acceptance thresholds. Source moving into cookers, DLL exports/ABI work and new ED-23 persistence must be added back across the repository. If a ceiling is not attainable under retained contracts, show the measured lower bound and largest surviving responsibilities; revise the design target transparently rather than hiding moved code or reopening kept capabilities.

Every stage records: whole files/lines removed; shared lines removed; new/replacement lines; moved lines; net code/shader/script change by owner; removed public APIs, owned mutable stores, mode/CLI switches and dependency edges; asset/package bytes separately. Zero net savings in a tiny input-admission change is valid. A replacement that grows overall policy/state without a required accepted behavior is reworked, not declared a simplification. ED-23 is an explicitly accepted addition and its cost remains visible.

Include mandatory [versioning removal](#complete-delivery-clean-breaks-and-function-responsibility) in each stage's footprint. Count each deleted implementation and caller once under its owner, include replacement and moved code in the net change, and record any remaining versioning work in the owning stage. Keep the frozen candidate totals until the affected source has been remeasured. Count regenerated or deleted products separately from source savings.

## Module ownership and uniquely assigned retirement pool

The IDs in this table cover all 194 decision rows once. A module plan includes retained contracts and delegated participation even when it has no independent retirement. Whole-file columns are **files / physical lines**, shared-span columns are lines; shared file counts are not additive. These gross figures use the frozen inventory. The live queue tracks remaining delivery.

| Dominant owner / plan | Decision IDs owned | Whole-file pool | Shared spans |
| --- | --- | ---: | ---: |
| [01. Renderer](01_Renderer.md) | AP-03, RE-01, RE-02, RE-03, RE-04, RE-05, RE-06, RE-07, RE-08, RE-09, RE-10, RE-11, RE-12, RE-13, RE-14, RE-15 | 53 / 3,095 | 57 |
| [02. Editor](02_Editor.md) | ED-01, ED-02, ED-03, ED-04, ED-05, ED-06, ED-07, ED-08, ED-09, ED-10, ED-11, ED-12, ED-13, ED-14, ED-15, ED-16, ED-17, ED-18, ED-19, ED-20, ED-21, ED-22, ED-23, ED-24 | 24 / 2,394 | 35 |
| [03. Launcher](03_Launcher.md) | LA-01, LA-02, LA-03, LA-05, LA-06, LA-07, LA-08, LA-09, LA-10, LA-11, LA-12, LA-13, LA-14, LA-15, LA-16, LA-19, LA-20, LA-21, LA-22, LA-23, LA-24, LA-25, LA-26, LA-27, LA-28, AP-07, RV-01 | 8 / 639 | 239 |
| [04. Showcase content and conversion scripts](../../../Projects/Showcase/README.md) | PR-01, PR-02, PR-03, PR-04, PR-05, PR-07, PR-08, PR-11, PR-12, PR-15, PR-16 | 0 / 0 | 0 |
| [05. GameFramework and scene runtime](05_GameFramework.md) | GF-01, GF-02, GF-03, GF-04, GF-05, GF-06, GF-07, GF-08, GF-09, GF-10, GF-11, GF-12, GF-15, GF-16, RV-02, RV-03 | 8 / 355 | 1 |
| [06. RHI](06_RHI.md) | RH-01, RH-02, RH-03, RH-04, RH-05, RH-06, RH-07, RH-08, RH-09, TP-05 | 26 / 2,332 | 0 |
| [07. SourceImporters](07_SourceImporters.md) | IM-01, IM-02, IM-03, IM-04, IM-05, IM-06, IM-07, IM-08, IM-09, RV-04, RV-05 | 4 / 269 | 0 |
| [08. TextureCooker](08_TextureCooker.md) | TX-01, TX-02, TX-04, TX-05, TX-06, TX-07, TX-08 | 2 / 49 | 0 |
| [09. Build, packaging and repository automation](09_BuildPackaging.md) | LA-04, LA-17, LA-18, BU-01, BU-02, BU-03, BU-04, BU-05, BU-06, BU-07, BU-08, BU-09, BU-10, BU-11, BU-12 | 3 / 118 | 0 |
| [10. ToolSupport](10_ToolSupport.md) | TS-01, TS-02, TS-03, TS-04 | 0 / 0 | 0 |
| [11. Core](11_Core.md) | CO-01, CO-02, CO-03, CO-04, CO-05, CO-06 | 0 / 0 | 49 |
| [12. AssetCooker](12_AssetCooker.md) | AC-01, AC-02, AC-03, AC-04, AC-05, AC-06, AC-07 | 1 / 24 | 35 |
| [13. ShaderCompiler](13_ShaderCompiler.md) | CP-01, CP-02, CP-03, CP-04, CP-05, CP-06, CP-07, CP-08, CP-09, CP-10 | 8 / 213 | 0 |
| [14. SceneCooker](14_SceneCooker.md) | GF-13, GF-14, SC-01, SC-02, SC-03 | 0 / 0 | 0 |
| [15. MeshCooker](15_MeshCooker.md) | MC-01 | 0 / 0 | 0 |
| [16. MaterialCooker](16_MaterialCooker.md) | MA-01 | 0 / 0 | 0 |
| [17. Application hosts](17_Application.md) | AP-01, AP-02, AP-04, AP-05, AP-06, AP-08, AP-09, AP-10, AP-11 | 0 / 0 | 0 |
| [18. Shader assets and rendering data](18_ShaderAssets.md) | SH-01, SH-02, SH-03 | 0 / 0 | 0 |
| [19. Platform](19_Platform.md) | PL-01, PL-02, PL-03, PL-04 | 0 / 0 | 0 |
| [20. Third-party integration maintenance](20_ThirdParty.md) | TP-01, TP-02, TP-03, TP-04 | 0 / 0 | 0 |
| [21. Documentation and ownership handover](21_Documentation.md) | DO-01, DO-02, DO-03 | 0 / 0 | 0 |

## Cross-module systems: one owner each

| Complete system / responsibility | Dominant stage | Other modules changed in that stage |
| --- | --- | --- |
| Independent Reference PT, sessions/checkpoints/exports/UI/shaders | Renderer 1 | Application, Editor, ShaderAssets, ShaderCompiler, Core-only helpers, CMake/package/docs |
| Extra post-crash monitoring/catalog/inspection | Launcher 2 | Application and CMake diagnostics; protected native RHI/Renderer collectors remain |
| Skeletal qualification after morph retirement | [GameFramework Stage 1](05_GameFramework.md#stage-1-remove-morph-targets-throughout-the-pipeline) | Matching retained content and renderer outputs on both APIs |
| PTLAS plus exclusive native NVAPI dependency | RHI 1–2 | Renderer strategy, Editor settings, shaders, recipes/build/package/notices |
| Runtime Ozz construction -> cooked ready runtime records | SceneCooker 1 | SourceImporters, GameFramework, dependency linkage and generated assets |
| One prepared Knight scene / remove runtime multi-asset composition | SceneCooker 2 | Showcase product and sources, AssetCooker, GameFramework level/loader, Editor saved identity |
| General user-project discovery | ToolSupport 1 | Core/product roots, Launcher, cookers, CMake and packaging; Showcase only |
| Product-root/layout authority | Core 2 | Application/Launcher/tool composition and package-relative root resolution |
| Sole native toolchain/DLL/PCH route | BuildPackaging 1 | Launcher selection/configure/open behavior, engine/dependency exports and deployment |
| Editor asset/shader diagnostic frontend and exclusive producers | Editor 1 | Application/Renderer diagnostic producers, Core/API/build dependencies |
| Narrow maintainer object save; no package authoring | Editor 3 | GameFramework level writer/projection, cooked/source object identity and runtime capabilities |

## Suggested execution order

Start at the first ready item in the queue. Use the module plan and its linked evidence to resume a stage already in progress.

**Use the stage queue below to choose the next ready item.** Each module lists its actual dependencies and return point. GameFramework's remaining lifecycle qualification needs matching prepared scenes, Launcher crash qualification needs the selected build and final package qualification needs the final products. Work through independent items within a stage first, then take the next ready item in the queue. Stage numbers and decision IDs stay stable.

Use Stage 0 to establish the facts required for the next change. Cross-module participants can be changed under the owning system before their standalone visit. Prune their verified exits with the owning change.

| Wave | Stage priority, skipping unavailable work | Dependency / reason |
| --- | --- | --- |
| 0 | Stage 0 for [Renderer](01_Renderer.md), [RHI](06_RHI.md), [TextureCooker](08_TextureCooker.md), [BuildPackaging](09_BuildPackaging.md) and [Platform](19_Platform.md) | Capture the remaining controls as each dependent change approaches. Use existing design records and refresh any changed inputs. |
| 1 | [Renderer](01_Renderer.md) 1; [Editor](02_Editor.md) 1-2 (qualification) | Remove the optional renderer system and qualify the delivered Editor cuts. Preserve the current build route until its replacement qualifies. |
| 2 | [GameFramework](05_GameFramework.md) 1 (qualification); [RHI](06_RHI.md) 1-2; [SourceImporters](07_SourceImporters.md) 1; [TextureCooker](08_TextureCooker.md) 1 | Qualify retained skinning and close PTLAS and unused input chains. Update shared shader/cooked ABI consumers in each dominant cut. |
| 3 | [BuildPackaging](09_BuildPackaging.md) 1; [Launcher](03_Launcher.md) 2 (native qualification) | Qualify Clang/Ninja/DLLs before final native dump, source and symbol checks. Final acceptance matches the selected build identity. |
| 4 | [ToolSupport](10_ToolSupport.md) 1; [Core](11_Core.md) 2; [AssetCooker](12_AssetCooker.md) 1; [ShaderCompiler](13_ShaderCompiler.md) 1 | First visits 10-13: establish one Showcase/root/argument authority. Coordinate Core stage 2 with ToolSupport stage 1 as one root/product handoff, preserving real callers and accepted outputs. |
| 5 | [SourceImporters](07_SourceImporters.md) 2; [SceneCooker](14_SceneCooker.md) 1-2 (stage 2 qualification); [SourceImporters](07_SourceImporters.md) 3; [MeshCooker](15_MeshCooker.md) 1; [MaterialCooker](16_MaterialCooker.md) 1; [SceneCooker](14_SceneCooker.md) 3; [TextureCooker](08_TextureCooker.md) 2; [AssetCooker](12_AssetCooker.md) 3; [ToolSupport](10_ToolSupport.md) 2 | First visits 14-16, with the named returns: preserve Knight/Cesium, qualify the prepared scene, and close the remaining importer, cooker and catalog work. Conditional animation cuts stay open if equivalence fails; do not block a safe independent retained path or fake completion. |
| 6 | [GameFramework](05_GameFramework.md) 2 (qualification), 3; [Editor](02_Editor.md) 3-4; [Launcher](03_Launcher.md) 3 (selected-route qualification), 4 | Return to 05, 02 and 03: qualify the level lifecycle and narrow the remaining read-view, save and Editor contracts. Coordinate Editor stage 3 with GameFramework stage 3 in the same writer/identity change. |
| 7 | [Application](17_Application.md) 1-2; [GameFramework](05_GameFramework.md) 4; [Renderer](01_Renderer.md) 2-4; [ShaderCompiler](13_ShaderCompiler.md) 2-3; [RHI](06_RHI.md) 3; [ShaderAssets](18_ShaderAssets.md) 1; [Core](11_Core.md) 3; [Platform](19_Platform.md) 1 | First visits 17-19, with the named returns: close production host/thread ownership, final frame/shader/RHI contracts and neutral/native consumers. Apply batching/preprocessing cost gates. ShaderAssets and Platform participate earlier where their dominant system changes them; this wave closes their retained-boundary checks. |
| 8 | [BuildPackaging](09_BuildPackaging.md) 2-3; [ThirdParty](20_ThirdParty.md) 1-2; [BuildPackaging](09_BuildPackaging.md) 4; [Documentation](21_Documentation.md) 1-2 | First visits 20-21, with the named returns: finish dependency/patch and payload cuts before qualifying the final offline bundle and source handover. Documentation maintenance/pruning runs during every stage; final package/native evidence must match the final changed identity. |

**Cleanup runs throughout the queue.** Open cleanup stages cover their whole owner, including code outside the current feature diff. Start ready deletions during the relevant visit or while another stage is blocked. Run cleanup in bounded batches through the existing owners. Treat the applicable cleanup as part of each production change and complete independent cuts in the same session.

Each queued stage has one delivery owner. SceneCooker Stage 2 owns the remaining prepared-scene package and GPU qualification. Treat numbered ranges as priorities. Refresh affected observations when their source, build or shader inputs change.

## Stage protocol

Use this protocol with the owning module plan in the local SparkleEngine checkout. In Stage 0, review the proposed call path and ownership under [CodeStyle](../../CodeStyle.md#function-responsibility-and-orchestration). Identify avoidable templates and record the baseline the decision needs. Delivery includes the module's cleanup rules for the affected chain. A cleanup stage reviews the whole module and its real callers. Qualification exercises the delivered path against its remaining checks and records design findings with the owning cleanup stage. Dedicated GPU diagnostic runs belong to Launcher Stage 2 qualification. Reuse matching native results and leave missing observations open.

### Continue through blockers

- Respect the current permissions and leave any denied action unavailable for the session. If a tool, input or environment is missing, make a focused recovery attempt when authorized and useful. Defer it if the prerequisite is still unavailable. Optional local cleanup has an acceptance requirement only when it is a deliverable.
- Defer only the dependent change or check. Continue independent implementation and checks in the current stage, then move to the next ready queue item within the session's authorized scope. Use the actual dependency, such as a shared schema or required producer, to decide what can proceed. Keep working while a shared build tree is busy, using checks or edits that do not require it.
- A missing qualification observation leaves that claim open. Deliver safe source changes that do not require the missing evidence for adoption. Where evidence is a condition for replacing a working path, keep that path active until the condition passes. A failed check that exposes a regression holds the affected change while independent work continues.
- In the existing stage, record one short entry with the denied action or missing input, the affected exit, and what would let it resume. Keep the details in existing local evidence if needed. Revisit when the prerequisite changes. End with open work only when the remaining authorized items all depend on unavailable conditions.

### Implement and verify

Start editing the first ready production change once its callers, invariant and required inputs are understood. Use Stage 0 for that decision in the same session. A separate planning pass or receipt is unnecessary for a code change whose checks can be recorded in the handoff.

1. Before editing a slice, check the live diff, working-tree identity, real callers, ownership and build membership. Preserve concurrent work. Name the retained behavior the change serves under [Goals](../../Goals.md#product-scope) and the specific ownership or data-flow principle from the stage's example in [References](../../References.md). Use the existing artifact layout or a separate canonical build root. Freeze matching inputs and comparison bounds where adoption depends on equivalence or measured cost.
2. Deliver each ready change through its producer, consumers, registrations and active outputs. Apply the module's [surviving-design contract](#reshape-the-surviving-design), [mandatory versioning cleanup](#complete-delivery-clean-breaks-and-function-responsibility) and [retirement closure](#transitive-retirement-closure-repeat-to-a-fixed-point). Review shared payloads and snapshots from writer through final reader and retirement. Reuse the authority and lifetime already in place, and preserve retained behavior, parallel work and external ABI.
3. Before handoff, reread the entire stage diff, including replacements, new files and cross-module callers, against the stated goal and reference principle. Check intent, responsibility, state and templates using [CodeStyle](../../CodeStyle.md#function-responsibility-and-orchestration). Start with the smallest existing project check that can catch a regression, then exercise the affected real paths. Use the project's changed-file style check where applicable and run `git diff --check`.
4. Record the observed checks and unmet acceptance in the handoff. Keep the matching source and input identity, command, result and limits in existing stage evidence where later acceptance depends on them. Build, GUI, GPU, image, performance and package observations each support claims within their observed scope. Record additions, removals and moved code across the affected owners, with approved new behavior shown separately in the [footprint](#footprint-and-size-targets). Keep temporary probes out of the submitted diff and preserve existing tests for retained behavior.
5. Delete a completed stage from its plan in the same change that delivers it, including its heading, checklist and prompt. Deletion marks completion once its deliverables and required acceptance checks are complete. Remove completed queue and closure entries, repair incoming links and keep the remaining stage and decision numbers. For partial delivery, keep only the unmet work and checks.

## Complete delivery, clean breaks and function responsibility

Assume the user freshly syncs the depot and builds and cooks from that source. Each stage must remove all Sparkle-owned versioning code in its affected chain. A cleanup stage must cover its whole module and the real producers and consumers across module boundaries. Remove format and ABI version tracking, compatibility readers, migration paths, version-based dispatch, and generation counters, epochs, revisions, content fingerprints and histories used to track changes. Update producers and consumers together and regenerate disposable outputs from the current contract. A cleanup stage stays open while versioning code in its scope remains.

Use current object identity, request settlement, immutable ownership, and GPU fences to reject stale work and retire resources safely. Preserve the live identities required by retained handles, existing previous-frame rendering inputs, Editor undo and console recall, and external SDK and tool contracts. Keep source and product hashes in local qualification receipts only. Keep third-party source pins with their recipes.

If a conditional replacement fails its gate, keep the current working path and leave the cut open.

Read every changed function and its callers against [CodeStyle](../../CodeStyle.md#function-responsibility-and-orchestration) before mechanical checks. Give each function one cohesive purpose and an intent-based name. Express workflow decisions as domain steps with explicit inputs and results. Keep substantial I/O, decoding, computation, native work and UI mechanics with the operation that owns them. Keep small cohesive work together and remove duplicate state, policy and forwarding layers. Split functions by responsibility and shared lifetime.

### Keep production code functional

- Apply [the template guideline](../../CodeStyle.md#templates) to each change. Prefer concrete types and named operations. During the module's cleanup stage, trace existing Sparkle-owned templates through real callers and replace ones that can become simpler concrete code. Keep only the generic boundary that has a current justification. Preserve type, layout and lifetime guarantees when migrating callers and continue independent work if a conversion needs evidence that is unavailable.
- Remove all noncritical diagnostic and error-handling code from the module. Delete success chatter, repeated reports, dormant debug output and noncritical assertions. Remove a repeated check only after tracing every path to the consumer and showing that the admitted data stays valid through use. Preserve external admission and checks of changing identity, capacity and lifetime at their responsible boundary. Remove the counters, formatters, switches, fields, wrappers and branches that only support the deleted output.
- Trace each throw, catch and error branch through the actual caller. Let an existing failure reach its owner directly. Remove a catch that only logs, relabels or rethrows without useful context, recovery or a boundary obligation. Keep the minimum handling that prevents bad input, unsafe lifetime, corruption or partial publication, preserves the accepted result or makes a failed required operation actionable. Maintain required cleanup, settlement, exit codes and `noexcept`/worker/native exception boundaries. Report the cause once through the existing result channel.
- Remove redundant tooltips, hover-only explanations, hidden copy and repeated labels or status from UI owners. Delete the presentation state and callbacks used only by that text. Keep text and behavior needed to identify a control, navigate with keyboard or assistive technology, understand progress or failure, or confirm a consequential action. Keep widget IDs used for behavior or persistence. Use the shortest actionable copy.
- Ship production diffs first. Use existing checks and real consumers to exercise one relevant success and failure path, plus lifetime or publication where affected. Report the net change across the affected chain. Keep verification and evidence tooling outside production code.

### Renderer and RHI diagnostic retention

Apply this rule at the producing owner and through Application, Editor, Launcher, ShaderCompiler, ShaderAssets, the build and SDK bindings. Add no Renderer or RHI diagnostics, logs, assertions or validation checks, including indirectly through a new wrapper. Do not remove a working diagnostic path as a side effect of deleting a UI or a report.

- **Renderer:** retain critical graph, resource, shader/pipeline and provider failure context. Protect the existing pass scopes, timings, captures, signal views and memory evidence that a graphics reviewer can use. For each discretionary retained diagnostic channel, name the real Sparkle consumer, the question it answers and a comparable NVIDIA repository implementation below. Remove unbacked optional chatter and duplicate checks after tracing their callers.
- **RHI:** preserve native API and device-loss failure context and the existing diagnostic path on both backends. Protect debug-layer warnings/errors, DRED, Aftermath dumps and shader correlation, Vulkan checkpoints, semantic marker identity and lifetime, bounded collection completion, PIX/RenderDoc capture, useful GPU timings and memory evidence. Use the same NVIDIA precedent and live-consumer test for discretionary reviewer output. Remove duplicates, dead channels and unsupported discretionary output only after checking that the required evidence survives. If equivalence is uncertain, keep that item and continue independent work.
- Compare the affected channel through its real consumer on the affected backend. A native failure mode or platform contract can require evidence beyond an NVIDIA sample. Use the sample for precedent and the existing Sparkle path for proof. An unavailable capture or hardware check holds only the removal that depends on it.

| Diagnostic to preserve when used | NVIDIA repository precedent |
| --- | --- |
| A useful graph compilation failure and named execution/pass scopes | [Falcor graph compilation](https://github.com/NVIDIAGameWorks/Falcor/blob/759aad033ff610fb0d82c74f7e0a508d0096d5f2/Source/Falcor/RenderGraph/RenderGraph.cpp) and [Falcor pass profiling](https://github.com/NVIDIAGameWorks/Falcor/blob/759aad033ff610fb0d82c74f7e0a508d0096d5f2/Source/Falcor/RenderGraph/RenderGraphExe.cpp) expose the compiler cause and name measured work at graph and pass scope. |
| Owned validation messages and usable GPU timings/readback | [NVRHI Programming Guide](https://github.com/NVIDIA-RTX/NVRHI/blob/6b96fb03e07539f08327aea76c56d55f1de9d906/doc/ProgrammingGuide.md) describes the device validation callback and deferred consumption of readback and timer queries. |
| GPU fault dumps, named markers and shader/debug correlation | The [Nsight Aftermath D3D12 tracker](https://github.com/NVIDIA/nsight-aftermath-samples/blob/d3585be2c58b1c23ff29a77713b0d04c2de8b70a/D3D12HelloNsightAftermath/NsightAftermathGpuCrashTracker.cpp) registers dump, shader and marker callbacks. The [Vulkan sample's source guide](https://github.com/NVIDIA/nsight-aftermath-samples/blob/d3585be2c58b1c23ff29a77713b0d04c2de8b70a/VkHelloNsightAftermath/README.md#source-organization) identifies its dump tracker and shader source mapping. |
| Explicit validation and captured visual evidence | [RTXPT's command-line options](https://github.com/NVIDIA-RTX/RTXPT/blob/303b408ab81790a5051abd7573830b7a4112eb8e/README.md#command-line) expose opted-in graphics validation and screenshot capture. |
| Useful memory evidence | [NVIDIA Vulkan memory-budget sample](https://github.com/nvpro-samples/vk_mini_samples/blob/1ca74a9c2b459848fded141dc14392dcc9e88029/samples/memory_budget/memory_budget.cpp) exposes device usage and budget and acts on over-budget state. |

## Reshape the surviving design

Removing a capability changes the assumptions of its callers and its former shared infrastructure. A stage is complete only when the surviving system uses that smaller scope directly. Deleting implementations while retaining an obsolete general protocol, mode selector or intermediate model is incomplete. Each module's **Adapt the surviving design** section defines its concrete target and checks; apply only the parts affected by that stage, without reopening accepted capabilities.

Record the affected before/after design in the existing stage evidence. Use the questions relevant to the change.

| Design question | Required result |
| --- | --- |
| Which assumption disappeared? | Name the approved decision and the obsolete requirement: another user project, renderer, composition mode, compiler, input format, inspector or publication strategy. Distinguish this from deliberately retained alternatives. |
| What becomes simpler for the remaining consumer? | Show actual target signatures, fields/schema, state transitions, call sequence and dependency edges. Remove policy arguments, tags, registries, caches and synchronization that served only the retired branch; update callers to the smaller contract. Preserve checks for real external inputs and lifetimes. |
| What must cross the module boundary? | For each changed payload or snapshot field, identify its producer, live reader and required lifetime. Prefer the existing typed value, stable identity, immutable storage or lifetime-safe view. Derive values from accepted state where safe and remove mirrored fields, one-use envelopes and full-array copies. Keep copies or distinct representations required for independent readers, on-disk or GPU layout, undo or previous-frame rendering. Check publication and retirement with a held reader when lifetime changes. |
| Where does responsibility now belong? | Identify the policy owner, cohesive implementation operations and composition boundary. Merge forwarding-only layers sharing an invariant; keep independent invariants/lifetimes separate. Use intent-based functions at one useful abstraction level, not a compressed god function. |
| How does the change preserve parallel work? | Show game/render/UI/worker and queue handoffs, borrowed-data lifetime, admission bound, settlement and retirement. Remove obsolete coordination while retaining dependency-correct parallel capacity. Fewer states do not justify a global lock or synchronous replacement. |
| Which precedent applies? | Use the one named in the stage prompt and trace the equivalent Sparkle boundary. Check local correctness and measure cost where the stage requires it. |
| What proves the design improved? | Exercise a real retained caller end to end and its changed failure/lifetime path. Show removed API/state/branch/dependency obligations and net footprint including replacements and callers. Explain surviving general boundaries by retained invariants or accepted capabilities. Mark unrelated rows not applicable with a reason; do not force a rewrite of an already small cohesive owner. |

Stage 0 specifies this design; delivery stages implement and verify it. Keep the comparison in the existing ignored receipt, not another architecture database or permanent audit tool. For example, the selected build route should remove redundant compiler/generator policy throughout Launcher and CMake, while still admitting both graphics APIs and six profiles. Moving multi-source preparation to cooking should leave one prepared-scene runtime contract, not runtime composition hidden behind a one-item list. Native GPU fault completion remains required even when its Launcher incident UI disappears.

### Reference choices and limits

Each stage names the comparable source in [References](../../References.md) and the specific Sparkle shape it should produce or preserve. Study the named entry point, API or data flow. Carry over the relevant ownership principle. Apply the local [function responsibility rule](../../CodeStyle.md#function-responsibility-and-orchestration) and [file placement rule](../../Engineering.md#file-placement).

- Read the affected entry point with its callers. The workflow tells the reader what happens next through intent-based functions and explicit inputs and results. I/O, native calls, data transformations and UI mechanics stay in the operations that own them.
- Give each function one reason to change. Shorten long functions when they mix workflow decisions with mechanics or carry independent invariants. A file groups one cohesive capability, invariant or lifetime. Move out unrelated responsibilities and keep cohesive state together. Remove forwarding-only helpers, speculative layers and duplicate policy or state.
- Accept the local shape through the actual caller, the changed source and the relevant behavior checks. Plan-only stages review the proposed boundaries. Qualification-only stages verify the delivered design. Keep upstream features outside scope unless the local stage already requires them.

Use these checks in the current change. Skip unavailable reference retrieval or qualification work that affects only one cut and continue independent delivery.

## Transitive retirement closure: repeat to a fixed point

Audit basis: all six authority documents were scanned on 28 November 2026; all 66 approved removal IDs still map to one dominant stage. The per-module **Named retirement closure** tables enumerate their direct and indirect retirement surfaces, with explicit retained consumers. Narrowed green capabilities also have closure entries: notably four-scope Clean, DLL/Rider policy, level grammar and bounded persistence. Decision coverage alone does not establish dependency closure or runtime proof.

For every removal, walk **incoming callers/producers and outgoing dependencies**, then repeat after each retirement. Classify each discovered node as **retired**, **retained with a named live consumer**, or **unresolved**. An unresolved exclusive dependency keeps the owning stage open. A helper used only by another removed helper is still part of the same cut. Do not stop when the visible feature or its top-level source directory disappears.

The closure manifest must cover these surfaces where applicable:

- Public/private types, functions, exports, forwarding adapters, enums/flags, callbacks/registries, fields, duplicated derived state, task/queue messages, caches, locks and lifetime/error paths.
- Host/UI/CLI commands, option aliases/defaults/persistence, menus/icons/status/preview/history models and generated metadata/facts.
- Imported/cooked/runtime/shader schemas, layout/reflection, indices/resources, registrations/includes/source maps, dependency pins and validators. Regenerate disposable outputs in place and verify that the current reader rejects retired layouts.
- CMake source/target/link edges (including private transitive and LINK_ONLY), includes/definitions/options, discovery/acquisition, patch/binding/source-admission identities, SDK runtime/plugin files, deployment/package inventories and only their now-unneeded notice/attribution writers.
- Selected content/recipes and every constituent source dependency, active cooked/cache/package products, scripts/automation/test/validation callers and live documentation commands/promises.

For a library/SDK, track source use, generated registrations, target closure and dynamically staged/plugin/runtime consumers. Zero text matches alone do not prove absence. Delete the recipe/target/acquisition/deployment only after the last real retained consumer vanishes; otherwise narrow it to required components (for example, disable upstream Assimp PLY while keeping FBX). Native sources, compiled third-party objects, runtime package bytes and raw content bytes are separate footprint measures. Retain required licenses; archived role/research references are not executable retired systems.

Remove stale products only from the controlled active output/layout selected by that owner, then recook/rebuild/repackage and verify the narrowed inventory. Do not purge historical validation snapshots, rehearsal archives, arbitrary downloads/captures or admitted source caches to make the footprint look smaller. A historical name is not a live consumer or an authorization for disk deletion. Acceptance requires removal from active inputs, outputs and supported workflows. Deleting ignored local copies, caches or snapshots and reclaiming their disk space are optional unless explicitly requested as deliverables.

Keep a closure receipt tied to the checked source. Include the final consumer, target and runtime inventory, rejection of retired entry routes and output contracts, checks for retained consumers, and net source, API, state, dependency and compiled-payload counts including replacements. Update after deletion until no newly orphaned owned node remains. This is a scoped implementation receipt using actual owners/tools, not a new permanent source-text policy engine or generic dependency framework. Keep CodeStyle SRP/orchestration and parallel lifetime checks in the same closure review.

Concrete audit additions: CleanScope planners/executors/UI mappings under LA-09/10; Assimp's enabled PLY build component under IM-03/RV-05; GameFramework's Ozz offline link under GF-13; NVAPI generated dependency facts/acquisition/target options under TP-05; incident inspector script chains under LA-15/AP-07; validation/report consumers and retained SPIRV-Tools debug runtime; batch-wrapper documentation callers. The original gross line pool is not increased by these candidates without a refreshed unique measurement. Each is a required trace/closure, not permission to remove a shared retained dependency.

## Conditional cuts and recording gaps

IM-08/IM-09/SC-03 and the GF-13 Ozz replacement keep their Knight/Cesium motion gates. Preserve current working support while equivalence is unverified. Use the delivered prepared-scene path for the outstanding package, GPU and animation checks. [Knight motion qualification](14_SceneCooker.md#deferred-knight-motion-qualification) stays open in SceneCooker Stage 1 and does not hold the prepared-scene change or independent queued work. CP-04 requires a smaller correct native include/debug/invalidation path. RE-07 needs equivalent-workload performance/memory bounds. Native GPU diagnostics require actual usable data after the final build/shader identity.

Five cells were still `-` in the frozen worksheet: **BU-05, BU-06, DO-01, DO-02, DO-03**. No new deletion or release prerequisite is inferred from them. Preserve current prepared-product import until BU-05 is explicitly decided; preserve local style tools as required by your earlier instructions/Engineering while BU-06's worksheet cell is blank. Do not make three case studies or future neural features a new prerequisite. Existing Engineering rules already require pruning completed implementation stages; DO-03's final worksheet-retention choice is not needed to begin approved removals. These recording gaps do not block independent authorized work.

Already completed scene/KTX removals, task-runtime replacement and SDL3 replacement are not reopened as implementation stages. Their product qualification limitations remain with their owning plans. PLY and the remaining source/build/runtime cuts still exist in source and are planned, not delivered. An owning stage retains only unmet cleanup or qualification work after a partial delivery.

## Final reduced-engine gate

The selected ten maps and both Editor/Game products run from Launcher using prepared data on D3D12/Vulkan; Knight/Cesium animate; approved controls/edits, undo, maintainer save and reviewer reset work. Both API resource/queue/thread contracts and native captures/breadcrumbs/crash exports remain usable. The source-workspace Launcher builds/cooks/syncs/cleans/debugs with the selected toolchain and actual artifact readiness; one-file/no-op iteration and parallel overlap are measured. The extracted runtime bundle works offline without an IDE/compiler/cooker; rights and existing rendering/Vulkan/material-parity limits are honestly resolved or stated before external presentation.

The owner can read the remaining first-party implementation, draw its data/lifetime/thread flow, explain key math/units/assumptions and make a small manual change through a real debugger/build. The architecture/source guide points directly to the actual owners. Publish the measured final footprint and largest remaining obligations alongside results, not a subjective masterpiece label. Principal-review readiness is demonstrated through these inspectable facts, attribution and rejected alternatives, not asserted from a line count.

## Release measurement and open qualification

These existing product requirements and observations are relocated from the high-level guides, not new release prerequisites or proof of completion. Preserve the limits in Roadmap and qualify the final affected identities. Earlier delivery receipts retain their original limits; module plans own the corresponding outstanding checks.

### Benchmark and frame protocol

The first benchmark system is the Ryzen 9 8940HX / GeForce RTX 5070 Ti Laptop machine with about 64 GiB RAM, 12 GiB GPU memory and NVMe storage. Record its actual OS, driver and build with every result.

Use ShippingGame at 1920x1080 with the declared native real-time Lit or DLSS Quality/Ray Reconstruction configuration, SDR output and the retired lens effects absent. Disable VSync and validation for measurement. After settling, warm up for at least 300 frames, then measure at least 300 valid frames. Repeat three times per scene and backend.

Presented, CPU and GPU 95th-percentile frame times must each be at most 33.33 ms. Report tails, exclusions, load time, memory and thermal behavior. Generated frames, dynamic quality, silent fallback or changing quality after measurement cannot satisfy the target.

### Supplied starting configuration

Target D3D12, real-time Lit, VSync On, automatic histogram exposure, ACES approximation, SDR and neutral grading. HDR display, vignette and chromatic aberration are selected for removal, not optional starting modes; existing source/settings still need implementation cleanup. VSync off is a benchmark setting, not a change to the default. Retain both GBuffer algorithms and existing subsurface shading within that frame.

### Existing product blockers

Scene exports and unsigned archives may support feature testing before publication approval; qualify the final package's actual files separately. The earlier package has a scene-publication interruption defect; package removal was outside its tested scope. Repairs need a newly tested archive; image, performance, native-API, reproduction and publication gates remain open. Later RELAX and renderer extensions are not release prerequisites.

Keep product blockers open through final qualification: raster/ray material parity for UV transforms, address modes and occlusion strength; the unresolved Vulkan swapchain allocation failure; and full image/package/reproduction checks on both APIs. Isolated cooker or sampling results do not close those gates. See the retained [texture-cooking boundary](../PortfolioScopeDecisions.md#texturecooker).

## Local evidence for this planning pass

`build/validation/portfolio-module-plans-20261125/` stores scope/source hashes, unique retirement allocation, full decision-to-stage ownership and review results. All 194 worksheet IDs and all 66 approved removal IDs are mapped exactly once. Older file-level selections were rechecked against current source; retired level records are excluded and Candles catalog spans were remeasured. These are source-planning receipts only; no implementation/build/cook/GPU/package acceptance was run by generating these plans.

Prompt revision: 28 November 2026. The remaining stages have individual prompts, acceptance criteria and specific failure modes. Historical source/footprint observations above remain dated; this revision does not qualify implementation behavior.

Survivor-design revision: 28 November 2026. All 21 module plans specify structural adaptations and checks; every stage prompt enforces the applicable design. Primary-source reference lessons and limits are linked above. `build/validation/portfolio-survivor-design-20261128/` records the documentation comparison, decision/stage/closure preservation and link/source checks; no production change or runtime acceptance is implied.
