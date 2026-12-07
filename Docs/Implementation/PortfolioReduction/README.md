# Portfolio reduction

[Scope decisions](../PortfolioScopeDecisions.md) · [Goals](../../Goals.md) · [Engineering](../../Engineering.md) · [References](../../References.md) · [Roadmap](../../Roadmap.md)

Deliver a smaller graphics portfolio that one maintainer can build, debug and explain. The reviewer opens the prepared Launcher, explores the ten Showcase scenes in Editor or Game, and inspects matching source. The scope record owns all 194 decisions and their IDs. This queue owns unfinished implementation, adoption and final qualification.

## What still hasn't landed

The inventory has **69,322 support-code lines** after BU-05 and installed-world publication. The existing 20% target is **67,682**, leaving **1,640** to remove.

| Work item and prompt | Current state | Measured potential |
| --- | --- | ---: |
| [Sole Clang/Ninja DLL route](RemainingImplementation.md#sole-clang-and-ninja-dll-route) | Rider source route integrated. Isolated Launcher, DevelopmentEditor and DevelopmentGame builds and native startup breakpoints passed. Native Clean passed its fixture. Matched timing and Rider IDE replay from fresh build trees remain open. [Route validation](../../../build/validation/portfolio-reduction/rider-route-20261207/REPORT.md) · [Isolated build receipt](../../../build/bp7/e/REPORT.md) | 581 code/script, **562 support** in the accepted patch |
| [Reference Path Tracer retirement](ReferencePathTracerRetirement.md#stage-2--qualify-the-retained-real-time-path) | Isolated candidate includes the private viewport product cleanup. Fresh builds and the matched image, lifetime and cost gates remain. | 3,212 code/script, **1,587 support**, 1,050 shader |
| [Automatic batching](RemainingImplementation.md#automatic-mesh-batching) | Rebased in isolation. Packet controls pass and Modern Sponza inputs are frozen. Full native build, paired images and cost gates remain. | 118 Renderer-owned lines |
| [enkiTS patch adoption](RemainingImplementation.md#enkits-patch-adoption) | Candidate carrier, DLL ABI, settlement and rebuilt cook tools passed. Showcase rebuild blocked by disk space. [Receipt](../../../build/validation/tp03-adoption-20261206/REPORT.md) | 64 maintained patch lines |
| [Launcher operation results](RemainingImplementation.md#launcher-operation-results) | Rebased on the isolated sole route. GUI/CLI stale-product recovery, settlement, overlap, Activity and keyboard checks passed. The damaged Launcher files were recovered. GUI and CLI replay on the selected route remains open. [Acceptance](../../../build/validation/portfolio-reduction/launcher-operation-results/selected-route/REPORT.md) | 99 support lines |

The build and Reference diffs touch disjoint paths. At their measured sizes together they remove **3,793 code/script lines**, including **2,149 support lines**, and **1,050 shader lines**. The resulting projection is **134,449 code/script lines** and **67,173 support lines**, 509 below the target. Credits require adopted diffs with the active products refreshed. Conditional cuts and optional work carry zero credit in the projection.

Core and ShaderCompiler publication, reduced scene loading, Knight and its FBX skeletal conversion, PLY/KTX, morphs, PTLAS/NVAPI and the Editor inspection cuts are in the live count. Their remaining runtime and package checks follow the retained owners below.

Installed-world publication removes seven code lines, including two support lines. The current DevelopmentEditor suite passed the owner and staged product replays on D3D12 and Vulkan, including destruction of the two tracked mesh buffers after the last-use token completed. [Acceptance checklist](../../../build/validation/portfolio-reduction/installed-world-20261206/ACCEPTANCE.md)

## Suggested execution order

1. Run eligible timing cells for the [integrated build route](RemainingImplementation.md#sole-clang-and-ninja-dll-route). In parallel where inputs and hardware allow, close the [Reference native gates](ReferencePathTracerRetirement.md#stage-2--qualify-the-retained-real-time-path). Keep timing runs isolated from unrelated workloads.
2. Adopt each candidate after its own gate. Refresh the support gap against the resulting live tree. Rebase and qualify the [Launcher slice](RemainingImplementation.md#launcher-operation-results) on the selected build route.
3. Progress the conditional work when its specific inputs are available. Close the [product queue](#product-qualification-queue) and [handover](21_Documentation.md#stage-2-handover-a-small-readable-architecture-and-reviewer-entry-path) against the final source and archive. Use the existing size target and the ability to trace launch to pixel, import to cooked output and world switch to GPU retirement as the stopping criteria for this pass.

## Footprint and size targets

Source snapshot at **e8f8a4992** plus the 165-line BU-05 removal and seven-line installed-world reduction, measured against the [25 November inventory rule](../PortfolioScopeDecisions.md#where-the-code-footprint-actually-is). Counts are physical lines, including comments and blanks.

| Measure | 25 November | Live | Reduction |
| --- | ---: | ---: | ---: |
| First-party code and scripts | 159,223 | 138,242 | 20,981 |
| Support code and scripts outside Renderer/RHI | 84,603 | 69,322 | 15,281 |
| Shader source | 7,544 | 6,947 | 597 |
| Maintained patch diff lines | 1,071 | 1,071 | 0 |

The module review ceilings for this snapshot point first to Launcher at **14,930 / 14,000** and then GameFramework at **10,227 / 10,000**. ShaderCompiler is **6,784 / 6,500**, Core **6,379 / 6,300**, and Editor **8,957 / 9,500**. Treat these as review pointers. Size the actual changes through their callers.

## Authority and retained behavior

- Keep one real-time lighting path, both GBuffer routes and graphics APIs, the owned Renderer/RHI/frame graph, ReSTIR indirect, TLAS refit, DLSS SR/RR, subsurface and ordinary viewport BMP capture. Retain the native tools, markers, DRED, Vulkan checkpoints, Aftermath and matched shader/debug identities used to inspect it.
- Preserve separate game and render threads, bounded parallel preparation and recording, typed data-oriented storage, UI/Editor affinity, immutable publication, multiple GPU queues and fence-governed retirement. Retain in-process scene switching, authored instance groups, material variants and CesiumMan animation.
- Maintain Launcher GUI/CLI iteration, actual artifact readiness, path overrides and independent operations. Keep reviewer Quick Start offline and separate from maintainer preparation. Use direct Qt, compiler, CMake and native integration facilities where they remove duplicate Sparkle policy. [Engineering boundaries](../../Engineering.md#module-boundaries) · [Integration precedents](../../References.md#integration-precedents)

## Module ownership and delivery

The [scope record](../PortfolioScopeDecisions.md) retains the full owner and decision map. Keep each complete pending cut at one dominant owner.

| Owner | Active delivery ownership |
| --- | --- |
| **Renderer** | RE-04/AP-03 Reference retirement across Application, Editor, Core, shaders, build and package. RE-07 batching. RHI owns native queue/device lifetime verification. |
| **Build and Packaging** | LA-04/17/18 and BU-01/02/03 selected build route. Own the maintainer build rehearsal and final reviewer bundle with the Showcase catalog and actual staged artifacts. |
| **Launcher** | LA-03/19/20/21/23/24/25 retained operations and readiness. LA-14/AP-05/RH-09 native diagnostic workflow qualification with RHI, Application and ShaderCompiler. |
| **GameFramework and SourceImporters** | GameFramework owns load/edit/publication and retired-world lifetime. SourceImporters owns IM-08/09 with SceneCooker SC-03 and GameFramework playback. Retained scene cooks, asset publication and animation attach to these consumers and the selected bundle. |
| **ThirdParty** | TP-03 patch adoption, TP-01/02/04 final dependency, notice and tool identity. Keep TP-05 source retirement credited once with RHI. |
| **Documentation** | DO-01/02/03 scope record, current owner links and final walkthrough. [Handover](21_Documentation.md) |

### Product qualification queue

| Retained workflow | Remaining proof |
| --- | --- |
| **Build and Packaging, Launcher, Showcase** | Selected Rider/Launcher build/cook/clean and interruption recovery. Final ten-scene offline bundle, relocation, standard-user clean machine, dependency/notice rights and matching source. [Prior archive rehearsal](../../../build/validation/portfolio-reduction/buildpackaging-stage4/973ffd4/REPORT.md) · [Showcase](../../../Projects/Showcase/README.md) |
| **Renderer, RHI, Application, ShaderCompiler** | Both APIs, real-time images/cost, material parity, shutdown and queue retirement, shader compile/reload, native fault output and debugger correlation. Use matched executable, SDK, symbols and cooked shader identities. [Reference comparison gates](ReferencePathTracerRetirement.md#stage-2--qualify-the-retained-real-time-path) · [Diagnostic export evidence](../../../build/validation/portfolio-reduction/shadercompiler-stage-3/REPORT.md) |
| **Editor, GameFramework and Platform** | Final inspection, authoring save and reviewer reset, selected scene switching, CesiumMan motion, immutable readers, and native input/DPI. [Editor evidence](../../../build/validation/portfolio-reduction/editor-closeout-20261206/REPORT.md) · [Window and input qualification](#native-window-and-input-qualification) |
| **ThirdParty and Documentation** | Final dependency/notice inventory and adopter receipts. Exact reviewer archive walkthrough and maintainer source handover. [Handover](21_Documentation.md#product-qualification-stage) |

## Stage protocol

### Accept the code

Implementation requests use these exits. Run a product qualification case when it is the requested task or required for the requested adoption. If a necessary local tool or input is unavailable, finish the source review, record the missing focused check and continue another ready code slice.

1. Open the owning module’s ready code stage. Inspect the full changelist, actual callers and target membership. Implement the smallest complete change through the producer, consumers and active registrations. Remove unused state, wrappers and branches. Keep the approved interfaces, concurrency, diagnostics and resource lifetime.
2. Check the changed functions and owners against [CodeStyle](../../CodeStyle.md). Run the affected build, configured check or cook and one focused real success/failure or lifetime control where relevant. Match the check to the changed contract. Use a representative local input. Record exact scope, diff and net size, passed checks, and any code blocker. A compile error or reproduced regression in the changed path holds that slice.
3. Close the code stage when its source and focused checks pass. Record whether the accepted code is in the changelist or an isolated candidate. Carry open product checks in the owning stage. Before handoff, update the queue row and its next executable prompt, including passed and unavailable checks and what changed inputs would invalidate.

### Qualify and adopt

- Use the exact input required for each case. Record one entry for a blocked case with the missing prerequisite, current evidence and next action. Reuse earlier runs where relevant inputs still match. Skip repeated runs while the prerequisite is unavailable and continue the code queue.
- CesiumMan precision and playback gate the conditional clip and curve cuts. Freeze the current prepared Modern Sponza base and Curtains inputs for affected comparisons. Present timing, physical DPI, disk-full, clean-machine and package checks stay with the relevant product stage. Preserve frozen thresholds, profiles, native diagnostics and rights requirements.
- When a cut has an explicit adoption gate, keep the working production route active until it passes. Code acceptance of an isolated candidate is a valid stage exit. Never use that exit to mark runtime or release evidence passed. If qualification finds a reproducible defect, add the small repair to its source owner’s stage and rerun the affected case.
- Prune completed instructions and links when each exit is verified. For a partially delivered slice, keep the unmet action and its owner. Keep receipts at the tested identity, including affected file hashes or a bound build and product identity.

### Credit net footprint after adoption

1. Freeze a before and after inventory on the same live base with unrelated edits present on both sides. Use tracked and non-ignored untracked regular files from `git ls-files --cached --others --exclude-standard -z`, deduplicate paths, and count physical lines with byte `splitlines()`. Include `.cpp`, `.h`, `.cmake`, `.ps1`, `.py`, `.bat`, `.cmd`, `.yml` and `CMakeLists.txt`, excluding the vendored `ThirdParty/D3DX12/Include/d3dx12.h`. Support excludes paths under `Engine/Renderer/` and `Engine/RHI/`. Count `.hlsl`/`.hlsli` under `Engine/Assets/Shaders/` and maintained `.patch` lines under `ThirdParty/` as their own totals.
2. Record removed lines, replacements and new caller/build lines, and moved lines across all owners. Cross-check the inventory delta against the scoped diff with `git diff --numstat` for the two inputs. A moved responsibility contributes zero overall savings. If it crosses the support boundary, report the transfer explicitly and keep it out of the reduction credit. Record public APIs, mutable stores, switches or target edges retired. Track staged and cooked bytes separately.
3. Attach the adopted revision or per-file hashes, the scoped diff and the affected product identities to the receipt. Post the actual net code/script, support, shader and patch deltas and the revised live gap in this index. Credit each cross-module cut once. When a rebase erodes projected savings, show the variance and size the next approved slice against the revised shortfall. Close the size target only at **67,682 support lines or fewer** in the submission inventory.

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

Removing a capability changes the assumptions of its callers and its former shared infrastructure. A stage is complete only when the surviving system uses that smaller scope directly. Deleting implementations while retaining an obsolete general protocol, mode selector or intermediate model is incomplete. Use the owning prompt for the concrete target and checks.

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

When a stage delegates mechanics to an existing library or tool, use the relevant entry point in [References](../../References.md) and verify the corresponding Sparkle owner and data flow. Apply the local [function responsibility rule](../../CodeStyle.md#function-responsibility-and-orchestration) and [file placement rule](../../Engineering.md#file-placement).

- Read the affected entry point with its callers. The workflow tells the reader what happens next through intent-based functions and explicit inputs and results. I/O, native calls, data transformations and UI mechanics stay in the operations that own them.
- Give each function one reason to change. Shorten long functions when they mix workflow decisions with mechanics or carry independent invariants. A file groups one cohesive capability, invariant or lifetime. Move out unrelated responsibilities and keep cohesive state together. Remove forwarding-only helpers, speculative layers and duplicate policy or state.
- Accept the local shape through the actual caller, the changed source and the relevant behavior checks. Plan-only stages review the proposed boundaries. Qualification-only stages verify the delivered design. Keep upstream features outside scope unless the local stage already requires them.

Use these checks in the current change. Skip unavailable reference retrieval or qualification work that affects only one cut and continue independent delivery.

## Transitive retirement closure: repeat to a fixed point

The [scope decisions](../PortfolioScopeDecisions.md) record the original cut and affected responsibilities. Start from the approved decision and the [current owner](#module-ownership-and-delivery). Refresh the actual retirement closure for the current candidate before adopting it.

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

For active cuts, trace settings through the Renderer and Editor, shared shader and diagnostic runtime through its existing staging owners, and replaced build choices through both standalone and suite entry points. Preserve dependencies with live consumers.

## Conditional cuts and recording gaps

IM-08/IM-09/SC-03 qualified CesiumMan’s retained clip with the SceneCooker Ozz archive and threaded DevelopmentEditor Game on both APIs. The selected product queue owns the clean build, recook and package replay. [CesiumMan preservation receipt](../../../build/validation/portfolio-reduction/cesiumman-narrowing-1206/REPORT.md) RE-07 needs equivalent-workload performance/memory bounds. Native GPU diagnostics require usable data from the final build and shader identity.

Four worksheet cells remain unanswered (**BU-06, DO-01, DO-02, DO-03**). Preserve local style tools as required by Engineering while BU-06's worksheet cell is blank. Prune completed implementation stages under the existing Engineering rules while DO-03's final worksheet-retention choice remains open.

Completed source cuts retain their applicable runtime and bundle checks in the [product queue](#product-qualification-queue). After a partial delivery, retain the unmet cleanup or qualification work with its owner.

## Final reduced-engine gate

Close the portfolio when the following observations attach to the same adopted source and products. Reuse earlier observations when the responsible owner confirms their inputs and measured behavior still apply.

1. **Accepted scope in source and active outputs.** Finish approved unconditional retirements, verify the last consumers, and close each conditional decision against its recorded gate. Resolve any unmet retained promise through the scope decision before declaring completion. Repeat the inventory and account for replacement, moved code and retained responsibilities. Reconcile the measured support-code gap and the [size work](#what-still-hasnt-landed) before ownership handover.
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

Scene exports and unsigned archives support internal testing before publication approval. The recovered ten-scene archive at base `973ffd4e6` passed staging and inventory verification with the complete reviewed cook. Verify the final candidate's interruption and recovery, images, performance, source reproduction and clean-machine behavior through the [product queue](#product-qualification-queue). RELAX and later renderer extensions stay outside the release gate.

Keep product blockers open through final qualification: raster/ray material parity for UV transforms, address modes and occlusion strength; the unresolved Vulkan swapchain allocation failure; and full image/package/reproduction checks on both APIs. Isolated cooker or sampling results do not close those gates. See the retained [texture-cooking boundary](../PortfolioScopeDecisions.md#texturecooker).

### Native window and input qualification

The matching DevelopmentEditor exercised single-monitor chrome and focus release at 150% and 200% on D3D12 and Vulkan. The staged SDL3 DLL round-tripped Unicode with Win32. Both APIs settled capture and queues and released the native surface before destroying the SDL window in the bound RHI candidate. [Platform source closeout](../../../build/validation/portfolio-platform-stage0-20261128/closeout/REPORT.md) · [Editor high-DPI evidence](../../../build/validation/portfolio-reduction/editor-closeout-20261206/REPORT.md#stage-4-native-frontend) · [Qualification receipt](../../../build/validation/portfolio-reduction/platform-qualification-20261206/REPORT.md)

Verify mixed-monitor DPI and viewport alignment, physical slow and fast pointer crossing, alternate layouts, IME composition and clipboard shortcuts through Editor. Repeat the affected host input and surface-retirement checks against the adopted host, frame and build identities. [Frozen window and input limits](../../../build/validation/window-input/stage-1-20261122/PROTOCOL.md) · [Host and RHI verification](#product-qualification-queue)

Repair any reproduced Platform defect in the SDL window/input owner. Keep separate game and render owners, live pointer and focus cancellation, and surface-before-window destruction. Compile affected callers and exercise the behavior in a representative local window.

The profile, image, startup, frame and memory measurements and relocated clean-machine package checks retain their product gates. The combined Vulkan run with an active RenderDoc replay recorded device loss. Replay GUI loading and cleanup also remain open. [Window and input delivery evidence](../../../build/validation/window-input/delivery-20261122/REPORT.md)

## Local evidence

The 25 November records in `build/validation/portfolio-module-plans-20261125/` preserve the original 194 decision assignments and 66 approved cut IDs. The 6 December measurements and checks live in `build/validation/portfolio-scope-refresh-20261206/`. Source and documentation checks establish the measured state. The linked owner receipts cover the executed build, cook, GUI, GPU and package observations at their recorded identities.
