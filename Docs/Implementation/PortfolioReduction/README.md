# Portfolio reduction: implementation order and module plans

[Final scope decisions](../PortfolioScopeDecisions.md) | [Engineering](../../Engineering.md) | [Goals](../../Goals.md) | [References](../../References.md) | [Roadmap](../../Roadmap.md) | [Code style](../../CodeStyle.md)

**Purpose:** deliver a functioning, substantially smaller engine whose retained source you can read, modify and explain. This is a staged refactor and complete-system retirement, not a filename purge. Sparkle stays the main portfolio piece: one maintainer at 10–15 hours/week; reviewer opens the prepared Launcher/Editor/Game bundle, explores ten scenes and inspects matching source. No new renderer, neural integration or developer SDK is added by this plan.

The worksheet’s 194 stable IDs have one dominant owner each. Use the [code queue](#suggested-execution-order) for implementation and the [qualification queue](#product-qualification-queue) for product evidence and adoption.

## Authority and non-negotiable retained behavior

- [Goals / North Star](../../Goals.md#north-star): real results, understood math/data, proved claims, explicit ownership, usable evidence and less complexity. Keep personally reviewed source, not a generic rewrite generated to meet a size number.
- [Engineering / module boundaries](../../Engineering.md#module-boundaries), [data/lifetime](../../Engineering.md#data-and-lifetime) and [compatibility](../../Engineering.md#compatibility): keep narrow owners and dependency direction explicit. Use one current internal contract and update its producers and consumers together.
- [References / integration precedents](../../References.md#integration-precedents), [production studies](../../References.md#nvidia-production-studies) and [code style](../../References.md#code-style): use retained library/native mechanisms; own integration, invariants and maintenance. They motivate comparison/reuse, not imitation of every NVIDIA subsystem or a universal company tool standard.
- Separate game and render threads; bounded parallel world/load/cook/compile/recording work; data-oriented ranges/storage; Editor/UI affinity and game-owned mutation; immutable handoffs; both APIs, multiple GPU queues and fence-governed lifetime. One coordinator never means one worker. No serial replacement or coarse global lock as simplification.
- Real-time PT only; owned RHI/frame graph, both GBuffer routes, ReSTIR indirect, TLAS refit, DLSS SR/RR, subsurface, exposure/signals, basic CesiumMan animation, source cameras/lights/tangents, typed ECS, material variants and authored instance capability stay. Shared native capture/readback/EXR input is not Reference-only.
- Launcher iteration GUI/CLI, visual character, concurrent independent actions, actual-artifact readiness, path overrides and scene-ready handshake stay. Local style tooling uses PowerShell and the repository's formatter rules. Source/dependency/content sync is distinct from the undecided prepared-product import.
- Preserve native breadcrumbs/semantic markers, DRED, supported Vulkan checkpoints, Aftermath callbacks/sidecars/dumps and bounded completion, matched shader/native identity and tool launch. Remove only the extra managed incident workflow. A source check or successful launch never qualifies crash output.

This produces reviewer-ready engineering evidence, not a guarantee of a principal-level hiring outcome. The [role and professional studies](../../References.md#role-sources) stay dated; current job-market requirements were not resurveyed here. More readable ownership and measured correct behavior matter more than resemblance to sample code.

## Footprint and size targets

The submission changelist has **2,016 code/script files and 139,678 lines**, down **19,545 (12.28%)** from 25 November. The non-Renderer/RHI share is **70,827 lines**, down **13,776 (16.28%)** from 84,603. See the [counting basis, separate shader and patch totals, and module breakdown](../PortfolioScopeDecisions.md#where-the-code-footprint-actually-is).

The current changelist contributes **3,935** of the net reduction, including **2,916** lines outside Renderer/RHI. The original **20% non-Renderer/RHI stretch target** would leave at most 67,682 lines, another **3,145** below this snapshot. Use the existing module ceilings to prioritize design review. Keep moved responsibilities, replacements and ED-23 persistence in the net count. At final handover, explain any remaining difference against the retained responsibilities and the measured alternatives.

| Module | Original lines | Current lines | Review ceiling | Current vs. ceiling |
| --- | ---: | ---: | ---: | ---: |
| Launcher | 19,662 | 14,999 | 14,000 | +999 |
| Editor | 12,005 | 8,957 | 9,500 | −543 |
| GameFramework | 12,223 | 10,417 | 10,000 | +417 |
| ShaderCompiler | 7,938 | 7,113 | 6,500 | +613 |
| Core | 7,278 | 6,410 | 6,300 | +110 |

The frozen gross inventory had 137 whole code/script/shader paths (8,909 code/script lines and 579 shader lines) and 416 lines in shared files. The live path comparison found **96 of the 137 paths absent**. The **41 present paths** belong to Renderer’s owned cuts across modules and contain **2,407 code lines and 487 shader lines** today. Path presence measures the remaining old inventory. Reclassify shared spans and retained consumers at each adoption because those files have changed since the selection. [Path and owner receipt](../../../build/validation/portfolio-scope-refresh-20261206/footprint.json)

Every stage records removed, new/replacement and moved lines, net code/script and shader changes, and changes to public APIs, mutable stores, mode/CLI switches and dependency edges. Record asset and package bytes separately. Include the applicable [clean-break work](#complete-delivery-clean-breaks-and-function-responsibility).

### Remaining reduction work

The 20% support-code target is **67,682 lines or fewer**, a gap of **3,145** at the measured changelist. The two existing adoption candidates touch disjoint paths. Their patch diffs include replacement and caller code. Count the portion within the frozen code/script inventory outside Renderer and RHI toward this target. [Original candidate diffs and cut dispositions](../../../build/validation/portfolio-scope-refresh-20261206/size-coverage.json)

| Approved change | Candidate net support-code reduction | Adoption status |
| --- | ---: | --- |
| [Reference renderer retirement](ReferencePathTracerRetirement.md) | 1,469 | Code acceptance passed on the frozen full changelist. Image, memory, lifetime and displayed-frame checks gate adoption. |
| [Sole Clang/Ninja DLL build route](../../../build/validation/portfolio-reduction/buildpackaging-stage1/live-20261206/REPORT.md) | 562 | Code acceptance passed in the full-changelist candidate. Matched timing and canonical migration remain in [build qualification](09_BuildPackaging.md#stage-0-finish-the-native-build-timing-baseline). |

If both adopt at those sizes, support code reaches **68,796 lines**. The verified Core and ShaderCompiler publication changes remove another **52** and **397** lines, respectively, bringing the projection to **68,347** with **665** left. The two remaining allocations total **855 lines**. Measure each replacement before crediting savings. [Core Stage 4](11_Core.md#stage-4-simplify-file-set-publication) · [ShaderCompiler delivery receipt](../../../build/validation/portfolio-reduction/shadercompiler-stage-4/REPORT.md)

| Owning stage | Net design objective | Work to size |
| --- | ---: | --- |
| [Launcher 3](03_Launcher.md#stage-3-replace-buildstatus-bookkeeping-with-a-small-execution-flow) | 480 | Shared scene admission and Qt scope and Activity changes remove 94 lines before the toolchain rebase. The isolated UCRT admission follow-up adds eight Launcher and 14 CMake lines. Remeasure the combined result on adoption. |
| [GameFramework 4](05_GameFramework.md#stage-4-close-reduced-runtime-path-and-explain-ownership) | 375 | Stage 2 delivered 232 lines of load reduction. Size the remaining 143 lines in world and render publication after tracing stale-work and retirement consumers. |

Run these reviews while adoption checks are open where the source paths are independent. Refresh the remaining gap after each landing. If a candidate grows or a refactor cannot preserve its contract within its design objective, record the measured delta and review the next owner slice before allocating more work. Credit the Reference-specific host deletion once under Renderer. The size target passes when the submission inventory reaches 67,682 support-code lines or fewer. Record any shortfall as open and leave the accepted scope in force.

Keep [automatic batching](01_Renderer.md#stage-3-remove-automatic-mesh-batching-only-through-its-cost-gate), [clip and curve narrowing](07_SourceImporters.md#stage-2-narrow-qualified-clip-and-curve-inputs) and [enkiTS patch pruning](20_ThirdParty.md#stage-1-retire-only-unused-enkits-extensions-after-consumers-vanish) gated independently. The size projection uses zero lines from these cuts. Authored shader lines, maintained patch lines and package bytes have their own counts. BU-05 remains an unanswered product-import choice. Editor already meets its original review ceiling, so focus its remaining work on the retained behavior and shared contracts.

## Module ownership and delivery

The 194 decisions below retain the original owners. Source cuts with a dependent runtime or package exit stay linked to that exit.

| Dominant owner | Decision IDs owned | Delivery disposition |
| --- | --- | --- |
| [01. Renderer](01_Renderer.md) | AP-03, RE-01, RE-02, RE-03, RE-04, RE-05, RE-06, RE-07, RE-08, RE-09, RE-10, RE-11, RE-12, RE-13, RE-14, RE-15 | SDR and lens-effect cuts are in source. Reference retirement passed isolated code acceptance. Batching remains in use. Real-time frame and cost qualification remain. |
| [02. Editor](../PortfolioScopeDecisions.md#editor) | ED-01, ED-02, ED-03, ED-04, ED-05, ED-06, ED-07, ED-08, ED-09, ED-10, ED-11, ED-12, ED-13, ED-14, ED-15, ED-16, ED-17, ED-18, ED-19, ED-20, ED-21, ED-22, ED-23, ED-24 | Inspection UI, property search and completion cuts are delivered. Retained inspection, source save, reviewer reset and frontend checks remain. |
| [03. Launcher](03_Launcher.md) | LA-01, LA-02, LA-03, LA-05, LA-06, LA-07, LA-08, LA-09, LA-10, LA-11, LA-12, LA-13, LA-14, LA-15, LA-16, LA-19, LA-20, LA-21, LA-22, LA-23, LA-24, LA-25, LA-26, LA-27, LA-28, AP-07, RV-01 | Shared scene admission and Qt scope controls are in the changelist. Selected-route adoption, matching suite readiness, physical frontend, and native fault qualification remain. |
| [04. Showcase content and conversion scripts](../../../Projects/Showcase/README.md) | PR-01, PR-02, PR-03, PR-04, PR-05, PR-07, PR-08, PR-11, PR-12, PR-15, PR-16 | [Shipping coverage](09_BuildPackaging.md#stage-4-close-the-inspection-bundle-and-maintainer-iteration-loop) remains open for the current ten-level catalog. |
| [05. GameFramework and scene runtime](05_GameFramework.md) | GF-01, GF-02, GF-03, GF-04, GF-05, GF-06, GF-07, GF-08, GF-09, GF-10, GF-11, GF-12, GF-15, GF-16, RV-02, RV-03 | Morph removal and the reduced load lifecycle are delivered. Match skinning, delayed retirement, load cost and final animated playback. |
| [06. RHI](06_RHI.md) | RH-01, RH-02, RH-03, RH-04, RH-05, RH-06, RH-07, RH-08, RH-09, TP-05 | PTLAS and the NVAPI provider are retired. Match queue/lifetime and native fault results to the adopted products. |
| [07. SourceImporters](07_SourceImporters.md) | IM-01, IM-02, IM-03, IM-04, IM-05, IM-06, IM-07, IM-08, IM-09, RV-04, RV-05 | PLY/embedded texture cuts closed. Conditional importer work has its own stage and uses SceneCooker’s playback gate. |
| [08. TextureCooker](../PortfolioScopeDecisions.md#texturecooker) | TX-01, TX-02, TX-04, TX-05, TX-06, TX-07, TX-08 | Local codec, batch and publication checks closed. Renderer owns final material parity. |
| [09. Build, packaging and repository automation](09_BuildPackaging.md) | LA-04, LA-17, LA-18, BU-01, BU-02, BU-03, BU-04, BU-05, BU-06, BU-07, BU-08, BU-09, BU-10, BU-11, BU-12 | Isolated build candidate accepted. Finish matched timing and canonical migration, then qualify the final source and offline bundle. |
| [10. ToolSupport](../PortfolioScopeDecisions.md#toolsupport) | TS-01, TS-02, TS-03, TS-04 | Showcase tool paths and catalog delivery closed. Final build/cook/readiness stays with Launcher and packaging. |
| [11. Core](11_Core.md) | CO-01, CO-02, CO-03, CO-04, CO-05, CO-06 | [Local closeout recorded](../../../build/validation/portfolio-reduction/core-closeout/20261205-973ffd4/REPORT.md). File-set simplification has a Core stage and follows the actual consumers. |
| [12. AssetCooker](../PortfolioScopeDecisions.md#assetcooker) | AC-01, AC-02, AC-03, AC-04, AC-05, AC-06, AC-07 | [Direct file-set publication, compact Cook All and rollback checks](../../../build/validation/portfolio-reduction/assetcooker-stage-4/REPORT.md) passed for scene and texture cooks. Final source and package rehearsal stays with BuildPackaging. |
| [13. ShaderCompiler](../PortfolioScopeDecisions.md#shadercompiler) | CP-01, CP-02, CP-03, CP-04, CP-05, CP-06, CP-07, CP-08, CP-09, CP-10 | Selective publication and debug export delivered. Match the final products for Editor compile/reload, native source lookup and registered shader output. [Editor and host qualification](17_Application.md#source-enabled-and-shipping-hosts) · [Native diagnostics](03_Launcher.md#stage-2-qualify-retained-native-gpu-diagnostics) · [Renderer qualification](01_Renderer.md#product-qualification-stage) |
| [14. SceneCooker](../PortfolioScopeDecisions.md#scenecooker) | GF-13, GF-14, SC-01, SC-02, SC-03 | Single-source scene preparation and Ozz archives are delivered. CesiumMan playback, full-resolution switching and installed products remain. |
| [15. MeshCooker](../PortfolioScopeDecisions.md#meshcooker) | MC-01 | Retained cooking boundary. Exercise through the matching prepared-scene and bundle gates. |
| [16. MaterialCooker](../PortfolioScopeDecisions.md#materialcooker) | MA-01 | Retained material cooking boundary. Renderer owns raster/ray material and sampler parity. |
| [17. Application hosts](17_Application.md) | AP-01, AP-02, AP-04, AP-05, AP-06, AP-08, AP-09, AP-10, AP-11 | The fixed threaded path is in production. Host composition passed on the isolated Reference retirement candidate. Final-product qualification remains. [Host checks](../../../build/validation/portfolio-reduction/application-stage0-20261128/follow-up-20261206/REPORT.md) |
| [18. Shader assets and rendering data](../PortfolioScopeDecisions.md#shader-assets-and-rendering-data) | SH-01, SH-02, SH-03 | Candidate shader contracts closed. [Renderer qualification](01_Renderer.md#product-qualification-stage) owns the final registered products and native checks. |
| [19. Platform](#native-window-and-input-qualification) | PL-01, PL-02, PL-03, PL-04 | SDL3 source path delivered. Remaining native window and input checks follow the matching products. |
| [20. Third-party integration maintenance](20_ThirdParty.md) | TP-01, TP-02, TP-03, TP-04 | Patch and native ABI/deployment closure follows the final consumers and selected build. |
| [21. Documentation and ownership handover](21_Documentation.md) | DO-01, DO-02, DO-03 | Prune during each delivery change. The final source walkthrough and independent reader rehearsal remain. |

## Cross-module systems: one owner each

| Complete system / responsibility | Dominant stage | Other modules changed in that stage |
| --- | --- | --- |
| Reference Path Tracer retirement and adoption | [Renderer-owned retirement plan](ReferencePathTracerRetirement.md) | Application, Editor, ShaderAssets, ShaderCompiler, RHI and packaging |
| Retained native diagnostics after managed incident retirement | [Launcher 2](03_Launcher.md#stage-2-qualify-retained-native-gpu-diagnostics) | Application and CMake diagnostics, both RHI backends and matched ShaderCompiler exports |
| Skeletal qualification after morph retirement | [GameFramework Stage 1](05_GameFramework.md#stage-1-remove-morph-targets-throughout-the-pipeline) | Matching retained content and renderer outputs on both APIs |
| Conditional source clip and curve narrowing | [SourceImporters 2](07_SourceImporters.md#stage-2-narrow-qualified-clip-and-curve-inputs) | GameFramework verifies the retained CesiumMan clip against the frozen motion bounds. |
| Full-resolution Modern Sponza retirement | [GameFramework qualification](05_GameFramework.md#product-qualification-stage) | Showcase product and sources, AssetCooker, GameFramework level/loader, Editor saved identity |
| Retained Editor inspection qualification after diagnostic frontend removal | [Editor Stage 1 qualification](../../../build/validation/portfolio-editor-stage1-20261205/REPORT.md) | Application/Renderer diagnostic producers, Core/API/build dependencies |
| Maintainer object save and reviewer read-only persistence | [Editor qualification receipt](../../../build/validation/portfolio-reduction/editor-closeout-20261206/REPORT.md#stage-3-maintainer-persistence-and-reviewer-authoring) | GameFramework level writer/projection, cooked/source object identity and runtime capabilities |

## Suggested execution order

Take the first ready source change. Use focused local inputs such as Empty, CornellBox, CesiumMan or an existing small fixture. Complete independent work while another owner obtains assets, hardware or a trace session.

| Priority | Code stages | Source exit |
| --- | --- | --- |
| 1 | [Launcher 3](03_Launcher.md#stage-3-replace-buildstatus-bookkeeping-with-a-small-execution-flow) and [GameFramework 4](05_GameFramework.md#stage-4-close-reduced-runtime-path-and-explain-ownership) | Work through the measured [size plan](#remaining-reduction-work), taking independent slices first. Use the actual changed entry points with small local inputs. |
| 2 | [Reference retirement 0–1](ReferencePathTracerRetirement.md#stage-0--refresh-the-baseline-and-find-the-last-consumers), [Renderer 3–4 and cleanup](01_Renderer.md#stage-3-remove-automatic-mesh-batching-only-through-its-cost-gate), [Application cleanup](17_Application.md#cleanup-stage) | Reconcile the isolated retirement and simplify retained data, frame and host paths. Verify actual callers and contracts. Keep batching in the current production route while its gate is open. |
| 3 | [ThirdParty 1–2](20_ThirdParty.md#stage-1-retire-only-unused-enkits-extensions-after-consumers-vanish), [Documentation 2](21_Documentation.md#stage-2-handover-a-small-readable-architecture-and-reviewer-entry-path) | Close patch, staging and handover work. Take [SourceImporters 2](07_SourceImporters.md#stage-2-narrow-qualified-clip-and-curve-inputs) when its named inputs are ready. |

### Product qualification queue

| Owned work | Resume when |
| --- | --- |
| [Reference retirement qualification and adoption](ReferencePathTracerRetirement.md#stage-2--qualify-the-retained-real-time-path), [other Renderer qualification](01_Renderer.md#product-qualification-stage), [selected build timing and bundle](09_BuildPackaging.md#product-qualification-stage) | Rebased candidate and matching controls exist. A failed performance or correctness gate holds the corresponding adoption. |
| [CesiumMan playback and Modern Sponza switching](05_GameFramework.md#product-qualification-stage), [Shipping and Ozz attribution](09_BuildPackaging.md#product-qualification-stage) | The specific clip, scene or texture input is ready. Run available CesiumMan and small-scene cases independently. |
| [Runtime lifecycle](05_GameFramework.md#product-qualification-stage), [RHI retirement](06_RHI.md#product-qualification-stage), [Application hosts](17_Application.md#product-qualification-stage), [Native window and input](#native-window-and-input-qualification), [Launcher native diagnostics and frontend](03_Launcher.md#product-qualification-stage) | Matching affected products and the specific hardware, display, capture or fault environment required by that case are available. |
| [Dependencies](20_ThirdParty.md#product-qualification-stage), [reader handover](21_Documentation.md#product-qualification-stage) | Their adopted source or exact reviewed archive is ready. Close the [final gate](#final-reduced-engine-gate) at matching identities. |

## Stage protocol

### Accept the code

Implementation requests use these exits. Run a product qualification case when it is the requested task or required for the requested adoption. If a necessary local tool or input is unavailable, finish the source review, record the missing focused check and continue another ready code slice.

1. Open the owning module’s ready code stage. Inspect the full changelist, actual callers and target membership. Implement the smallest complete change through the producer, consumers and active registrations. Remove unused state, wrappers and branches. Keep the approved interfaces, concurrency, diagnostics and resource lifetime.
2. Check the changed functions and owners against [CodeStyle](../../CodeStyle.md). Run the affected build, configured check or cook and one focused real success/failure or lifetime control where relevant. Match the check to the changed contract. Use a representative local input. Record exact scope, diff and net size, passed checks, and any code blocker. A compile error or reproduced regression in the changed path holds that slice.
3. Close the code stage when its source and focused checks pass. Record whether the accepted code is in the changelist or an isolated candidate. Update its module plan and queue links in the same handoff. Carry applicable remaining product checks in the owning qualification stage. A module keeps a plan and a named stage as long as it owns code, a conditional cut, or product evidence still to collect.

### Qualify and adopt

- Use the exact input required for each case. Record one entry for a blocked case with the missing prerequisite, current evidence and next action. Reuse earlier runs where relevant inputs still match. Skip repeated runs while the prerequisite is unavailable and continue the code queue.
- CesiumMan precision and playback gate the conditional clip and curve cuts. Full-resolution comparisons use the Modern Sponza base scene. Present timing, physical DPI, disk-full, clean-machine and package checks stay with the relevant product stage. Preserve frozen thresholds, profiles, native diagnostics and rights requirements.
- When a cut has an explicit adoption gate, keep the working production route active until it passes. Code acceptance of an isolated candidate is a valid stage exit. Never use that exit to mark runtime or release evidence passed. If qualification finds a reproducible defect, add the small repair to its source owner’s stage and rerun the affected case.
- Prune completed instructions and links when each exit is verified. For a partially delivered slice, keep the unmet action and its owner. Keep receipts at the tested identity, including affected file hashes or a bound build and product identity.

## Complete delivery, clean breaks and function responsibility

Assume the user freshly syncs the depot and builds and cooks from that source. Each code stage removes obsolete Sparkle-owned versioning in its affected chain. The cleanup stage covers the module in bounded slices and follows the real producers and consumers across module boundaries. Remove format and ABI version tracking, compatibility readers, migration paths, version-based dispatch, and generation counters, epochs, revisions, content fingerprints and histories used to track changes. Update producers and consumers together and regenerate disposable outputs from the current contract. Keep the remaining source work in the owning cleanup stage.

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

For every removal, walk **incoming callers/producers and outgoing dependencies**, then repeat after each retirement. Classify each discovered node as **retired**, **retained with a named live consumer**, or **unresolved**. Unresolved exclusive source dependencies keep the code exit open. Full prepared, native and packaged products have separate qualification exits. A helper used only by another removed helper is still part of the same cut. Do not stop when the visible feature or its top-level source directory disappears.

The closure manifest must cover these surfaces where applicable:

- Public/private types, functions, exports, forwarding adapters, enums/flags, callbacks/registries, fields, duplicated derived state, task/queue messages, caches, locks and lifetime/error paths.
- Host/UI/CLI commands, option aliases/defaults/persistence, menus/icons/status/preview/history models and generated metadata/facts.
- Imported/cooked/runtime/shader schemas, layout/reflection, indices/resources, registrations/includes/source maps, dependency pins and validators. Regenerate disposable outputs in place and verify that the current reader rejects retired layouts.
- CMake source/target/link edges (including private transitive and LINK_ONLY), includes/definitions/options, discovery/acquisition, patch/binding/source-admission identities, SDK runtime/plugin files, deployment/package inventories and only their now-unneeded notice/attribution writers.
- Selected content/recipes and every constituent source dependency, active cooked/cache/package products, scripts/automation/test/validation callers and live documentation commands/promises.

For a library/SDK, track source use, generated registrations, target closure and dynamically staged/plugin/runtime consumers. Zero text matches alone do not prove absence. Delete the recipe/target/acquisition/deployment only after the last real retained consumer vanishes; otherwise narrow it to required components (for example, disable upstream Assimp PLY while keeping FBX). Native sources, compiled third-party objects, runtime package bytes and raw content bytes are separate footprint measures. Retain required licenses; archived role/research references are not executable retired systems.

Remove stale products only from the controlled active output/layout selected by that owner, then recook/rebuild/repackage and verify the narrowed inventory. Do not purge historical validation snapshots, rehearsal archives, arbitrary downloads/captures or admitted source caches to make the footprint look smaller. A historical name is not a live consumer or an authorization for disk deletion. Code acceptance checks active source inputs, owning build membership and representative outputs. Final product acceptance checks regenerated and installed outputs for the same cut. Deleting ignored local copies, caches or snapshots and reclaiming their disk space are optional unless explicitly requested as deliverables.

Keep a closure receipt tied to the checked source. Include the final consumer, target and runtime inventory, rejection of retired entry routes and output contracts, checks for retained consumers, and net source, API, state, dependency and compiled-payload counts including replacements. Update after deletion until no newly orphaned owned node remains. This is a scoped implementation receipt using actual owners/tools, not a new permanent source-text policy engine or generic dependency framework. Keep CodeStyle SRP/orchestration and parallel lifetime checks in the same closure review.

Additional closure checks include CleanScope planners, executors and UI mappings under LA-09/10, GameFramework's Ozz offline link under GF-13, incident inspector script chains under LA-15/AP-07, validation and report consumers, retained SPIRV-Tools debug runtime and batch-wrapper documentation callers. Refresh the unique measurement before updating the original gross line pool. Preserve dependencies with live consumers.

## Conditional cuts and recording gaps

IM-08/IM-09/SC-03 keep their motion and interpolation gates. GF-13 moved Ozz preparation into the cooker and retains native playback qualification. Preserve current working support while equivalence is unverified. Use the delivered prepared-scene path for the outstanding package, GPU and animation checks. RE-07 needs equivalent-workload performance/memory bounds. Native GPU diagnostics require usable data from the final build and shader identity.

Five worksheet cells remain unanswered: **BU-05, BU-06, DO-01, DO-02, DO-03**. No new deletion or release prerequisite is inferred from them. Preserve current prepared-product import until BU-05 is explicitly decided; preserve local style tools as required by your earlier instructions/Engineering while BU-06's worksheet cell is blank. Do not make three case studies or future neural features a new prerequisite. Existing Engineering rules already require pruning completed implementation stages; DO-03's final worksheet-retention choice is not needed to begin approved removals. These recording gaps do not block independent authorized work.

Completed scene, KTX, PLY and embedded FBX texture cuts and the task-runtime and SDL3 replacements keep their remaining product qualification with the owning plans. After a partial delivery, retain only the unmet cleanup or qualification work in the owning stage.

## Final reduced-engine gate

Close the portfolio when the following observations attach to the same adopted source and products. Reuse earlier observations when the responsible owner confirms their inputs and measured behavior still apply.

1. **Accepted scope in source and active outputs.** Finish approved unconditional retirements, verify the last consumers, and close each conditional decision against its recorded gate. Resolve any unmet retained promise through the scope decision before declaring completion. Repeat the inventory and account for replacement, moved code and retained responsibilities. Reconcile the measured support-code gap and the [size work](#remaining-reduction-work) before ownership handover.
2. **Maintainer workflow.** Use the selected Rider/CMake route to sync, configure, build, cook, run, debug and clean from source. Observe cold, no-op and one-file costs, independent work overlap, failure/cancellation and accepted-output preservation. Keep these results with the build and tool owners.
3. **Runtime evidence.** Exercise the ten intended scenes and Editor/Game on both APIs, including CesiumMan motion, both GBuffer routes, image and frame-cost bounds, approved editing/save/reset, and queue/fence retirement. Open usable native fault dumps with matching executable, symbols, shaders, source and SDK.
4. **Reviewer delivery.** Use the exact reviewed archive on a disconnected clean Windows machine without development inputs. Verify agreed files, startup, controls, reset, failure reporting and timings. Keep build/cook reproduction separate. Resolve rights, notices, signing and matching-source identity before public delivery.
5. **Ownership handover.** Follow the surviving source from launch to pixel and from import to the cooked output. Explain data, thread ownership, math/units and lifetime, and make one small change through the real debugger/build. Update the walkthrough and prune each closed stage.

## Release measurement and open qualification

These existing product requirements and observations are relocated from the high-level guides, not new release prerequisites or proof of completion. Preserve the limits in Roadmap and qualify the final affected identities. Earlier delivery receipts retain their original limits; module plans own the corresponding outstanding checks.

### Benchmark and frame protocol

The first benchmark system is the Ryzen 9 8940HX / GeForce RTX 5070 Ti Laptop machine with about 64 GiB RAM, 12 GiB GPU memory and NVMe storage. Record its actual OS, driver and build with every result.

Use ShippingGame at 1920x1080 with the declared native real-time Lit or DLSS Quality/Ray Reconstruction configuration, SDR output and the retired lens effects absent. Disable VSync and validation for measurement. After settling, warm up for at least 300 frames, then measure at least 300 valid frames. Repeat three times per scene and backend.

Presented, CPU and GPU 95th-percentile frame times must each be at most 33.33 ms. Report tails, exclusions, load time, memory and thermal behavior. Generated frames, dynamic quality, silent fallback or changing quality after measurement cannot satisfy the target.

### Supplied starting configuration

Target D3D12, real-time Lit, VSync On, automatic histogram exposure, ACES approximation, SDR and neutral grading. The display path uses one SDR format. VSync off is a benchmark setting. Retain both GBuffer algorithms and existing subsurface shading within that frame.

### Existing product blockers

Scene exports and unsigned archives support internal testing before publication approval. The recovered ten-scene archive at base `973ffd4e6` passed staging and inventory verification with the complete reviewed cook. Verify the final candidate's interruption and recovery, images, performance, source reproduction and clean-machine behavior in [BuildPackaging Stage 4](09_BuildPackaging.md#stage-4-close-the-inspection-bundle-and-maintainer-iteration-loop). RELAX and later renderer extensions stay outside the release gate.

Keep product blockers open through final qualification: raster/ray material parity for UV transforms, address modes and occlusion strength; the unresolved Vulkan swapchain allocation failure; and full image/package/reproduction checks on both APIs. Isolated cooker or sampling results do not close those gates. See the retained [texture-cooking boundary](../PortfolioScopeDecisions.md#texturecooker).

### Native window and input qualification

The matching DevelopmentEditor exercised single-monitor chrome and focus release at 150% and 200% on D3D12 and Vulkan. The staged SDL3 DLL round-tripped Unicode with Win32. Both APIs settled capture and queues and released the native surface before destroying the SDL window in the bound RHI candidate. [Platform source closeout](../../../build/validation/portfolio-platform-stage0-20261128/closeout/REPORT.md) · [Editor high-DPI evidence](../../../build/validation/portfolio-reduction/editor-closeout-20261206/REPORT.md#stage-4-native-frontend) · [Qualification receipt](../../../build/validation/portfolio-reduction/platform-qualification-20261206/REPORT.md)

Verify mixed-monitor DPI and viewport alignment, physical slow and fast pointer crossing, alternate layouts, IME composition and clipboard shortcuts through Editor. Repeat the affected host input and surface-retirement checks against the adopted host, frame and build identities. [Frozen window and input limits](../../../build/validation/window-input/stage-1-20261122/PROTOCOL.md) · [AP-11 host qualification](17_Application.md#ap-11-threaded-host-qualification) · [RHI qualification](06_RHI.md#product-qualification-stage)

Repair any reproduced Platform defect in the SDL window/input owner. Keep separate game and render owners, live pointer and focus cancellation, and surface-before-window destruction. Compile affected callers and exercise the behavior in a representative local window.

The profile, image, startup, frame and memory measurements and relocated clean-machine package checks retain their product gates. The combined Vulkan run with an active RenderDoc replay recorded device loss. Replay GUI loading and cleanup also remain open. [Window and input delivery evidence](../../../build/validation/window-input/delivery-20261122/REPORT.md)

## Local evidence

The 25 November records in `build/validation/portfolio-module-plans-20261125/` preserve the original 194 decision assignments and 66 approved cut IDs. The 6 December measurements and checks live in `build/validation/portfolio-scope-refresh-20261206/`. Source and documentation checks establish the measured state. The linked owner receipts cover the executed build, cook, GUI, GPU and package observations at their recorded identities.
