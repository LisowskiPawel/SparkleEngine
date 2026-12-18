# SparkleEngine module scope decisions

[Goals](../Goals.md) | [References](../References.md) | [Roadmap](../Roadmap.md) | [Renderer-first reduction](#renderer-first-reduction)

**Decision record.** The November review established the original module scope. The 18 December direction below supersedes the earlier Launcher build/cook decisions and ranks the remaining support-code reductions. The module sections retain historical footprints and delivery evidence.

**Selected scope, Option C:** a reduced engine suite with distinct Launcher, Editor and Game and one real-time lighting path. The maintainer builds and prepares content. Reviewers launch the prepared portfolio and can inspect the matching source.

**Delivery review, 8 December 2026.** The source tree has retired the Reference Path Tracer. Automatic mesh batching remains enabled. Final product qualification remains open. See the [runtime requirements](../Roadmap.md#runtime-requirements).

**🟢 Keep** means retain the capability, understand its full data flow and lifetime, and refine or reimplement it to the required standard. **⚫ Remove** means retire the capability and its otherwise unused callers, state, settings, build membership, scripts, dependencies and documentation. An undecided item stays undecided. The current recommendations below reflect this audience split; your recorded answers remain authoritative and are not changed by an editorial update.

A `-` in `Your answer` means no decision has been recorded. You can answer a section at a time, using the item IDs. An asterisk on a suggestion means another decision or content requirement must be resolved first. When options compete, **Current recommendation names the preferred survivor/replacement beside the 🟢/⚫ marker**. Keeping both is stated explicitly when both serve the chosen scope; a conditional preference does not claim its replacement is proven. Coupled choices are listed near the end.

The decision records include retained capabilities and delivered cuts. The four unanswered cells are BU-06, DO-01, DO-02 and DO-03. Stable IDs and user answers are preserved.

Correctness, safe lifetime, useful errors and protection of accepted outputs remain requirements of every retained workflow. They are not optional features in this checklist. Existing working code also needs your review and understanding; a 🟢 is not approval of its current architecture.

**Single-project assumption for every decision:** Showcase is the only supported user project. Remove unnecessary multi-project discovery, selection and ALL-project orchestration across Launcher, Core/product paths, import/cook tools, CMake. Preserve one correct product/layout authority, selected-scene workflows and their parallel execution. Engine/shared shader domains and standalone Launcher remain valid internal build/data boundaries.

## Renderer-first reduction

Put the next feature and measurement work in Renderer, RHI and the shaders they own. The portfolio should support a source-to-pixel walkthrough and a measured frame on both D3D12 and Vulkan. Keep a single Showcase, the selected scenes, native GPU diagnostics and a useful Editor/Game walkthrough. Give each surviving support capability a concrete reviewer action, maintainer command or renderer dependency. Use direct typed calls and existing library mechanisms, with one owner for each state and lifetime. [Career study](../Studies/CareerAndPortfolio.md#persona-and-portfolio) | [Goals](../Goals.md#product-scope) | [Roadmap](../Roadmap.md#supporting-system-simplification) | [Code style](../CodeStyle.md#function-responsibility-and-orchestration) | [Engineering](../Engineering.md#execution-ownership) | [References](../References.md#integration-precedents)

### Reduction order

| Order | Cut and surviving path | Current review scope |
| --- | --- | --- |
| 1 | **Launcher build orchestration retired.** Rider CMake owns configure and build. Ninja owns incremental scheduling. The dependency batch runs all pinned recipes with bounded workers and the shared source-cache lease. [Rider presets](../../CMakePresets.json), [SyncThirdParty.bat](../../SyncThirdParty.bat) | 31 files / 2,212 maintained lines reviewed |
| 2 | **Launcher cook orchestration retired.** The Showcase batch runs the existing three cook commands. Editor invokes the matching ShaderCompiler and reloads after success. [Showcase content cook](../../Projects/Showcase/CookContent.bat), [Editor caller](../../Projects/Showcase/Private/EditorMain.cpp) | 18 files / 882 maintained lines reviewed |
| 3 | **Launcher is a single Quick Start page.** The catalog and staged artifacts determine launch readiness. Scene acquisition, launch settings and Activity remain on the page. The maintainer runs a batch for scoped cleanup. [Clean.bat](../../Clean.bat) | 41 files / 4,304 maintained lines reviewed |
| 4 | **Evaluate a smaller Editor authoring surface.** Preserve object inspection, scene switching, navigation, render settings, debug views, representative transient adjustments and reset/reload. Replay the interview and maintainer authoring workflows before selecting removal of persistent scene saving, transaction history or their exclusive producers. ED-08/09/21/22 remain recorded pending that check. | 24 files / 1,416 maintained lines |
| 5 | **Reduce copied world/host state.** Trace game-owned writes, immutable render snapshot publication and retirement. Remove duplicate projections or full copies where their consumers can read the existing narrow views. Keep typed data-oriented ECS, separate game/render threads, bounded parallel tasks and frame lead, previous-frame geometry, published identity, per-worker recording and multi-queue GPU lifetimes. | 57 files / 2,361 maintained lines |
| 6 | **Prune content and tool branches by last consumer.** Trace the retained catalog from input through cooked admission. Retire only unused options, format branches and duplicate path policy. Keep FBX/Assimp for Bistro, retained glTF, Ozz skeletal motion, matched shader artifacts, parallel cooking and checked publication. The selected scene set remains the input to this pass. | 186 files / 8,868 maintained lines |

The Desktop snapshot at `674a59eaf` counts nonblank physical lines in maintained files. The review scopes overlap. Launcher went from 11,813 lines across 166 files to 8,576 across 126 in the build and cook cut. The one-page pass also moves maintenance to scripts. Measure its net change from the live worktree, including the scripts, recipes and shared path code. Quick Start keeps its hero artwork. Runtime staging retires 22 unused images.

### Placement follow-up after the Launcher reduction

Source reviewed at `3b6464711`. Continue implementation from the surviving owners below. Keep runtime checks open until
exercised.

| Area                          | Recommendation and acceptance                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                              |
|-------------------------------|--------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------|
| Renderer frame graph          | Move `SetupShaderParameters` from `Passes/Core/ShaderPass.h` to the graph builder’s existing resource-declaration surface. Give the graph builder and pass execution a narrow shared declaration for `ComputeDispatchDesc` and `RayTracingDispatchDimensions`. Remove the broad shader-pass include from `FrameGraph.h` and `FrameGraphBuilder.h`. Keep binding and dispatch implementation with the passes. Build the renderer and check resource declarations for compute, raster and ray-tracing passes. [Frame graph](../../Engine/Renderer/Private/FrameGraph/FrameGraph.h) · [Builder](../../Engine/Renderer/Private/FrameGraph/Builder/FrameGraphBuilder.h) · [Shader pass](../../Engine/Renderer/Private/Passes/Core/ShaderPass.h) |
| Core and Showcase paths       | The three-root Core initializer and ToolSupport’s Showcase path setup deliver the proposed product-layout move. Carry forward only the integration checks for product startup, the tool overrides and Rider and canonical output roots. [Core initializer](../../Engine/Core/Private/Paths/FileSystemPaths.cpp) · [ToolSupport](../../Tools/Support/ToolSupport/Private/ToolOutputPaths.cpp) · [Showcase Editor](../../Projects/Showcase/Private/EditorMain.cpp)                                                                                                                                                                                                                                                                           |
| Launcher and maintainer tools | Launcher checks cooked readiness under `Levels`. Build profiles belong to `Workspace`, while Rider CMake and the submitted scripts own build, cook, sync and cleanup. Validate the Quick Start launch and missing-artifact behavior, then exercise script failures and both output layouts. [Cooked readiness](../../Tools/Launcher/SparkleLauncher/Private/Levels/CookedContentReadiness.cpp) · [Build profiles](../../Tools/Launcher/SparkleLauncher/Private/Workspace/BuildProfileCatalog.cpp) · [Content cook](../../Projects/Showcase/CookContent.bat) · [Cleanup](../../Clean.bat)                                                                                                                                                   |

### Reviewer delivery and maintainer preparation

- **Reviewer.** Start the delivered Launcher executable with its runtime files. Select a prepared scene and open the prebuilt Editor or Game with the selected API and launch arguments. Launch uses the catalog, artifact readiness and scene-ready reporting. An ordinary reviewer run needs no Rider, compiler SDK or cook tools.
- **Delivery check.** Scene Sync is a source-checkout workflow. It acquires source packs where supported and selects scenes for the separate content cook. Reviewer delivery needs the Qt/DLLs, host products and compatible cooked shaders and scenes together. Prove the existing distribution or acquisition path can supply the needed prepared files and confirm redistribution rights. Record any missing payload as a delivery blocker before declaring the reviewer flow ready. Existing staging and Sync are the scope of this pass.
- **Maintainer.** Build and debug through Rider CMake profiles. Use a single small `.bat` for Content that invokes the already-built ShaderCompiler `cook`, AssetCooker `cook-textures` and `cook-assets` in the current order with the canonical workspace and profile, stopping on failure. Keep native parallelism, incremental behavior, accepted artifacts and existing direct CLI options for focused shader work.
- **Editor reload.** Showcase invokes ShaderCompiler at the executable composition point using the matching tool profile, with cancellation, logs and symbols. The existing Editor compile operation reloads published shaders after success.
- **Clean.** Keep All, Content, Native code compilation artifacts and Third-party code compilation artifacts. Preview and execute the same checked target set. Protect authored assets, downloaded source caches, captures, user state and unrelated files. Exercise the Rider and canonical layouts. Clean shares the source-cache lease with dependency Sync and native builds. Run it with the hosts closed and content cooks settled.

## Protected concurrency and data-oriented architecture

**Removing multithreading is prohibited as a cleanup strategy.** Earlier removal answers retire optional capabilities or unnecessarily complex mechanisms, never the parallel execution capacity of retained work. This clarification governs every decision below, including GameFramework, Editor, Renderer, RHI, Launcher, cooking and compilation. Preserve the recorded feature cuts; revise their implementation boundaries wherever they implied serial replacement.

| Owner / execution boundary | Required retained design |
| --- | --- |
| GameFramework / game thread | Game-thread ownership of mutable world state; data-oriented component/resource storage; independent transform, animation and extraction ranges run as bounded worker jobs with explicit dependencies and deterministic merge/publication. |
| Editor / UI owner | Respect host UI affinity; inspect safe snapshots/borrowed views and apply world edits on the owning game-thread boundary. Expensive import, save preparation and inspection work stays off interactive frame lanes where independent. Editor is a module boundary, not a requirement for an invented extra dedicated OS thread. |
| Renderer / separate render thread | Keep a distinct render-thread owner and bounded game-to-render handoff. Preserve parallel scene preparation, frame-graph work and eligible command recording with immutable inputs and scoped outputs. |
| RHI / recording workers and submission owners | Preserve per-worker/per-context command allocator/list ownership, concurrent recording where legal, queue-specific submission ownership and thread-safe resource/descriptor lifetime. Keep D3D12/Vulkan queues, cross-queue dependencies, fences and deferred retirement. Do not replace this with one global recording lock or serialize independent passes. |
| Loading / cooking / build tools | Keep bounded parallel I/O/decode/preparation/compile work with backpressure and one clear operation owner. One owner does not mean one worker. Coordinate only genuine artifact/data conflicts; independent work remains concurrent. |

Keep contiguous iteration, stable resource handles, per-range outputs, cache-aware partitioning and reuse. Avoid per-instance resource duplication, unnecessary full snapshots, false sharing and coarse global locks. Removing a feature may remove its exclusive jobs; retained workloads must keep their dependency-correct parallel decomposition. Optimize useful throughput and overlap under CPU/memory/I/O limits, not raw thread count; preserve necessary ordering and native UI/API affinity.

For every row, implementation acceptance must identify the retained producer, worker/owner, consumer, data layout, handoff and retirement boundary. Compare retained-scene output, frame overlap/latency, load time and peak memory under representative threaded runs. Independent work must remain schedulable in parallel; accidental global barriers or new game/render stalls block completion. A serial/reference run can be measurement evidence, never a proposed cleanup replacement. This is a design requirement, not a claim that the current implementation has already passed that audit.

## How these recommendations follow Goals and References

Decision authority is [Goals: Product scope](../Goals.md#product-scope) and your recorded answers. [References](../References.md) supplies engineering precedents and the archived role evidence; it is not a feature checklist. A capability appearing in a research paper, NVIDIA sample or job description does not make it an engine requirement. Later neural/model work and case narratives remain separate from this cleanup.

| Decision test | Source and application here |
| --- | --- |
| Does this demonstrate the work you want to own? | [Target persona](../Goals.md#target-persona), [rendering/GPU systems](../Goals.md#rendering-and-gpu-systems), [role sources](../References.md#role-sources): prioritize explicit APIs, real-time transport, measured integration, shader work and difficult debugging. A general installer, project framework or elaborate operation-history UI provides weaker evidence for this target. |
| Does a named user still need it? | [Product scope](../Goals.md#product-scope), [review and transfer](../Goals.md#review-and-transfer): preserve your fast build/cook/debug workflow and the reviewer's offline Launcher/Editor/Game experience. Removing the developer GUI is an explicit reopening, not an inferred consequence of reviewer simplicity. |
| Does removal reduce an obligation or just move its code? | [North Star](../Goals.md#north-star), [integration precedents](../References.md#integration-precedents), [code style](../References.md#code-style): remove a supported mode, duplicate authority, state machine or unused producer/consumer chain. Count new replacement code and remaining dependencies. A renamed coordinator is not a saving. |
| Is a library already responsible for the mechanism? | [C++ engineering](../Goals.md#software-and-analysis), [integration precedents](../References.md#integration-precedents): use CMake target dependencies, Qt controls and compiler/library facilities when they cover the real contract. You still own integration, failure behavior and lifetime; do not replace working dependencies with handwritten equivalents merely to claim authorship. |
| Would the cut damage evidence or correctness? | [Whole-system performance and difficult debugging](../Goals.md#software-and-analysis), [NVIDIA production studies](../References.md#nvidia-production-studies), [tools and APIs](../References.md#tools-and-apis): preserve symbols/source correlation, breadcrumbs, bounded publication/settlement, valid material/animation data and useful controlled comparisons. No line-count target overrides these. |
| Is an execution simplification actually cheaper on retained workloads? | [Hardware/concurrency](../Goals.md#rendering-and-gpu-systems), [whole-system performance](../Goals.md#software-and-analysis): GF-06/GF-08 and similar changes need a defined retained workload, baseline, memory/time limits and checked output. Retained work must preserve parallel execution and data-oriented layout; a cost comparison does not authorize removing multithreading as a simplification. |
| Does the result remain easy to inspect and maintain? | [Make ownership clear](../Goals.md#north-star), [code style](../References.md#code-style), [documentation examples](../References.md#documentation-examples): use descriptive responsibility names, explicit entry points and one data-flow explanation. Keep module/lifetime boundaries that aid reasoning, even in small code. |

This leads to three outcomes: **retain for a named portfolio/development requirement**, **remove an unnecessary capability**, or **replace a mechanism only after proving the narrower contract**. The detailed tables name the item, removal boundary, reason and recommendation separately. Recorded Launcher answers reflect your selections; named preferred options elsewhere remain recommendations until answered. A conditional replacement is not permission to weaken correctness or delete the old path before its replacement works.

The local application of these precedents is a recommendation, not a claim that NVIDIA or AMD requires a particular Sparkle class structure. The [NVRHI guide](https://raw.githubusercontent.com/NVIDIA-RTX/NVRHI/main/doc/ProgrammingGuide.md) is a useful resource-lifetime precedent; it does not replace the selected owned RHI. [Qt item views](https://doc.qt.io/qt-6.11/qlistview.html) provide list/icon presentation; whether they cover a specific Launcher wrapper still needs a local comparison. [CMake target dependencies](https://cmake.org/cmake/help/v3.30/manual/cmake-buildsystem.7.html) motivate one native-build authority, not blind deletion of SDK/deployment invalidation. [NVIDIA's shader-debugging study](https://developer.nvidia.com/blog/harness-powerful-shader-insights-using-shader-debug-info-with-nvidia-nsight-graphics/) supports retaining usable source correlation while simplifying surrounding UI. These primary pages were checked on 25 November; this was not a new vacancy-status or qualification survey.

## Where the code footprint actually is

The baseline is the 25 November source inventory at `039d7b802fbf2f3f46a076a4157c8e43ee27f662`. The 6 December measurement treats `ffc32d39c7120101b5ef4b77141fdd31cc5876b5` plus the full working changelist as the submission candidate. It includes 19 new untracked source/build files (896 lines). The same counting rule covers first-party C/C++ and authored build/automation files, including blank lines and comments. Docs, assets, generated outputs and vendor source are excluded. [Local measurement and per-file hashes](../../build/validation/portfolio-scope-refresh-20261206/footprint.json)

| Counted material | 25 November files / lines | 6 December files / lines | Net lines |
| --- | ---: | ---: | ---: |
| Code and scripts | 2,201 / 159,223 | 2,016 / 139,678 | −19,545 (−12.28%) |
| Code and scripts outside Renderer/RHI | 1,210 / 84,603 | 1,084 / 70,827 | −13,776 (−16.28%) |
| Shader source | 145 / 7,544 | 136 / 6,933 | −611 |
| Maintained patches | 7 / 1,071 | 7 / 1,071 | 0 |

| Owner | 25 November files / lines | 6 December files / lines | Net lines |
| --- | ---: | ---: | ---: |
| Launcher application | 205 / 19,662 | 177 / 14,999 | -4,663 |
| GameFramework | 219 / 12,223 | 199 / 10,417 | -1,806 |
| Editor | 152 / 12,005 | 127 / 8,957 | -3,048 |
| ShaderCompiler | 104 / 7,938 | 88 / 7,113 | -825 |
| Core | 127 / 7,278 | 122 / 6,410 | -868 |
| SourceImporters | 89 / 5,900 | 79 / 5,003 | -897 |
| Cooking libraries and tools | 105 / 5,810 | 93 / 5,205 | -605 |
| Application | 60 / 5,373 | 60 / 5,237 | -136 |
| CMake root | 50 / 3,207 | 45 / 2,840 | -367 |
| Platform | 25 / 1,783 | 25 / 1,749 | -34 |
| ToolSupport | 20 / 1,428 | 18 / 1,149 | -279 |
| Showcase source and conversion | 15 / 762 | 13 / 624 | -138 |
| Renderer | 619 / 36,806 | 580 / 33,522 | -3,284 |
| RHI | 372 / 37,814 | 352 / 35,329 | -2,485 |

The repository total includes root composition and checked-in dependency bindings. HEAD has 143,613 code/script lines. The changelist removes a further 3,935 net lines, including 2,916 outside Renderer and RHI. It includes replacements and moves. There are 225 baseline code/script paths absent (12,747 baseline lines), 40 new paths (2,149 lines), and 8,947 fewer lines in surviving paths. See the [current reduction priorities](#reduction-order).

**Tooling cleanup.** The footprint review viewer and refresher moved to a local archive outside the repository. The review reported 570 maintained lines for the refresher. The generated viewer was excluded from that measure.

### How to read removal footprints

The figures inside individual decisions are frozen estimates from the file-selection receipt at `8104b90c8`. The containing scopes above are current measurements. Use the live owner and its final-consumer checks to size remaining work.

| Label in the capability cell | Meaning for your decision |
| --- | --- |
| **If removed, gross baseline** | Capability-specific whole files and their physical text lines, plus separately measured removable function/record spans in shared files. This is the counted existing code to retire; caller/build cleanup may add savings, while any required replacement subtracts from net savings. Final last-consumer checks still apply. |
| **Net savings unproven; shared/replacement scope** | A bounded measured owner area, not a deletion quote. Some behavior must survive or move. Do not treat all of its files/lines as savings; a smaller replacement is needed before a net figure is defensible. |
| **Alternative removal baselines** | A choice first needs an explicit narrower option, such as keeping raster versus ray-traced GBuffer. The alternatives are not additive. |
| **0 current/further code savings** | A policy/future-work decision, already retired implementation, data-only restriction or an expression edit that does not establish a physical line reduction. Do not invent a code saving to justify it. |

Counts include headers, implementation, shaders, scripts and relevant text configuration/data; scene rows explicitly include level/catalog text, and maintained patches count diff-file lines. Blanks/comments count, matching the module baseline convention. Binary assets, thumbnails, fetched upstream source, generated outputs, build-cache bytes and SDK binary payloads are excluded. A scene removal can save substantial asset space even when its code/text figure is small; that requires a separate dependency-aware byte inventory.

**Do not add row totals.** AP-03 is inside RE-04; ED-08/ED-21 share undo code; IM-03/RV-05 share PLY; several original and detailed questions name the same mechanism. Partial spans can also overlap a whole-file retirement. The ignored file-level receipt `build/validation/portfolio-footprint-20261125/decision-footprints.json` records each selection, partial line range, source hash, overlap and caveat. Figures are first-party maintenance baselines, not measured build/runtime gains. Protected parallel jobs, data-oriented storage, per-thread recording contexts and synchronization are not deletion savings; revised mechanism boundaries require a real net diff before claiming a reduction.

### Current use in the selected content and tools

Usage notes in the decision rows describe the input and caller evidence at selection time unless labeled **Delivery**. Content describes a retained source dependency. Workflow describes a reachable producer or consumer. The [reduction order](#reduction-order) and the module evidence below records the current delivery state.

The current catalog has ten levels, with seven glTF/GLB sources and two static FBX sources. Modern Sponza uses the base atrium with Curtains. The [Showcase walkthrough](../../Projects/Showcase/README.md) records the supplied scenes and notices.

| Retained map | Actual source dependency | Decision-relevant source use |
| --- | --- | --- |
| Empty | No scene asset | Does not need a source importer; still needs the application/shader/runtime loop. |
| CornellBox | `CornellBox.glb` | glTF geometry/materials; reproducible OBJ conversion. |
| Sponza | Publisher `Sponza.gltf` | Classic glTF geometry/materials with PNG/JPEG images. |
| BistroExterior | `BistroExterior.fbx` | External DDS; camera/light declarations; one animation stack. Source declarations are not a claim the animation is useful/valid. |
| BistroInteriorWine | `BistroInterior_Wine.fbx` | External DDS; camera declaration; one animation stack. Shares the Bistro acquisition pack. |
| ModernSponza | Prepared base and Curtains glTF | Authored cameras and lights in the base atrium |
| CesiumMan | `CesiumMan.gltf` | One skin, one clip, 57 LINEAR TRS samplers; JPEG. |
| LPSHead | `LPSHead.glb` | JPEG; reproducible OBJ conversion, with no PLY requirement. |
| DamagedHelmet | `DamagedHelmet.gltf` | JPEG normal map on a primitive without authored tangents: tangent generation is required. |
| ABeautifulGame | `ABeautifulGame.gltf` | JPEG; 15 normal-mapped primitives without tangents. Transmission/volume declarations need their own importer/runtime qualification. |

The November metadata audit found no retained source requiring PLY, KTX/KTX2, morphs, embedded FBX images or Step/Cubic glTF animation. Actual retained receivers also include material variants and authored instance groups, which have separate controls. Qualifying the conditional animation cuts still requires CesiumMan motion within the frozen bounds. Built-in EXRs and scene skies use the general texture cook.

The most consequential caller findings are that Launcher **already calls ShaderCompiler directly**, still calls AssetCooker **`cook-textures`/`cook-assets`**, and **ShaderCompilerCliValidation** originally exercised reports, analysis, single-shader cooks and changed-source cooks. The validation target owns the retained cook and export checks.

| Evidence boundary                             | Sources to inspect before removal                                                                                                                                                                                                                                                                                   |
|-----------------------------------------------|---------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------|
| Agreed maps and acquisition dependencies      | Trace scene references from the [retained levels](../../Projects/Showcase/Levels) to their sources and pack entries in the [catalog](../../Projects/Showcase/Levels.catalog).                                                                                                                                       |
| Source feature admission                      | [glTF entry](../../Tools/Import/SourceImporters/Private/Gltf/GltfImporter.cpp), [FBX entry](../../Tools/Import/SourceImporters/Private/Fbx/FbxImporter.cpp), [Assimp processing flags](../../Tools/Import/SourceImporters/Private/Assimp/AssimpSceneReader.cpp). Binary FBX metadata was inspected without cooking. |
| Missing tangents and authored instance groups | [glTF geometry](../../Tools/Import/SourceImporters/Private/Gltf/Geometry/GltfMeshGeometryExtractor.cpp), [instance construction](../../Tools/Import/SourceImporters/Private/Gltf/Geometry/GltfGeometryImporter.cpp). Missing tangents only require generation where the admitted material needs them.               |
| Real cook callers                             | [Showcase content cook](../../Projects/Showcase/CookContent.bat), [AssetCooker CLI](../../Tools/Cooking/AssetCooker/Private/Cli/AssetCookerCli.cpp).                                                                                                                                                                |
| Texture inputs and output defaults            | [Engine default list](../../Tools/Cooking/AssetCooker/Private/Cooking/DefaultTextureCookRequestBuilder.cpp), [material requests](../../Tools/Cooking/MaterialCooker/Private/TextureCookRequestBuilder.cpp), [request defaults](../../Tools/Cooking/TextureCooker/Public/TextureCookRequestList.h).                  |
| Optional compiler modes with callers          | [CLI validation script](../../Tools/Shaders/ShaderCompiler/ValidateShaderCompilerCli.cmake), [backend selection](../../Tools/Shaders/ShaderCompiler/Private/Backend/ShaderBackends.cpp). A checked-in validation caller is not proof that its target passed.                                                        |

The local metadata receipt is `build/validation/portfolio-footprint-20261125/content-usage.json`. It records each level-to-source edge, image reference/format, glTF feature counts, FBX object/payload metadata and source/catalog/level hashes. It is ignored audit output; the decision document above contains the durable findings. A removal implementation must still check final consumers, rebuild/recook where appropriate and remove stale cooked/package products so obsolete output cannot masquerade as retained support.

## Who the engine serves

| Person | Intended workflow | What the repository must provide |
| --- | --- | --- |
| You, sole maintainer/developer | Use Launcher for scene acquisition and launch. Build and debug with Rider. Use the batch commands to sync third-party sources, cook content and clean generated outputs. | Efficient iteration, explicit state/lifetime, useful errors and small reusable implementations you understand. No contributor onboarding, plugin SDK or general engine-user workflow is required. |
| Reviewer exploring the portfolio | Open Launcher, choose a supplied map and start Editor or Game; move around, try supported options/effects and inspect scene/render signals | A prepared runtime payload, explicit Sync where applicable, clear starting settings and usable performance. Reviewers run the delivered products without building or cooking. |
| Reviewer inspecting engineering | Read the matching source, follow application entry points and trace a selected asset/material/frame through the modules | A concise architecture/data-flow map, navigable code and explicit ownership/tradeoffs. Reading and questioning the design does not require installing Rider or becoming another developer. |

Keep reviewer Quick Start focused on scene selection, Editor/Game launch and the supported runtime options. In Editor, retain the approved camera, light, transform, visibility, material-variant, exposure, reconstruction and debug-view controls; reviewer simplicity must not reduce it to a video player. Ordinary runtime changes use cooked shaders and data. Preserve supplied demo defaults so an inspection session can return to a known starting state through the supported reload/reset workflow.

Keep Launcher Quick Start as a single page. Derive availability from the catalog and staged outputs.

A retained feature earns its place by serving your iteration/understanding, the reviewer's exploration/code inspection, or the correctness/delivery of those workflows. Multiple developers are not needed to justify useful module boundaries, DLL contracts, symbols, breadcrumbs, PCHs or reproducibility. General consumer extensibility, stable third-party engine APIs, broad setup matrices and unneeded workflows do not follow from being a portfolio engine.

## Launcher

Launcher remains a distinct application. The 6 December comparison counted 177 files and 14,999 physical lines before the latest cuts. The [December reduction](#reduction-order) uses maintained nonblank lines. [Launcher source](../../Tools/Launcher/SparkleLauncher)

Reviewer Quick Start is the sole Launcher page. It retains explicit scene acquisition and the footer launch settings. The maintainer builds in Rider and runs dependency Sync, content cook and Clean through batch commands.

The source catalog selects only Empty by default. Quick Start lets the user sync individual maps. A map with available source inputs can be selected for cooking through that card, and a prepared map opens once it passes runtime readiness checks. Third-party Sync operates on pinned code and SDK inputs.

**Recorded Launcher direction.** Remove Launcher build and cook ownership under LA-03/07/08/12 and RV-01. Preserve artifact-based readiness, diagnostic launch, meaningful focus and operation feedback, plus the surviving Qt workflow.

| ID | Keep this capability? | Current recommendation | Your answer |
| --- | --- | --- | --- |
| LA-01 | Reviewer Quick Start: select a supplied scene, see runtime readiness and launch Editor or Game with explicit settings; also usable during your iteration.<br>**Current use:** Workflow: the catalog exposes all ten retained levels to Editor/Game launch. Removing this changes the agreed reviewer entry point; it is not unused UI.<br>**Removal footprint:** **Net savings: unproven.** Measured shared/replacement scope: **8 files / 1,072 lines**; these are not all deletable. | 🟢 | 🟢 |
| LA-02 | Scene thumbnails/previews and Qt scene browsing that make the prepared demonstrations easy to find.<br>**Current use:** Workflow: retained catalog entries reference scene thumbnails. Optional presentation, with current data consumers; removing previews does not remove their scene assets.<br>**Removal footprint:** **If removed, gross baseline: 2 whole files / 423 lines**. | 🟢 | 🟢 |
| LA-03 | **Launcher native configure/build actions.** Remove GUI, request routing, build diagnostics and build-specific readiness after extracting live sync and artifact consumers. | ⚫ Build through Rider direct CMake | ⚫ |
| LA-04 | Maintainer workspace/toolchain readiness and setup for Rider only. Keep the required compiler and SDK setup.<br>**Current use:** Workflow: SDK/project readiness feeds native builds. Rider direct CMake uses clang-cl and Ninja Multi-Config.<br>**Removal footprint:** **Net savings: unproven.** Measured shared/replacement scope: **19 files / 2,374 lines**; these are not all deletable. | 🟢; keep **Rider direct CMake** | 🟢; Rider direct CMake |
| LA-05 | **Pinned dependency Sync.** Run every pinned recipe from the maintainer batch under the shared cache lock. Prebuilt runtime dependencies are part of reviewer delivery. | 🟢 for batch Sync | 🟢 |
| LA-06 | **Scene-card Sync.** Select individual scenes for cooking and acquire supported missing packs. Show manual publisher steps where required. Prove cooked availability separately for reviewer launch. | 🟢 | 🟢 |
| LA-07 | **Launcher content and shader cooking.** Remove its page, plans and entry points after migrating the maintainer cook and Editor shader calls. Keep ShaderCompiler and AssetCooker. | ⚫ | ⚫ |
| LA-08 | **Launcher build/cook options.** Native profile lives in Rider. Keep direct compiler CLI options needed for rendering work and the retained Launcher launch settings. | ⚫ for Launcher build/cook options | ⚫ |
| LA-09 | **Launcher Clean page retired.** [Clean.bat](../../Clean.bat) prompts for the four scopes under LA-10. | ⚫ for Launcher Clean | ⚫ |
| LA-10 | Four clean scopes in order: All, Content, Native compilation artifacts, Third-party compilation artifacts. The batch previews the existing targets before confirmation. | 🟢 | 🟢, simplify |
| LA-11 | Rich CLI dashboard/catalog presentation beyond help, errors and retained command execution. Remove this presentation; retain required previews of destructive effects. Owner: `Private/Shell`.<br>**Current use:** Optional: CLI commands currently use shell/catalog presentation. No map requires the rich presentation; remove it while keeping command execution, useful failures and destructive-effect previews.<br>**Removal footprint:** **If removed, gross baseline: 2 whole files / 94 lines** + **72 lines in 1 shared file**. | ⚫ | ⚫ |
| LA-12 | **Launcher CLI routes.** Keep scene acquisition and launch. Build, cook, third-party Sync and generated-output Clean have maintainer entry points. | ⚫ for maintainer routes in Launcher | ⚫ |
| LA-13 | Launcher bootstrap/live-copy and rebuild/restart behavior. A No may require closing Launcher before replacing its executable.<br>**Current use:** Workflow: bootstrap/shadow-copy code participates in Launcher startup/rebuild behavior. It is connected code; the accepted removal changes how you replace/rebuild a running Launcher.<br>**Removal footprint:** **If removed, gross baseline: 2 whole files / 175 lines**. | ⚫ | ⚫ |
| LA-14 | Optional GPU debugger/capture configuration and launch for your diagnosis or specialist inspection, including Editor crash-debugging mode. No debugger installation is required for an ordinary reviewer run.<br>**Current use:** Optional, required capability: configured capture/debugger launch and GPU-crash mode serve your diagnosis of any retained scene. They are manual workflows, not source-content dependencies.<br>**Removal footprint:** **Net savings: unproven.** Measured shared/replacement scope: **6 files / 809 lines**; these are not all deletable. | 🟢 | 🟢 |
| LA-15 | Launcher post-crash incident monitoring, polling, presentation, automatic inspection/recovery and incident-specific actions. Remove; launch-mode support stays under LA-14/AP-05.<br>**Delivery:** The managed incident observer and presentation were retired. Retained native diagnostics still need matched device-loss evidence on both APIs.<br>**Removal footprint:** **If removed, gross baseline: 0 whole files / 0 lines** + **167 lines in 3 shared files**. | ⚫ | ⚫ |

Retained operations show queued, running and final states with bounded output, cancellation where supported, useful failures and log paths. The structured percentage protocol and its Launcher widget are retired.

Quick Start and the maintainer CLI use `Levels.catalog` for scene admission. Both use the catalog entry for cooked readiness and preserve the scene-ready handshake. The launch-planner cut removed 20 net physical source lines across seven files (35 added, 55 removed) against `654ddc02a`. The earlier Quick Start directory-scan removal in `9fcb9d8bf` saved another 48 lines. [Scene launch verification](../../build/validation/launcher-catalog/REPORT.md)

The earlier three-page candidate built Launcher, Editor, Game and the cook tools. It verified Cornell Box readiness in Editor on D3D12 and Game on Vulkan. The batch reproduced accepted cooked output and preserved it on ShaderCompiler failure. A native probe verified the Editor callback's symbol publication and cancellation. The in-app shader reload, an SDK-free reviewer package and physical mixed-DPI qualification remain open.

An earlier one-page candidate built in the Rider variant. In an isolated Windows session, Quick Start launched Empty in Editor with D3D12 and Game with Vulkan through the footer controls. That candidate still used a bulk scene Sync control. The current Quick Start uses per-card Sync. The dependency batch completed all 22 pinned recipes against the local cache. Disposable Clean workspaces covered all four scopes, cancellation, variant isolation, locked outputs and redirected targets. [Quick Start and Vulkan Game](../../build/validation/launcher-one-page/launch-game-result.png)

The per-card build synced Cornell Box from existing source and showed **Cook required**. The CLI selected the same scene without CMake, and repeating it preserved the catalog timestamp. Quick Start opened staged Empty in D3D12 Editor and Vulkan Game. Disposable workspaces checked cancellation and removal in all four Clean scopes for both Rider and canonical layouts. With one failing recipe, the dependency batch returned failure after finishing the 21 independent recipes. [Scene Sync](../../build/validation/launcher-reduction-review/sync-scenes-result.bmp) · [D3D12 Editor](../../build/validation/launcher-reduction-review/launch-editor-result.bmp) · [Vulkan Game](../../build/validation/launcher-reduction-review/launch-game-result.bmp)

Recorded clean scope order:

1. **All**
2. **Content**
3. **Native code compilation artifacts**
4. **Third-party code compilation artifacts**

All combines these generated-output categories for the selected variant. Content targets the cooked tree. The plan preserves authored assets, catalog selections, downloaded sources, captures, user state and other build variants. [Checked targets](../../CMake/Workspace/CleanWorkspace.ps1)

LA-11 removes the text-mode dashboard. The retained CLI callers under LA-12 determine which direct commands and errors remain.

LA-15 is removed from the target scope. Launcher may configure/start the GPU debugging tools and launch Editor in the requested crash-debugging mode, then leave crash investigation to the engine's necessary SDK integration and external Aftermath/Nsight tools. Do not retain a Launcher incident observer, crash-state polling, incident panels/catalogs, automatic post-crash tool invocation, crash-specific recovery or an incident-report workflow. Normal child-process completion/error reporting remains; this decision does not remove ordinary process supervision.

Required engine-side SDK initialization, breadcrumbs/markers, native fault collection, crash-data callbacks/output, shader debug information and bounded collection-completion waits remain under AP-05/RH-09. Their ownership is separate from Launcher reacting to a crash. Remove additional custom post-crash orchestration under AP-07; do not delete required diagnostic collection merely because it occurs after a fault. The [explicit keep/remove boundary](#gpu-crash-diagnostics-preservation-and-removal) governs all such cuts.

### Launcher: additional decisions

The 8,101-line GUI contains required scene browsing as well as developer setup, models, styling and activity presentation. The 494-line `Private/Build/State` area implements independent build-freshness tracking. These totals overlap the module total; they are not additional savings.

| ID | Keep this capability or mechanism? | Precise removal boundary / retained behavior | Recommendation | Portfolio reason | Your answer |
| --- | --- | --- | --- | --- | --- |
| LA-16 | **Native compiler component installer**<br>**Current use:** Optional: source-workspace setup offers native compiler installation. It is not needed when your toolchain is already installed and is never a reviewer requirement; discovery/build use remains.<br>**Removal footprint:** **If removed, gross baseline: 2 whole files / 131 lines**. | Remove `HostToolInstaller.*`, installation actions and GUI/planner branches. Install your chosen compiler once yourself; keep detection and useful missing-tool errors. | ⚫ | [product scope](../Goals.md#product-scope): OS tool installation is outside the portfolio; detection still serves your iteration. | ⚫ |
| LA-17 | **Native C/C++ compiler and linker**<br>**Delivery:** The shared-engine route uses clang-cl and lld-link. Matched timing remains open. | Keep the x64 Windows ABI, STL/CRT, SDK and Qt kit. DXC owns shader compilation. | ⚫*; keep **clang-cl only** | [Product scope](../Goals.md#product-scope) | ⚫; clang-cl only |
| LA-18 | **Native generator** | Use **Ninja Multi-Config** for the suite and standalone Launcher with six Editor/Game profiles. | ⚫*; keep **Ninja Multi-Config** | [Product scope](../Goals.md#product-scope) | ⚫; Ninja Multi-Config only |
| LA-19 | **Launcher build-file freshness scanner and signatures.** CMake/Ninja owns native build invalidation. Retain checks against actual staged outputs at launch. | Retire the scanner and signatures with the build owner. | ⚫ | [build route](#windows-build-route) | ⚫ |
| LA-20 | **Launcher automatic toolchain-change artifact reset.** Use explicit Rider configure/build errors and the retained Native Clean scope. Protect downloaded sources and cooked content. | Keep explicit generated-output cleanup under LA-10. | ⚫ | [clean scope](#reviewer-delivery-and-maintainer-preparation) | ⚫ |
| LA-21 | **Multi-run operation-history browser**<br>**Current use:** Optional: operation records feed a reachable history browser. Removing history loses previous-run inspection; active operation state and useful failure output still have consumers.<br>**Removal footprint:** **Net savings: unproven.** Measured shared/replacement scope: **3 files / 667 lines**; these are not all deletable. | Remove the multi-run history browser and persisted operation-history records. Show the active operation, bounded output, cancellation, useful failure and its log path. Derive readiness from actual native products, cooked scene/texture outputs, shader publications and required dependency/SDK files using their existing contracts and minimum compatible identity. Recognize valid outputs made before Launcher starts or by an external build/cook; refresh after operations and external changes. Missing, incomplete, stale or incompatible artifacts must not appear ready. A remembered successful operation is never readiness authority. Keep build-graph invalidation in CMake/Ninja (LA-19); no replacement event ledger or generic readiness framework. | ⚫; keep artifact-based readiness | [product scope](../Goals.md#product-scope): active operation state and failure output are useful; a history browser adds presentation maintenance. | ⚫; remove history, inspect actual artifacts |
| LA-22 | **Retained operation scheduling.** Scene Sync writes the launch catalog. Quick Start orders Sync and launch and can settle queued cancellations while a child process runs. Dependency Sync retains independent recipe workers. | Keep ordered conflicting work, bounded settlement and independent dependency acquisition. | 🟢 | [execution ownership](../Engineering.md#execution-ownership) | 🟢 |
| LA-23 | **Compiler/SDK setup dashboard.** Retire build-only readiness and toolchain presentation. Keep dependency status under Sync and actual runtime readiness under Quick Start. | Preserve dependency failures and missing-runtime explanations. | ⚫ | [reduction order](#reduction-order) | ⚫ |
| LA-24 | **Launcher dependency inventory retired.** CMake recipes own the pins and cache admission. | Use the dependency batch with bounded recipe parallelism, a shared cache lease and recipe failure output. | ⚫ for inventory UI | [workspace maintenance](../../ThirdParty/README.md) | ⚫ |
| LA-25 | **Custom Qt styling and general widget-wrapper layer**<br>**Current use:** Workflow/presentation: current Launcher widgets use these styling/wrapper helpers. Removing them changes live UI composition; Qt-backed replacement must preserve the retained controls.<br>**Qt projection follow-up:** **55 maintained lines and four files removed net** against `654ddc02a`. The combined page, widget and Activity change went from 1,606 lines in 18 touched files to 1,551 lines in 14. The count includes replacements and CMake entries once. Build, Cook and Clean share scope selection. Workflow metadata, GPU capture options and Activity rows each have one presentation owner. The Launcher built and its five pages and Activity transitions passed offscreen checks at 100%, 150% and 200% DPI. | Use standard Qt controls, layouts, models/delegates and a compact owned style/theme while keeping the Launcher visually close to its current design. Preserve scene previews, layout, spacing, colors, typography, status indications and retained controls. Replace custom wrappers/drawing where Qt already owns the behavior; do not accept a visual redesign or a generic default-looking application as the simplification. Compare the current and replacement UI at the supported DPI settings, including focus and interaction states. | ⚫*; standard Qt, preserve current visual design | [integration precedents](../References.md#integration-precedents): reuse Qt behavior while keeping a compact polished interface you can own. | ⚫*; standard Qt internals, preserve current appearance |
| LA-26 | **Scene-ready child-process launch handshake**<br>**Current use:** Workflow: every configured scene launch, including an Aftermath launch, uses the same scene-ready signal. Removal affects ordinary launch success reporting as well as diagnostic launches.<br>**Removal footprint:** **Net savings: unproven.** Measured shared/replacement scope: **5 files / 359 lines**; these are not all deletable. | No reports process creation only, losing startup/map-failure detection. The Core readiness protocol is unrelated to post-crash monitoring. | 🟢 | [reviewer usability](../Goals.md#review-and-transfer): successful process creation alone does not demonstrate a usable map. | 🟢 |
| LA-27 | **Workspace and tool-path overrides.** Keep launch and Sync paths required for relocated checkouts or prepared products. Retire Launcher overrides used only by configure/build/cook. Rider owns toolchain and SDK setup. | Use the documented workspace layout for launch, Sync and Clean. | 🟢 for retained runtime/Sync paths | [build route](#windows-build-route) | 🟢 for retained runtime/Sync paths |
| LA-28 | **Non-destructive workflow dry-run reports**<br>**Current use:** Optional: dry-run reports inspect real planned build/cook/clean effects without executing them. No map requires the report; destructive-target visibility remains necessary if this interface goes.<br>**Removal footprint:** **Net savings: unproven.** Measured shared/replacement scope: **2 files / 521 lines**; these are not all deletable. | Remove the optional dry-run report command/switch and its dedicated presentation. Keep internal plans needed by actual execution/readiness, help/errors and the retained Clean action's accurate target/scope information. Do not retain a second preview workflow or turn this cut into removal of actual operation planning. | ⚫; remove dry-run UI/CLI | [product scope](../Goals.md#product-scope): remove unused presentation, while retaining required clean previews and execution planning. | ⚫ |

Sources: [Rider presets](../../CMakePresets.json), [activity UI](../../Tools/Launcher/SparkleLauncher/Private/Gui/Shell/LauncherActivityPanel.cpp), [operation lifetime](../../Tools/Launcher/SparkleLauncher/Private/Gui/Operations/LauncherOperationService.cpp). Check admission, completion, cancellation and close together for LA-22.

## Editor

The [protected concurrency/data-oriented contract](#protected-concurrency-and-data-oriented-architecture) applies to every row in this section. Removing a capability never authorizes serializing its retained neighbors or deleting their worker/context ownership, publication or retirement rules.

The [Editor module](../../Engine/Editor) remains distinct from Game. The 18 December implementation reduces the Desktop review baseline at `674a59eaf` from 125 files and 7,449 maintained lines to 122 files and 7,085 maintained lines. The count includes replacement code and uses the review's nonblank-line rule.

Reviewers explore the scene, supported edits, rendering options/effects and signal views. You also use it to debug and iterate. Keep those useful controls without building a general content-authoring product.

The outliner uses the scene session's selection and submits edits directly to the generation-bound history. Camera and mesh inspectors share transform and visibility controls. Viewport preferences use one typed update for navigation, projection and exposure. Console history uses one navigation position, and the menu and console share shader compile dispatch and diagnostics. The inspection-first authoring cut remains conditional on deciding whether the interview and maintainer workflows can rely on transient edits.

| ID | Keep this capability? | Current recommendation | Your answer |
| --- | --- | --- | --- |
| ED-01 | Reviewer-usable camera, rendering settings/effect controls and render/debug views, also used during your development.<br>**Removal footprint:** **Net savings: unproven.** Measured shared/replacement scope: **48 files / 3,237 lines**; these are not all deletable. | 🟢 | 🟢 |
| ED-02 | Scene outliner, selection and inspection of existing scene objects.<br>**Removal footprint:** **If removed, gross baseline: 10 whole files / 920 lines**. | 🟢 | 🟢 |
| ED-03 | Live mesh transform editing. A ⚫ keeps imported transforms and camera navigation.<br>**Removal footprint:** **Net savings: unproven.** Measured shared/replacement scope: **4 files / 165 lines**; these are not all deletable. | 🟢 | 🟢 |
| ED-04 | Live visibility editing for existing objects.<br>**Removal footprint:** **Net savings: unproven.** Measured shared/replacement scope: **6 files / 611 lines**; these are not all deletable. | 🟢 | 🟢 |
| ED-05 | Editing camera properties and choosing an active camera.<br>**Removal footprint:** **If removed, gross baseline: 2 whole files / 96 lines**. | 🟢 | 🟢 |
| ED-06 | Editing existing lights and sky/environment settings.<br>**Removal footprint:** **If removed, gross baseline: 4 whole files / 429 lines**. | 🟢 | 🟢 |
| ED-07 | Switching imported material variants. This depends on GF-03.<br>**Current use:** No retained input: none of the nine retained glTF/GLB sources declares material variants, and the FBX path supplies no variant set. The retained UI capability therefore needs a deliberate example if you want to demonstrate it.<br>**Removal footprint:** **If removed, gross baseline: 2 whole files / 75 lines**. | 🟢 | 🟢 |
| ED-08 | Undo/redo and interaction coalescing for retained edits. A ⚫ means edits have no transaction history.<br>**Removal footprint:** **If removed, gross baseline: 2 whole files / 183 lines**. | 🟢 | 🟢 |
| ED-09 | Save supported scene properties for your iteration or optional inspection-session changes. Preserve supplied demo defaults; no general content-authoring system is added.<br>**Removal footprint:** **If removed, gross baseline: 3 whole files / 136 lines** + **94 lines in 5 shared files**. | 🟢 | 🟢 |
| ED-10 | Switching levels while Editor remains open. A No can use close/relaunch per scene. This follows GF-04.<br>**Removal footprint:** **Net savings: unproven.** Measured shared/replacement scope: **12 files / 1,356 lines**; these are not all deletable. | 🟢 | 🟢 |
| ED-11 | Retained console/history/runtime CVars for your debugging and optional specialist inspection; ordinary reviewer controls do not require console commands.<br>**Removal footprint:** **If removed, gross baseline: 15 whole files / 1,172 lines**. | 🟢 | 🟢 |
| ED-12 | Used-mesh diagnostics and interactive mesh preview. A ⚫ removes the panel and its unused diagnostic producers.<br>**Current use:** Optional: the panel inspects meshes loaded by retained maps. This is a real interactive consumer; removal loses the panel/preview, not ordinary mesh loading or native capture inspection.<br>**Concurrency boundary:** Remove only preview/diagnostic consumers and their exclusive jobs; retain parallel mesh loading/preparation and render resource lifetime.<br>**Removal footprint:** **If removed, gross baseline: 10 whole files / 1,140 lines**. | ⚫ | ⚫ |
| ED-13 | Used-texture diagnostics and texture inspection. A No still permits native GPU capture inspection.<br>**Current use:** Optional: the panel inspects textures loaded by retained maps. Removal loses interactive texture diagnostics; retain texture loading, residency and useful failures.<br>**Concurrency boundary:** Remove only the optional inspection consumer; retain asynchronous texture loading/upload and residency work.<br>**Removal footprint:** **If removed, gross baseline: 6 whole files / 475 lines**. | ⚫ | ⚫ |
| ED-14 | Shader list/export inspection UI, beyond compile/reload and compiler error reporting.<br>**Current use:** Optional: the Editor shader panel consumes cooked shader inspection/export data. No scene requires the panel; compile/reload, ABI checks and debugger symbols have separate retained consumers.<br>**Concurrency boundary:** Remove optional shader UI/reporting, preserving parallel shader compilation and thread-safe reload/publication.<br>**Removal footprint:** **If removed, gross baseline: 8 whole files / 779 lines**. | ⚫ | ⚫ |
| ED-15 | Optional native capture launch controls for your debugging or a reviewer with the tools installed; normal Editor launch remains independent.<br>**Current use:** Optional, required capability: manual native-capture launch is useful on any retained map. It is not automatically required to run a scene and must not gate ordinary reviewer startup.<br>**Removal footprint:** **If removed, gross baseline: 5 whole files / 183 lines**. | 🟢 | 🟢 |
| ED-16 | Persistent viewport preferences and presentation state between runs.<br>**Removal footprint:** **If removed, gross baseline: 2 whole files / 155 lines** + **30 lines in 1 shared file**. | 🟢 | 🟢 |

Editor suggestions accepted in full: ED-01 through ED-11 and ED-15/ED-16 🟢; ED-12 through ED-14 No. GF-03, GF-04 and RH-05/RH-06 are now retained too. CO-01 is now retained, completing the linked console/CVar scope decision for Editor and Application.

The existing [edit command set](../../Engine/GameFramework/Public/World/WorldEditCommand.h) is bounded: active camera, transforms, camera/light descriptions, visibility, sky and material variants. General object creation, duplication, reparenting or asset editing is not silently added by choosing Option C.

**Save Scene Properties** persists the fields documented under ED-22 and ED-23 from a writable source workspace.

### Editor: additional decisions

Existing ED-12/ED-13/ED-14 retire mesh, texture and shader-inspection interfaces. Shader compile/reload, useful compiler failures and the console remain. Custom widgets, style, icons and workspace presentation deserve separate choices.

| ID | Keep this capability or mechanism? | Precise removal boundary / retained behavior | Recommendation | Portfolio reason | Your answer |
| --- | --- | --- | --- | --- | --- |
| ED-17 | **Custom Editor title bar and native hit testing**<br>**Removal footprint:** **If removed, gross baseline: 2 whole files / 147 lines**. | Retain the custom Editor title bar and the native hit testing it requires. Keep ownership narrow across Editor/Platform; preserve focus, dragging, resizing, windowed/borderless behavior and supported DPI. A normal native frame is no longer the selected replacement. | 🟢 | [product scope](../Goals.md#product-scope): the chosen Editor presentation remains part of the inspectable suite; own its small window-integration contract. | 🟢 |
| ED-18 | **Generated RGBA icon catalogs and Editor icon texture service**<br>**Removal footprint:** **Net savings: unproven.** Measured shared/replacement scope: **6 files / 406 lines**; these are not all deletable. | Retain the generated RGBA icon catalog and Editor icon texture service for the selected controls. Own generation, upload and texture lifetime; keep only used icons and avoid duplicate rendering/service layers. Replacing these with plain text labels is no longer the selected direction. | 🟢 | [reviewer usability](../Goals.md#review-and-transfer): retain the selected visual navigation and make its data/lifetime easy to inspect. | 🟢 |
| ED-19 | **Per-property inspector text search**<br>**Removal footprint:** **Net savings: unproven.** Measured shared/replacement scope: **14 files / 1,293 lines**; these are not all deletable. | Keep the outliner and clear fixed property sections. Lose per-property search; this is a small convenience cut. | ⚫ | [product scope](../Goals.md#product-scope): a small optional convenience beyond the retained outliner and selected property controls. | ⚫ |
| ED-20 | **Console command/CVar autocompletion**<br>**Delivery:** Console autocomplete was removed. The retained console supports command history, typed CVar execution, and compile and reload requests.<br>**Removal footprint:** **If removed, gross baseline: 0 whole files / 0 lines** + **35 lines in 2 shared files**. | Remove `CompleteConsoleLine`/`CompleteConsoleCVarName` and completion UI only. Keep input parsing, execution, history, CVar get/set, compile/reload, help and errors under ED-11; a small cut. | ⚫ | [product scope](../Goals.md#product-scope): keep execution/history, reduce optional convenience code only if you accept the loss. | ⚫ |
| ED-21 | **Undo/redo command pairs and drag coalescing**<br>**Removal footprint:** **If removed, gross baseline: 2 whole files / 183 lines**. | ⚫ weakens undo/redo selected in ED-08. Keep the bounded command set without building a generic transaction framework. | 🟢 | [reviewer usability](../Goals.md#review-and-transfer): reversible edits make the selected Editor inspection usable. | 🟢 |
| ED-22 | **Save lighting, sky and active-camera description**<br>**Removal footprint:** **Net savings: unproven.** Measured shared/replacement scope: **4 files / 305 lines**; these are not all deletable. | These are the fields currently captured by `CaptureLevelWorldState`. Recommendation preserves ED-09's existing narrow responsibility. | 🟢 | [product scope](../Goals.md#product-scope): preserve the selected narrow authoring workflow and describe its real saved fields. | 🟢 |
| ED-23 | **Persistent per-object transform/visibility/material overrides**<br>**Removal footprint:** **Net savings unmeasured.** | Retain saved mesh transforms, visibility and material overrides for the writable source-workspace workflow. Save checks each changed object against its cooked source instance, node, record and mesh. The reviewer bundle permits in-session edits. | 🟢 | [Product scope](../Goals.md#product-scope) limits persistence to the maintainer's scene workflow. | 🟢 |

The [save projection](../../Engine/GameFramework/Private/Level/LevelWorldProjection.cpp) captures light descriptions, sky, the active camera and mesh overrides. The [save operation](../../Engine/GameFramework/Private/Level/LevelSaveOperation.cpp) validates the cooked identities, prunes unchanged mesh properties and publishes the level document. [Scene reload](../../Engine/GameFramework/Private/Level/Loading/SceneObjectOverrides.cpp) resolves and applies the saved overrides.

[Undo history](../../Engine/Editor/Private/Scene/Transactions/EditorTransactionHistory.h) is small and directly serves a retained interaction. [Title-bar controls](../../Engine/Editor/Private/Workspace/TitleBarWindowControls.cpp) and [icon generation](../../Engine/Editor/CMake/EditorIconAssets.cmake) are distinct presentation costs. Decorative cuts must preserve focus-loss cancellation and correct viewport input.

## Application hosts

Owner: [Engine/Application](../../Engine/Application). Current scope: 60 files / 5,237 lines. Keep separate Editor/Game composition and a cooked-only Game runtime.

Shared host composition makes Editor/Game run reliably for reviewers and connects your optional development operations. Runtime launch must not depend on a developer workspace.

| ID | Keep this capability? | Current recommendation | Your answer |
| --- | --- | --- | --- |
| AP-01 | Maintainer Editor shader compile/reload with accepted-output preservation. Normal scene launch uses cooked shaders.<br>**Current use:** Workflow: Showcase Editor invokes the matching ShaderCompiler and reloads accepted shader outputs. All retained scenes use the resulting shader contracts; reviewers only need the prepared outputs.<br>**Removal footprint:** **If removed, gross baseline: 2 whole files / 186 lines**. | 🟢 | 🟢 |
| AP-02 | Viewport screenshot/image export for your evidence and optional reviewer captures, independent of the removed Reference artifact pipeline.<br>**Removal footprint:** **If removed, gross baseline: 9 whole files / 528 lines**. | 🟢 | 🟢 |
| AP-03 | Reference path tracer accumulation, checkpoint/resume and dedicated raw/reference artifact export. Remove completely; no replacement offline renderer.<br>**Removal footprint:** **If removed, gross baseline: 11 whole files / 949 lines** + **57 lines in 1 shared file**. | ⚫ | ⚫ |
| AP-04 | Persisting user rendering settings across runs, separate from authored scene settings.<br>**Removal footprint:** **If removed, gross baseline: 2 whole files / 316 lines**. | 🟢 | 🟢 |
| AP-05 | Opt-in Editor GPU-crash/Aftermath mode with native breadcrumbs/markers, crash-data collection and persistence, shader/debug identity, bounded completion and required deployment. Excludes extra incident-management UI/workflows.<br>**Current use:** Optional, required capability: GPU-crash mode serves any retained scene. Native breadcrumbs/markers, dump writing, source/symbol identity and collection completion remain needed even after incident UI removal.<br>**Removal footprint:** **Net savings: unproven.** Measured shared/replacement scope: **15 files / 2,070 lines**; these are not all deletable. | 🟢, protected | 🟢, protected |
| AP-06 | Developer command-line CVar overrides in the application hosts. A No leaves explicit launch settings and retained Editor controls.<br>**Removal footprint:** **If removed, gross baseline: 2 whole files / 72 lines**. | 🟢 | 🟢 |
| AP-07 | Extra post-crash incident UI/catalog/reporting and automatic analysis/recovery. This removal excludes breadcrumb/marker sidecars, matched debug metadata, essential dump writing and bounded native collection completion.<br>**Delivery:** The extra managed incident workflow was retired. Native persistence, marker sidecars and bounded completion still need matched fault qualification.<br>**Removal footprint:** **Net savings: unproven.** Measured shared/replacement scope: **10 files / 1,725 lines**; these are not all deletable. | ⚫ | ⚫ |

Startup, shutdown, process/task settlement, capture completion and lifetime ordering remain work to own. Three task resources or several coordinators should be justified by their actual lifetimes, rather than removed merely because they look similar.

### Application hosts: additional decisions

| ID | Keep this capability or mechanism? | Precise removal boundary / retained behavior | Recommendation | Portfolio reason | Your answer |
| --- | --- | --- | --- | --- | --- |
| AP-08 | **Ordinary BMP viewport screenshots**<br>**Removal footprint:** **If removed, gross baseline: 9 whole files / 528 lines**. | Retain the ordinary viewport screenshot route under AP-02. Keep one ordinary capture route; Reference EXR/statistics/checkpoint writers are unnecessary for screenshots. | 🟢 | [reviewer usability](../Goals.md#review-and-transfer): one usable evidence/export path earns scope; Reference artifacts do not follow from it. | 🟢 |
| AP-09 | **Explicit Editor restart for startup-only settings**<br>**Removal footprint:** **If removed, gross baseline: 0 whole files / 0 lines** + **11 lines in 1 shared file**. | ⚫ means close/relaunch manually. Trace setting/capture callers before removing `Restart` or Core process relaunch; LA-13 removes Launcher self-rebuild/restart only. | 🟢 | [debugging evidence](../References.md#nvidia-production-studies): required capture startup changes are distinct from Launcher self-rebuilding. | 🟢 |
| AP-10 | **Persisted adapter/startup preferences**<br>**Removal footprint:** **If removed, gross baseline: 0 whole files / 0 lines** + **3 lines in 1 shared file**. | Retain persisted adapter/startup preferences alongside effect persistence under AP-04. Keep their fields and ownership explicit, validate saved selections against currently available adapters/capabilities, and provide clear launch overrides and reset behavior. Persisted preferences must not defeat an explicit Launcher selection. | 🟢 | [reviewer usability](../Goals.md#review-and-transfer): preserve chosen startup preferences while keeping explicit launch settings authoritative and unsupported saved choices understandable. | 🟢 |
| AP-11 | **CPU render-thread mode and frame-lead diagnostic controls**<br>**Removal footprint:** **Net savings: unproven.** Measured shared/replacement scope: **19 files / 2,041 lines**; these are not all deletable. | Remove the runtime/developer selectors r.ThreadedRenderer and r.RenderPipelineDepth, their UI/CLI/CVar exposure and otherwise unused alternate-mode branches. Retain one explicit production CPU rendering/frame-lead policy with a separate game thread and separate render thread (threaded rendering stays enabled), bounded in-flight work, synchronization, shutdown and resource lifetime. This does not remove multiple GPU queues or cross-queue synchronization. Verify the retained policy before retiring diagnostic alternatives; the whole measured shared scope is not deletable. Fixed policy must preserve parallel worker jobs and game/render overlap; removing selectable modes never authorizes a single-threaded production path. | ⚫ | [product scope](../Goals.md#product-scope): your selected scope uses one owned production execution policy without optional CPU scheduling/frame-lead controls; preserve the real-time frame and GPU lifetime requirements. | ⚫ |

The [ordinary capture writer](../../Engine/Application/Private/Editor/Capture/ViewportCaptureWriter.cpp) uses BMP. The [texture cooker](../../Tools/Cooking/TextureCooker/Private/SourceLoading/ExrTextureSource.cpp) uses TinyEXR for EXR source textures. Trace [Editor restart](../../Engine/Application/Private/Editor/Host/EditorApplication.cpp) and [settings persistence](../../Engine/Application/Private/RenderingSettings/EngineRenderingSettingsPersistence.cpp) separately from Launcher bootstrap behavior.

The baseline 1,482-line GPU-crash persistence/input area is mixed responsibility. Its size does not authorize removing required dumps, markers, shader identity or completion waits. The explicit diagnostic boundary below remains authoritative.

## GameFramework and scene runtime

Owner: [Engine/GameFramework](../../Engine/GameFramework).

Shared runtime scene ownership supports map loading, selected Editor edits and basic animated demonstrations. It is not a public gameplay SDK or a platform for other developers to add systems.

**Protected engine architecture: a separate game thread and a separate render thread, with explicit ownership, bounded frame lead, safe publication/handoff and GPU resource retirement.** GF-06/GF-08 simplify internal scheduling/loading while retaining parallel worker work; GF-09/GF-15 simplify world/resource ownership with data-oriented storage and safe concurrent consumers. None permits collapsing the engine onto one thread, blocking both frame lanes on asset I/O, or sharing mutable world state unsafely. AP-11 removes selectable diagnostic modes; the fixed production path keeps threaded rendering enabled.

Each scene-bearing Showcase level loads one cooked manifest. Modern Sponza uses the base atrium with Curtains and CesiumMan exercises animation.

| ID | Keep this capability? | Current recommendation | Your answer |
| --- | --- | --- | --- |
| GF-01 | Basic skeletal animation: imported skeletons/clips, simple playback and skinning for CesiumMan. Keep required animated geometry and ray-tracing updates; no general animation-authoring framework.<br>**Current use:** Content: CesiumMan has one skin and one linear TRS clip. Removing skeletal playback affects the selected movement demonstrations; native import/runtime qualification is still separate.<br>**Removal footprint:** **If removed, gross baseline: 42 whole files / 3,355 lines**. | 🟢, basic | 🟢, basic |
| GF-02 | Morph targets, morph weights and their animation/import/cook/GPU paths. Remove without removing skeletal skinning.<br>**Current use:** No retained input: the retained glTF/GLB sources have zero morph-target primitives/weight animation; both Bistro FBXs declare no Shape geometry. This supports the accepted cut without retiring CesiumMan skeletal animation.<br>**Removal footprint:** **If removed, gross baseline: 8 whole files / 355 lines**. | ⚫ | ⚫ |
| GF-03 | Imported material variants and runtime variant selection. A ⚫ affects importer/cooked data, world views and Editor controls.<br>**Current use:** No retained input: no retained glTF/GLB has KHR_materials_variants mappings; FBX import does not provide this variant feature. Editor selection is still a retained capability, so this is unused by supplied content, not automatically dead code.<br>**Removal footprint:** **If removed, gross baseline: 11 whole files / 421 lines**. | 🟢 | 🟢 |
| GF-04 | Asynchronous in-process scene switching and cancellation, with an explicit empty/loading failure state. GF-09 removes whole-world transaction staging and previous-world rollback; minimal safe publication and resource retirement remain.<br>**Removal footprint:** **Net savings: unproven.** Measured shared/replacement scope: **16 files / 1,460 lines**; these are not all deletable. | 🟢 | 🟢; switch in-process, no previous-world rollback |
| GF-05 | The existing typed ECS/component-storage scene representation. A ⚫ means designing a simpler scene representation, not deleting scene identity or Editor functionality.<br>**Removal footprint:** **Net savings: unproven.** Measured shared/replacement scope: **10 files / 543 lines**; these are not all deletable. | 🟢; keep **current typed ECS**, narrowed | 🟢 |
| GF-06 | **Existing world-system scheduling/orchestration machinery**, reviewed for removal of needless complexity. Retain parallel transforms, animation and extraction with data-oriented worker ranges and separate game/render ownership. The removal targets the mechanism, never parallel execution.<br>**Removal footprint:** **Net savings: unproven.** Measured shared/replacement scope: **8 files / 617 lines**; these are not all deletable. | ⚫*; simplify orchestration, preserve parallel world jobs | ⚫; remove complexity, retain parallel execution |
| GF-07 | Explicit authored instance groups and renderer-facing instance batching inputs. This is separate from automatically batching meshes in RE-07.<br>**Current use:** No retained input for authored groups: none of the retained glTF sources uses EXT_mesh_gpu_instancing; FBX import emits ordinary mesh instances. Repeated nodes and RE-07 automatic batching are separate. Retention needs a deliberate authored-group example.<br>**Removal footprint:** **Net savings: unproven.** Measured shared/replacement scope: **17 files / 1,143 lines**; these are not all deletable. | 🟢 | 🟢 |

Keep scene/material identity, selected edits, stable read/publication boundaries and one-way render extraction. Basic skeletal animation is retained; morph deformation is removed. Preserve skeleton/clip loading, pose evaluation, skin weights/joint palettes, GPU skinning, previous-frame data and geometry/acceleration-structure updates required by the real-time path tracer. Do not delete shared animation/skinning code with morph-only code.

The intended scope is basic clip playback and movement demonstrations, not blend trees, animation graphs, retargeting, IK, timeline tooling or general animation authoring. Do not add these during cleanup. CesiumMan is the retained skeletal animation example under PR-11.

GF-06 removes unnecessary scheduling machinery while preserving parallel data-oriented world jobs; earlier serial/narrow-parallelism wording is superseded by your concurrency clarification. Separate game/render threads, asynchronous loading, Renderer tasks and GPU queues under RH-04 remain required.

### GameFramework: additional decisions

| ID | Keep this capability or mechanism? | Precise removal boundary / retained behavior | Recommendation | Portfolio reason | Your answer |
| --- | --- | --- | --- | --- | --- |
| GF-08 | **Cross-pool per-asset read/decode pipeline**<br>**Delivered.** Two bounded worker ranges map and decode assets in the same jobs. Game-thread installation waits for native settlement of both ranges.<br>**Net reduction:** 133 maintained lines (141 physical) across the complete intake change, including the shared reader and the save caller. | Retain asynchronous parallel asset work, one scene-wide decoded-allocation budget, pinned published inputs, deterministic game-thread publication and physical settlement after cancellation. [GF-08 load evidence](#gf-08-load-evidence). | ⚫; simpler coordinator, parallel asset work | [performance](../Goals.md#software-and-analysis) | ⚫; remove cross-pool mechanism, retain parallel loading |
| GF-09 | **Transactional replacement-world staging**<br>**Removal footprint:** **Net savings: unproven.** Measured shared/replacement scope: **7 files / 397 lines**; these are not all deletable. | Remove the whole-world transaction/staging machinery and rollback-to-previous-world guarantee. Keep in-process switching with a simple loading/empty state: validate prepared input where possible, stop publishing the old world, settle outstanding CPU readers and retire renderer/GPU references safely, then install the new level. A failed/cancelled installation may remain in the explicit empty/loading state with an error; it must not expose a partial world or dangling render data. Minimal handoff synchronization remains; no replacement transaction framework. Quiesce only consumers of the retiring world/generation at the required handoff; keep independent workers and the game/render loading-frame loop running. Do not stop the whole scheduler or add an engine-wide per-frame drain. | ⚫; simple load/unload lifecycle | [ownership](../Goals.md#north-star): your simplification removes whole-world rollback while preserving explicit failure states, thread handoff and resource lifetime. | ⚫; no whole-world rollback |
| GF-10 | **Immutable Editor world read view**<br>**Removal footprint:** **Net savings: unproven.** Measured shared/replacement scope: **4 files / 293 lines**; these are not all deletable. | Keep one publication authority and safe borrowed read lifetime. The current incremental path still clones previous storage; GF-16 separately decides that copying mechanism. | 🟢 | [ownership](../Goals.md#north-star): protect consumer lifetime while separately questioning the copying mechanism. | 🟢 |
| GF-11 | **Incremental world-to-renderer identity/resource publication**<br>**Removal footprint:** **Net savings: unproven.** Measured shared/replacement scope: **21 files / 1,130 lines**; these are not all deletable. | ⚫ implies rebuilding/resending more scene data. Keep the narrow protocol for scene replacement, edits and animation; no public gameplay extension API is needed. | 🟢 | [performance](../Goals.md#software-and-analysis): large scenes need stable identity and bounded update work. | 🟢 |
| GF-12 | **Fixed text level-document parser and writer**<br>**Current use:** Content/workflow: all ten retained maps are .level documents. Removing the parser/writer requires an explicit replacement for startup, composition and the approved saved properties.<br>**Removal footprint:** **Net savings: unproven.** Measured shared/replacement scope: **17 files / 1,092 lines**; these are not all deletable. | Greatly simplify the existing fixed text format and its parser/writer around one prepared scene reference and explicitly supported camera, lighting, sky and saved object-override fields. Use one small schema, direct parsing/writing and narrow validation; remove generic dispatch, duplicate intermediate models and unused grammar. Preserve ED-22/ED-23 maintainer saves, reload/reset, useful parse errors and path/identity checks. Do not introduce a second format or a new serialization framework merely to move code. Parse/save through the owning async operation where appropriate; no global world lock or blocked render thread for persistence. | 🟢; substantially simplify existing schema/parser | [ownership](../Goals.md#north-star): one small explicit schema can be owned; a format rewrite is not a free saving. | 🟢; greatly simplify |
| GF-13 | **Runtime Ozz offline animation/skeleton construction**<br>SceneCooker prepares the Ozz skeleton and animation archives. GameFramework loads and samples them with per-work contexts. | Keep cooked-only loading, threaded pose evaluation, current and previous joint palettes and RT geometry updates. Animation archive version 8 stores full-width TRS keys. Recook CesiumMan when promoting the matching products. | Cook-time Ozz, runtime playback | Basic skeletal motion avoids runtime track construction. | Delivered. Selected-product replay remains in the product queue. |
| GF-14 | **Multi-source level composition** | Each scene-bearing Showcase level cooks one source into one scene manifest. The offline composition path and acquisition parent chains are retired. | Retire composition | One source per scene-bearing level | Retired |
| GF-15 | **Shared scene resource stores**<br>**Current use:** Workflow: retained map loading/render extraction use resource stores. Removal is a representation/ownership rewrite of live resources, not retirement of unused assets.<br>**Removal footprint:** **Net savings: unproven.** Measured shared/replacement scope: **16 files / 651 lines**; these are not all deletable. | Remove the shared cross-scene resource-store abstraction. Let the active level own bounded mesh/material/texture resource collections and publish stable references to the render thread. Preserve reuse within that level: repeated mesh instances reference one resource rather than duplicate full geometry/material data. Unload only after CPU consumers and GPU references settle. Measure Modern Sponza/Bistro memory and loading; removing a store does not remove resource storage or render lifetime ownership. Preserve data-oriented collections, per-range access and concurrent read/prepare work. Level ownership must not become one global resource lock or serial resource creation loop. | ⚫*; level-owned resources | [performance](../Goals.md#software-and-analysis): preserve real reuse instead of inflating per-instance data. | ⚫; remove shared stores |
| GF-16 | **Whole-storage copying during Editor read-view publication**<br>**Removal footprint:** **Net code savings: unproven (0 whole files booked).** One copy-expression line changes; the other 158 owner lines are not the saving. | Keep immutable read lifetime under GF-10; narrow whole-storage copying after measuring changed-property/camera and large-scene costs. Prefer a small immutable publication with stable resource references where proven smaller. Preserve game/render thread separation, one publication authority and reader settlement; do not replace copies with racing mutable shared state or add a speculative cache framework. Preserve worker range extraction and cache-aware read layouts while reducing copies; no mutable shared snapshot or serialized Editor/render access. | ⚫*; immutable views, narrow copying | [performance](../Goals.md#software-and-analysis): measure the full snapshot copy independently of dirty-field refresh and read safety. | ⚫*; follow recommendation |

The [read-view publisher](../../Engine/GameFramework/Private/World/GameWorldPublication.cpp) reuses the immutable row collections for unchanged entity types. It copies a changed collection before replacing rows so previous views remain valid. Measurement of changed-collection costs on heavy maps remains open under GF-16.

The GameFramework footprint pass reduced the maintained source from 8,442 to 8,184 lines across the module and removed six net files, measured against `7f6e93f38`. The [level session](../../Engine/GameFramework/Private/Level/LevelSession.cpp) keeps the current target identity and reads its publication phase from GameWorld. The [lighting section](../../Engine/GameFramework/Private/Level/Parsing/LightingSection.cpp) owns the fixed fields used by both the reader and writer. [World simulation](../../Engine/GameFramework/Private/World/Systems/GameWorldSystems.cpp) borrows transform work under the entity iteration scope, with mesh extraction still dependent on transform completion.

The retained scene path uses bounded parallel cooked loading, level-owned resources, immutable read views and incremental Renderer publication. Keep the existing renderer-facing contracts through release qualification. D3D12 and Vulkan image replay and heavy-map responsiveness remain product validation work.

Sources: [scene loading](../../Engine/GameFramework/Private/Level/Loading/SceneLoadRun.cpp), [world publication](../../Engine/GameFramework/Private/World/GameWorldPublication.cpp), [render extraction](../../Engine/GameFramework/Private/World/Extraction/RenderFrameSubmissionExtractor.cpp), [cooked animation reader](../../Engine/GameFramework/Private/Assets/Loaders/AnimationAssetLoader.cpp), [cooked skeleton reader](../../Engine/GameFramework/Private/Assets/Loaders/SkeletonAssetLoader.cpp), [offline animation preparation](../../Tools/Cooking/SceneCooker/Private/Animations/CookedAnimationAssetBuilder.cpp).

GF-02 removes morphs; GF-06 simplifies per-frame world-system orchestration without removing parallel jobs; GF-08 replaces cross-pool handoffs with bounded parallel loading. None removes skeletal playback, GPU queues, renderer threading or all asynchronous work. `AnimationPreviewBaker`/`AnimationPreviewEvaluator` serve retained animation despite their names; they are not merely the removed mesh-preview panel.

The private ECS uses `Destroy` and slot reuse in mesh/camera/light/animation construction rollback. Do not call it unused gameplay infrastructure or remove cleanup/identity checks because the Editor lacks Delete Object.

### GF-08 load evidence

The intake change at `4f64ad653` reduced 13 files from 1,199 to 1,066 maintained lines relative to `ebbe2d837`. The loader coordinator accounts for 75 of the 133 deleted nonblank lines. This count includes the replacement code.

Optimized Windows builds compared pre-fusion `ebbe2d837` with `654ddc02a` using 21 paired runs per scene. Each sample used the same cooked inputs, a warm filesystem cache, a fresh process and one worker per scheduler lane. The median peak working set and private commit are process high-water values.

| Scene | Request to CPU publication (ms) | Peak working set (MiB) | Peak private commit (MiB) |
| --- | ---: | ---: | ---: |
| CesiumMan | 4.85 → 4.78 | 9.64 → 9.52 | 2.37 → 2.39 |
| Sponza | 72.18 → 66.78 | 24.54 → 24.42 | 16.93 → 16.90 |
| Modern Sponza | 337.96 → 238.93 | 266.39 → 266.29 | 258.91 → 258.93 |
| Bistro Exterior | 776.19 → 613.71 | 562.49 → 576.14 | 557.18 → 557.38 |

All four scenes matched the CPU publication signature and passed the preset median, p90, memory and game-thread pump limits. On Modern Sponza, both workers reached the held read and decode points. Five supersessions each during mapped read, mesh decode and partial installation published only the replacement. Read and decode retained the load until both workers settled, then reached replacement publication within 5.3 ms of release. The partial-installation test reached replacement publication within 29 ms of the superseding request. Exclusive publication access succeeded after every cancellation. The incremental scene cook preserved all four manifests.

A second comparison applied only the 13-file intake change to the pre-fusion build. It passed the same limits and reduced median CPU publication time by 30% on Modern Sponza and 23% on Bistro Exterior. Bistro peaked at about 14 MiB more resident memory in both comparisons, with private commit within 0.2 MiB.

This closes the GF-08 loader reduction and its CPU qualification. Native D3D12/Vulkan image replay and in-renderer responsiveness belong to product qualification. [Local method, raw results and reproduction](../../build/gf8/REPORT.md).

## RHI

The [protected concurrency/data-oriented contract](#protected-concurrency-and-data-oriented-architecture) applies to every row in this section. Removing a capability never authorizes serializing its retained neighbors or deleting their worker/context ownership, publication or retirement rules.

Owner: [Engine/RHI](../../Engine/RHI). Current scope: 352 files / 35,329 lines.

Your owned graphics systems implementation and an important code-review subject. Reviewers exercise it through supplied scenes and API options; they do not need a native SDK installation to run the bundle.

| ID | Keep this capability? | Current recommendation | Your answer |
| --- | --- | --- | --- |
| RH-01 | Personally owned D3D12 backend.<br>**Concurrency boundary:** Keep concurrent D3D12 recording with owned contexts/allocators, queue submission and fence-governed retirement.<br>**Removal footprint:** **If removed, gross baseline: 106 whole files / 12,113 lines**. | 🟢 | 🟢 |
| RH-02 | Personally owned Vulkan backend with independent qualification. A No also removes otherwise unused Vulkan compiler, SDK and deployment paths.<br>**Concurrency boundary:** Keep concurrent Vulkan recording with thread-owned command pools/contexts, queue synchronization and deferred lifetime.<br>**Removal footprint:** **If removed, gross baseline: 114 whole files / 15,217 lines**. | 🟢 | 🟢 |
| RH-03 | PTLAS and its vendor-specific command/resource/capability path. Standard BLAS/TLAS remains a separate retained requirement.<br>**Concurrency boundary:** PTLAS retirement removes only its exclusive work; preserve standard BLAS/TLAS parallel preparation/recording, async build dependencies and shared synchronization.<br>**Removal footprint:** **If removed, gross baseline: 23 whole files / 2,017 lines**. | ⚫ | ⚫ |
| RH-04 | Multiple native queue types and the submission, dependencies, synchronization and retirement needed to use them. Keep applicable async-compute support without inventing extra workloads.<br>**Concurrency boundary:** Keep multiple GPU queues and overlap where independent; preserve queue ownership, explicit dependencies and CPU recording parallelism. No single-queue or global-lock replacement.<br>**Removal footprint:** **Net savings: unproven.** Measured shared/replacement scope: **14 files / 1,380 lines**; these are not all deletable. | 🟢 | 🟢 |
| RH-05 | RenderDoc capture integration in the application. A No can still allow external/manual captures.<br>**Concurrency boundary:** Capture integration must respect recording/submission ownership; optional capture must not force ordinary frames onto a serial recording path.<br>**Removal footprint:** **If removed, gross baseline: 1 whole files / 157 lines**. | 🟢 | 🟢 |
| RH-06 | PIX capture integration in the application. This is separate from PIX event markers.<br>**Concurrency boundary:** Keep capture startup/recording affinity and ordinary concurrent command work; capture tooling does not replace native synchronization.<br>**Removal footprint:** **If removed, gross baseline: 1 whole files / 179 lines**. | 🟢 | 🟢 |
| RH-07 | PIX marker/runtime support for non-Shipping D3D12 profiling.<br>**Concurrency boundary:** Keep per-context/thread marker ordering and storage lifetime without a global marker lock serializing command recording.<br>**Removal footprint:** **Net savings: unproven.** Measured shared/replacement scope: **14 files / 1,718 lines**; these are not all deletable. | 🟢 | 🟢 |
| RH-08 | Shader-target enumeration and its supported compiler/contracts mappings. Retain rather than narrowing to only the selected runtime targets.<br>**Concurrency boundary:** Keep immutable shader-target mappings available to parallel compilation/reflection consumers; no new global mutable compiler state.<br>**Removal footprint:** **Net savings: unproven.** Measured shared/replacement scope: **4 files / 323 lines**; these are not all deletable. | 🟢 | 🟢 |
| RH-09 | Native GPU-crash breadcrumbs and semantic markers, D3D12 DRED diagnostics, supported Vulkan checkpoints, Aftermath marker resolution and required fault-data collection. Preserve readable labels and safe marker lifetime.<br>**Concurrency boundary:** Keep per-context breadcrumbs/markers, concurrent recording associations and native fault collection lifetime; simplifying incident UI must not remove diagnostic thread ownership or completion waits.<br>**Removal footprint:** **Net savings: unproven.** Measured shared/replacement scope: **7 files / 1,120 lines**; these are not all deletable. | 🟢 | 🟢 |

Required: explicit resource/descriptor ownership, upload, commands, pipeline/shader ABI, native interop for retained SDKs, validation and GPU retirement. D3D12MA/VMA are already integrated. Their use does not remove your responsibility to understand allocation and lifetime policy.

Both D3D12 and Vulkan are now explicitly retained. Multi-queue support and shader-target enumeration are retained too. Qualify each API separately, including cross-queue dependencies/resource transfers and retirement after all relevant queues finish.

## Renderer

The [protected concurrency/data-oriented contract](#protected-concurrency-and-data-oriented-architecture) applies to every row in this section. Removing a capability never authorizes serializing its retained neighbors or deleting their worker/context ownership, publication or retirement rules.

Owner: [Engine/Renderer](../../Engine/Renderer). Current scope: 580 files / 33,522 lines.

The main visible portfolio result and a source-inspection subject. Approved options and debug views must work with prepared data; changing them must not require a reviewer to recompile shaders.

| ID | Keep this capability? | Current recommendation | Your answer |
| --- | --- | --- | --- |
| RE-01 | The owned frame graph, resource transitions and transient/history lifetime model. A ⚫ requires a deliberate simpler execution design.<br>**Concurrency boundary:** Preserve parallel frame-graph preparation/recording, dependency ordering and cross-queue submission; graph simplification must not flatten independent work into one serial pass list.<br>**Removal footprint:** **Net savings: unproven.** Measured shared/replacement scope: **68 files / 6,615 lines**; these are not all deletable. | 🟢 | 🟢 |
| RE-02 | Real-time path tracer as the only lighting path, including its direct/indirect lighting and shadow work.<br>**Removal footprint:** **If removed, gross baseline: 102 whole files / 3,827 lines**. | 🟢 | 🟢 |
| RE-03 | Owned production ReSTIR indirect-lighting work within the real-time path tracer. A No reduces real-time GI scope substantially.<br>**Removal footprint:** **If removed, gross baseline: 31 whole files / 1,533 lines**. | 🟢 | 🟢 |
| RE-04 | Independent Reference path tracer, its render mode, sessions, accumulation, scheduling, resources, shaders and controls. Remove completely.<br>**Removal footprint:** **If removed, gross baseline: 41 whole files / 2,897 lines** + **57 lines in 1 shared file**. | ⚫ | ⚫ |
| RE-05 | Both rasterized and ray-traced GBuffer algorithms as alternative geometry/surface-data paths feeding the same real-time path-traced lighting.<br>**Removal footprint:** **Alternative removal baselines:** raster 10 files / 713 lines; ray-traced 7 files / 268 lines. Choose one; shared GBuffer code excluded. | 🟢; keep **raster and ray-traced GBuffer** | 🟢 |
| RE-06 | TLAS refit/update policy as well as full rebuild. A No simplifies policy, with possible performance cost for movement.<br>**Removal footprint:** **Net savings: unproven.** Measured shared/replacement scope: **4 files / 456 lines**; these are not all deletable. | 🟢 | 🟢 |
| RE-07 | Automatic mesh batching in addition to explicitly authored instance groups.<br>**Concurrency boundary:** Remove only automatic grouping policy; preserve data-oriented mesh/instance packets, parallel extraction/recording and within-level geometry/material reuse.<br>**Removal footprint:** **Net savings: unproven.** Measured shared/replacement scope: **2 files / 521 lines**; these are not all deletable. | ⚫* | ⚫, subject to cost check |
| RE-08 | DLSS Super Resolution through the existing Streamline integration.<br>**Removal footprint:** **If removed, gross baseline: 8 whole files / 263 lines**. | 🟢 | 🟢 |
| RE-09 | DLSS Ray Reconstruction through the existing Streamline integration.<br>**Removal footprint:** **If removed, gross baseline: 6 whole files / 241 lines**. | 🟢 | 🟢 |
| RE-10 | The existing subsurface material/shading approximation and its dedicated outputs/debug views.<br>**Removal footprint:** **If removed, gross baseline: 1 whole files / 52 lines**. | 🟢 | 🟢 |
| RE-11 | Alpha masking, two-sided surfaces and their matching raster/ray material behavior. Removing these excludes content that needs them.<br>**Removal footprint:** **If removed, gross baseline: 1 whole files / 8 lines**. | 🟢 | 🟢 |
| RE-12 | Histogram-based automatic exposure alongside manual exposure.<br>**Removal footprint:** **If removed, gross baseline: 8 whole files / 219 lines**. | 🟢 | 🟢 |
| RE-13 | HDR/advanced output-color modes beyond explicit SDR. The HDR display branch was retired. The retained SDR path still needs matching native presentation evidence.<br>**Removal footprint:** **Net savings: unproven.** Measured shared/replacement scope: **8 files / 132 lines**; these are not all deletable. | ⚫ | ⚫ |
| RE-14 | Vignette and chromatic aberration. Their settings and shader branches were retired. Current image qualification is owned by Renderer.<br>**Removal footprint:** **If removed, gross baseline: 12 whole files / 198 lines**. | ⚫ | ⚫ |
| RE-15 | Broad material/GBuffer/lighting visualization modes, rather than only a few final-image views.<br>**Removal footprint:** **Net savings: unproven.** Measured shared/replacement scope: **15 files / 367 lines**; these are not all deletable. | 🟢 | 🟢 |

All Renderer decisions are now recorded. Keep the owned frame graph, both GBuffer algorithms, production ReSTIR indirect lighting, TLAS refit, DLSS Super Resolution/Ray Reconstruction, subsurface shading, alpha/two-sided semantics, automatic/manual exposure and useful visualizations. Both GBuffer algorithms feed the same real-time lighting path; they do not restore another lighting renderer.

Remove Reference (RE-04), HDR display/advanced output modes (RE-13), vignette and chromatic aberration (RE-14). RE-07 accepts removing optional automatic mesh batching subject to the representative-workload cost check; preserve explicit instance groups under GF-07. PTLAS removal remains RH-03.

Subsurface retention covers admitted material fields, import/cooking, runtime layouts, shader evaluation and dedicated outputs/debug views. It does not automatically select any particular subsurface demonstration scene or expand the existing approximation into a new scattering model.

## Shader assets and rendering data

Owner: [Engine/Assets/Shaders](../../Engine/Assets/Shaders). Current scope: 136 HLSL/include files, 6,933 physical lines. This is a source/data area rather than a separately composed engine module.

You author and compile shaders; reviewers run the cooked shader set and can read the matching sources. Preserve useful signal views and environments without adding a reviewer shader-development workflow.

| ID | Keep this capability? | Current recommendation | Your answer |
| --- | --- | --- | --- |
| SH-01 | Both inline ray-query and ray-tracing pipeline shader paths where the retained frame requires them. A ⚫ requires choosing and adapting a tracing path.<br>**Current use:** Workflow/runtime: the retained ray-traced GBuffer registers both inline-query compute and ray-generation pipeline shaders. No source scene uniquely requires both; removal means choosing/adapting a rendering execution path, not removing unused asset files.<br>**Removal footprint:** **Alternative removal baselines:** inline-specific sources 2 files / 63 lines; pipeline-specific files 25 files / 1,510 lines. Pass adaptation/net saving unproven. | 🟢; keep **inline queries and RT pipelines** where consumed | 🟢 |
| SH-02 | Wireframe and GPU-scene instance visualization in addition to material/lighting signal views.<br>**Current use:** Optional runtime use: Editor View Mode exposes Wireframe and GPU Scene Instances for loaded retained scenes. These have a real UI consumer but are not source-format requirements; removing them loses those inspection modes.<br>**Removal footprint:** **If removed, gross baseline: 4 whole files / 68 lines**. | 🟢 | 🟢 |
| SH-03 | Multiple built-in sky/environment images beyond one neutral diagnostic environment and one presentation environment.<br>**Current use:** Mixed: the default cook references only evening_road_01_puresky_4k.exr. The other three built-in EXRs have no retained level/default-cook reference found. Existing 🟢 preserves the capability; it does not establish that all four images are in use.<br>**Removal footprint:** **Current code savings: 0 files / 0 lines.** Binary environment assets, not code: four local built-in EXRs exist; choosing two may retire two asset files after reference checks. No code-line saving booked. | 🟢 | 🟢 |

All three Shader assets/rendering data items are accepted as 🟢: retain both tracing mechanisms where required, wireframe/GPU-scene visualization, and the existing collection of built-in sky/environment images. This does not reverse feature removals already decided in other modules.

Shader removals follow the recorded cuts: morph deformation GF-02, PTLAS RH-03 and display effects RE-13/RE-14. Preserve both GBuffer paths under RE-05 and subsurface shader/data/debug support under RE-10. Keep shared material semantics and host/shader layout checks. Remove the Reference-specific shader tree and registrations under RE-04. Shared transport/material/math includes remain only where retained real-time consumers need them; trace transitive use before retiring code.

## Core

The [protected concurrency/data-oriented contract](#protected-concurrency-and-data-oriented-architecture) applies to every row in this section. Removing a capability never authorizes serializing its retained neighbors or deleting their worker/context ownership, publication or retirement rules.

Owner: [Engine/Core](../../Engine/Core).

Shared foundations support your iteration and both applications. The target is clear internal contracts and useful diagnostics, with no general-purpose library distribution or third-party compatibility promise.

| ID | Keep this capability? | Current recommendation | Your answer |
| --- | --- | --- | --- |
| CO-01 | Runtime console command/CVar registration and execution, including the Editor console consumer.<br>**Removal footprint:** **Net savings: unproven.** Measured shared/replacement scope: **24 files / 1,780 lines**; these are not all deletable. | 🟢 | 🟢 |
| CO-02 | Named/category-based logging beyond simple process output.<br>**Removal footprint:** **Net savings: unproven.** Measured shared/replacement scope: **4 files / 265 lines**; these are not all deletable. | 🟢 | 🟢 |
| CO-03 | Reusable event/subscription infrastructure rather than direct callbacks at every boundary. A ⚫ requires replacing all actual subscriptions.<br>**Removal footprint:** **Net savings: unproven.** Measured shared/replacement scope: **4 files / 215 lines**; these are not all deletable. | 🟢 | 🟢 |
| CO-04 | A reusable Core child-process supervision service. A No moves or replaces a capability still required by retained Launcher/tools.<br>**Removal footprint:** **Net savings: unproven.** Measured shared/replacement scope: **18 files / 1,289 lines**; these are not all deletable. | 🟢 | 🟢 |

File/path/JSON/hash/math/time primitives still follow actual consumers. File-set publication and reader lifetime are not cosmetic scaffolding: simplify only with an equivalent accepted-output guarantee. Remove unused public utilities and forwarding layers as normal cleanup after the scope choices.

### Core: additional decisions

| ID | Keep this capability or mechanism? | Precise removal boundary / retained behavior | Recommendation | Portfolio reason | Your answer |
| --- | --- | --- | --- | --- | --- |
| CO-05 | **Unused non-Windows OS fallback branches**<br>**Removal footprint:** **If removed, gross baseline: 0 whole files / 0 lines** + **49 lines in 9 shared files**. | Remove unused OS branches such as XDG/HOME state-root discovery. Keep the supported Windows failure behavior. This is a small cleanup, not a platform rewrite or major saving. | ⚫ | [product scope](../Goals.md#product-scope): the selected engine is Windows-only; this is a small support-surface cleanup. | ⚫; follow recommendation |
| CO-06 | **Core-owned engine/project/cooked-layout discovery**<br>**Removal footprint:** **Net savings: unproven.** Measured shared/replacement scope: **23 files / 1,128 lines**; these are not all deletable. | Consider host/product-owned roots passed into actual consumers, retaining one shared layout contract. Remove duplicate discovery/authority, not merely relocate 969 lines of path implementation. This requires a concrete smaller design first. | ⚫* | [code ownership/style](../References.md#code-style): product policy should have one appropriate owner; prove a smaller design before moving it. | ⚫*; follow recommendation, prove smaller root ownership first |

Do not count Core's entire Files/Process/Paths areas as removable scaffolding. Retained consumers need UTF-8/native argument conversion, bounded reads, atomic publication, child cancellation/settlement, relocatable read-only content and writable user state. LA-26 governs the readiness handoff in [ChildProcessWindowsReadiness](../../Engine/Core/Private/Process/Windows/ChildProcessWindowsReadiness.cpp); removing post-crash observation does not retire it. [File-set publication](../../Engine/Core/Public/Files/FileSetPublication.h) already explicitly excludes journal replay, so a hypothetical recovery framework is not available deletion credit.

The Core cleanup keeps the accepted contracts in CO-01 through CO-04 and removes the remaining non-Windows Core logging branches under CO-05. Showcase hosts share the initialized workspace with their consumers, including the Editor shader action. Keep shared layout discovery under CO-06 until a smaller replacement accounts for Launcher, product startup, the cookers and per-user paths together.

## Platform

Owner: [Engine/Platform](../../Engine/Platform). Current scope: 25 files / 1,749 lines.

Reviewer-facing window/input behavior must work without setup; you own its implementation. Retain the chosen Windows, DPI, focus and input-routing behavior rather than expanding platform coverage.

| ID | Keep this capability? | Current recommendation | Your answer |
| --- | --- | --- | --- |
| PL-01 | The current SDL3 window/input backend with owned Sparkle adapters. A No is a platform rewrite, not automatic code reduction.<br>**Removal footprint:** **Net savings: unproven.** Measured shared/replacement scope: **25 files / 1,783 lines**; these are not all deletable. | 🟢 | 🟢 |
| PL-02 | Both windowed and borderless presentation modes.<br>**Removal footprint:** **Net savings: unproven.** Measured shared/replacement scope: **3 files / 300 lines**; these are not all deletable. | 🟢 | 🟢 |
| PL-03 | Layered/deferred input routing for Editor UI and viewport ownership. A No replaces that routing with a simpler explicit design.<br>**Removal footprint:** **Net savings: unproven.** Measured shared/replacement scope: **14 files / 1,057 lines**; these are not all deletable. | 🟢 | 🟢 |

Keyboard/mouse camera control, focus-loss cancellation, pointer release and correct DPI/resize behavior remain requirements of the selected modes. No controller, VR or Linux work is being added by this checklist.

### Platform: narrower review

The 1,749-line Platform adapter serves the selected Windows applications. ED-17 owns the custom title-bar/hit-test choice across Editor and Platform; do not ask for a contradictory second answer here.

| ID | Keep this capability or mechanism? | Precise removal boundary / retained behavior | Recommendation | Portfolio reason | Your answer |
| --- | --- | --- | --- | --- | --- |
| PL-04 | **Immediate and deferred delivery in fixed input layers**<br>**Removal footprint:** **Net savings: unproven.** Measured shared/replacement scope: **4 files / 448 lines**; these are not all deletable. | No needs a proven simpler delivery contract for UI, camera and system observers. Preserve releases on focus/routing changes and the layered/deferred behavior accepted under PL-03. The current API is already fixed-purpose, not a plugin input stack. | 🟢 | [reviewer usability](../Goals.md#review-and-transfer): retained UI/camera interaction needs coherent routing and cancellation. | 🟢 |

Source: [InputSystem contract](../../Engine/Platform/Public/Input/InputSystem.h). No controller/VR/plugin input subsystem was found here to retire. Do not invent one as a scope-cut candidate.

## SourceImporters

Owner: [Tools/Import/SourceImporters](../../Tools/Import/SourceImporters). Current scope: 79 files / 5,003 lines. [Source dispatch](../../Tools/Import/SourceImporters/Private/SourceSceneImporter.cpp) admits glTF/GLB and Assimp FBX.

Maintainer tooling for acquiring/preparing the retained content. Reviewers consume cooked scenes; they can inspect the import code but are not expected to supply assets or run converters.

| ID | Keep this capability? | Current recommendation | Your answer |
| --- | --- | --- | --- |
| IM-01 | glTF/GLB scene import through cgltf, with the material/geometry subset chosen for Sparkle.<br>**Current use:** Content: nine unique glTF/GLB sources feed CornellBox, Sponza, both Modern Sponza maps, CesiumMan, LPSHead, DamagedHelmet and ABeautifulGame. Removing this route breaks their source preparation.<br>**Removal footprint:** **If removed, gross baseline: 47 whole files / 3,336 lines**. | 🟢 | 🟢 |
| IM-02 | **Static FBX import**<br>Keep the Assimp route for BistroExterior and BistroInteriorWine, including external textures, authored cameras and lights, and coordinate and unit conversion. CesiumMan uses glTF for skeletal animation. | Retain static FBX | Retain static FBX |
| IM-03 | PLY import for Stanford scan content.<br>**Current use:** No retained input: none of the agreed 11 maps resolves to PLY. PLY-only support is selected for removal under RV-05, superseding the earlier keep answer. Shared Assimp remains needed for FBX.<br>**Removal footprint:** **If removed, gross baseline: 2 whole files / 37 lines**. | ⚫ | ⚫; superseded by RV-05, remove PLY import |
| IM-04 | Importing source-authored cameras, rather than authoring supported cameras in level files/Editor.<br>**Current use:** Content: Modern Sponza base has six perspective camera nodes; each Bistro FBX declares a camera. Removal loses source-authored viewpoints, even though level files also contain startup cameras.<br>**Removal footprint:** **If removed, gross baseline: 8 whole files / 247 lines**. | 🟢 | 🟢 |
| IM-05 | Importing source-authored lights, rather than authoring all retained lights in level files/Editor.<br>**Current use:** Content: Modern Sponza base has 24 light nodes and BistroExterior declares a light. Removal drops authored lighting, not just unused metadata.<br>**Removal footprint:** **If removed, gross baseline: 6 whole files / 342 lines**. | 🟢 | 🟢 |

Retain source-authored cameras and lights through cooking and runtime loading under SC-01. The format-specific readers feed one checked, owned scene value to the parallel scene and texture cook workers.

Animation, morph and variant import follow GF-01, GF-02 and GF-03. Both Bistro levels use FBX. Preserve the tangent, coordinate, unit and material interpretation their inputs require.

### SourceImporters: additional decisions

**CesiumMan preservation (IM-08/IM-09).** The retained unnamed clip at source index 0 passed authored TRS and model-space skinning checks through the prepared archive. Threaded DevelopmentEditor Game playback qualified on D3D12 and Vulkan with the raster and ray-traced G-buffers. The selected product still needs its build and package replay. [CesiumMan preservation receipt](../../build/validation/portfolio-reduction/cesiumman-narrowing-1206/REPORT.md)

The glTF geometry area measured 1,562 lines and the Assimp/FBX adapters measured 1,931 lines. The live glTF admission and animation conversion measured 598 and 430 lines before the CesiumMan narrowing. Necessary tangent frames, skeleton transforms and source interpretation remain even when their source files are individually small.

| ID | Keep this capability or mechanism? | Precise removal boundary / retained behavior | Recommendation | Portfolio reason | Your answer |
| --- | --- | --- | --- | --- | --- |
| IM-06 | **FBX embedded-texture extraction/cache/TGA encoding**<br>**Delivered:** Native imports confirmed that the retained FBXs need no embedded payloads. Bistro resolves external DDS textures.<br>**Removal footprint:** **Gross baseline: 2 whole files / 232 lines**. | Require external texture files for retained FBX assets. Reject embedded payloads during admission. | ⚫* | [product scope](../Goals.md#product-scope): support the actual retained FBX inputs rather than all possible embedded payload forms. | ⚫; remove embedded extraction/cache/TGA encoding |
| IM-07 | **Missing-tangent generation and tangent-frame remapping**<br>**Current use:** Content: DamagedHelmet and all 15 ABeautifulGame primitives have normal maps without authored tangents, selecting the glTF generation path. FBX separately requests Assimp tangent generation. Removing shared generation without replacement can break retained normal mapping.<br>**Removal footprint:** **If removed, gross baseline: 7 whole files / 541 lines**. | ⚫ requires consistently preprocessed source meshes and visual checks. Keep the MikkTSpace-backed path needed for correct normal mapping; it is not just optional importer polish. | 🟢 | [product scope](../Goals.md#product-scope): correct normal mapping is part of content-to-pixel evidence, not cosmetic import tooling. | 🟢 |
| IM-08 | **STEP and CUBICSPLINE source animation curves** | The selected CesiumMan clip admits LINEAR TRS. Spherical rotation behavior and parallel preparation remain. The selected clip rejects unsupported interpolation. | Remove unused curve modes | CesiumMan supplies the retained skeletal motion. | Delivered |
| IM-09 | **Import and cook every source animation clip** | Scene cook and texture discovery share the recipe for CesiumMan’s unnamed clip at index 0 and require all 57 channels. Only the selected clip is converted. | Select the required clip | The scene publishes one qualified animation. | Delivered |

The glTF and FBX importers admit perspective cameras. glTF rejects unsupported projection forms and infinite far planes at import. SceneCooker writes the perspective kind and the authored camera data.

The PLY adapter and embedded FBX extraction are retired. Assimp FBX retains checked static scene import and externally referenced material textures. The glTF geometry importer generates MikkTSpace tangent frames for normal-mapped meshes that need them. [FBX admission and material conversion](../../Tools/Import/SourceImporters/Private/Fbx/FbxImporter.cpp) · [glTF mesh conversion](../../Tools/Import/SourceImporters/Private/Gltf/Geometry/GltfMeshGeometryExtractor.cpp)

[Admission and texture receipt](../../build/validation/portfolio-reduction/sourceimporters-stage-1/REPORT.md) · [Conversion and rendering receipt](../../build/validation/portfolio-reduction/sourceimporters-stage-3/REPORT.md) · [Cleanup and invalid-input receipt](../../build/validation/portfolio-reduction/sourceimporters-cleanup/REPORT.md)

## AssetCooker

Owner: [Tools/Cooking/AssetCooker](../../Tools/Cooking/AssetCooker). Current scope: 19 files / 1,423 lines.

The AssetCooker supports maintainer iteration and scene preparation.

| ID | Keep this capability? | Current recommendation | Your answer |
| --- | --- | --- | --- |
| AC-01 | Incremental cooking with source/output identity checks, rather than always recooking the full selection.<br>**Current use:** Workflow: retained asset/texture cooks use source/output identity to reuse accepted products. Removing this changes repeat-cook behavior for your actual scene set; it is not reviewer runtime code.<br>**Removal footprint:** **Net savings: unproven.** Measured shared/replacement scope: **4 files / 432 lines**; these are not all deletable. | 🟢 | 🟢 |
| AC-02 | Bounded parallel asset/texture preparation. Parallel preparation is protected; any future mechanism cut requires a parallel replacement.<br>**Current use:** Workflow: asset/texture preparation uses bounded parallel work. Bistro and Modern Sponza make this relevant to your iteration; retain its independent work decomposition while simplifying ownership.<br>**Removal footprint:** **Net savings: unproven.** Measured shared/replacement scope: **6 files / 524 lines**; these are not all deletable. | 🟢 | 🟢 |
| AC-03 | Additional fine-grained category/subset controls inside AssetCooker beyond the retained selected-content workflow. Keep the selected-content commands used by the Showcase batch.<br>**Current use:** Active shared interface: The Showcase content batch calls cook-textures and cook-assets. No additional unused subset interface was established. The recorded ⚫ must not delete these endpoints without replacing their retained callers; AC-04/AC-05 isolate narrower extras.<br>**Removal footprint:** **Net savings: unproven.** Measured shared/replacement scope: **7 files / 285 lines**; these are not all deletable. | ⚫ | ⚫ |

Retain one explicit selected-content plan, useful diagnostics and reliable publication. The small batch entry point uses that plan through the existing tools.

### AssetCooker: additional decisions

| ID | Keep this capability or mechanism? | Precise removal boundary / retained behavior | Recommendation | Portfolio reason | Your answer |
| --- | --- | --- | --- | --- | --- |
| AC-04 | **General multi-project/ALL/positional cook CLI**<br>**Current use:** The Showcase batch selects the editor tool profile and passes the workspace root to both AssetCooker commands. Showcase selection comes from the fixed workspace layout and its level catalog.<br>**Removal footprint:** **Net savings: unproven.** Measured shared/replacement scope: **2 files / 462 lines**; these are not all deletable. | Showcase is the sole supported user project across all simplification decisions. Use a small explicit CLI for that product; retire multi-project/ALL/discovery and permissive positional argument variants. Preserve the profile and workspace inputs used by the Showcase batch. Engine assets, shared shader domains and standalone Launcher are internal boundaries, not additional user projects. Keep per-scene selection and bounded parallel work within Showcase. | ⚫ | [product scope](../Goals.md#product-scope): Showcase is the only product; remove unused CLI generality. | ⚫; Showcase is the only project |
| AC-05 | **AssetCooker-owned shader-cook orchestration**<br>**Current use:** The Showcase batch invokes ShaderCompiler before the asset and texture cooks. Editor invokes the same tool for shader reload. AssetCooker exposes only the selected scene asset and texture cooks.<br>**Removal footprint:** **If removed, gross baseline: 1 whole files / 24 lines**. | Make AssetCooker own scene/mesh/material/texture preparation and keep the Showcase batch responsible for sequencing the full cook. Verify no retained caller loses its complete cook. | ⚫*; keep **batch sequencing** | [ownership](../Goals.md#north-star): one cook sequencer can replace duplicate orchestration while retaining Cook All. | ⚫*; Showcase batch sequences ShaderCompiler |
| AC-06 | **Supervised TextureCooker child-process stage**<br>**Current use:** Workflow: AssetCooker produces texture requests and supervises TextureCooker for retained scene/default textures. Removal changes an active process boundary and requires an in-process equivalent; it does not retire texture cooking.<br>**Removal footprint:** **Net savings: unproven.** Measured shared/replacement scope: **3 files / 129 lines**; these are not all deletable. | ⚫ implies in-process composition while TX-04's standalone tool still exists. Keep the existing shared request format and process boundary unless a smaller measured design justifies changing it. Keep the process boundary with bounded parallel texture work and asynchronous supervision; one child process is not one worker. | 🟢; keep **TextureCooker child process** | [ownership](../Goals.md#north-star): a real process boundary and one request contract can be clearer than a second in-process integration. | 🟢; follow recommendation, keep supervised TextureCooker |
| AC-07 | **Extension-probing scene-source resolver**<br>**Current use:** Content/workflow: every retained nonempty .level currently names extensionless scene assets. Removing extension probing requires writing their precise .gltf/.glb/.fbx identities and updating source resolution together.<br>**Removal footprint:** **If removed, gross baseline: 0 whole files / 0 lines** + **35 lines in 1 shared file**. | Use one explicit catalog source path per retained scene asset. Preserve stable scene identity, relocatable paths and rejection of ambiguous/escaping input; update all level/cook/acquisition consumers together. | ⚫*; keep **explicit source paths with extensions** | [ownership](../Goals.md#north-star): explicit curated source paths reduce hidden selection policy and ambiguity. | ⚫*; follow recommendation, explicit source extensions |

AC-07 targeted the former extension-probing resolver. The current [Showcase cook plan](../../Tools/Cooking/AssetCooker/Private/Planning/ShowcaseCookPlan.cpp) admits explicit source paths from the level catalog and derives stable cooked scene identities. Each AssetCooker invocation selects one stage.

Sources: [AssetCooker CLI](../../Tools/Cooking/AssetCooker/Private/Cli/AssetCookerCli.cpp), [Showcase content cook](../../Projects/Showcase/CookContent.bat), [texture stage](../../Tools/Cooking/AssetCooker/Private/Cooking/CookTextures.cpp). The Showcase content batch owns the complete cook sequence.

Scene preparation records imported files and referenced texture sources in the same input snapshot. Changes to either invalidate the scene receipt. Texture cooking still checks request discovery inputs independently from image contents so it can reuse the request list when an image changes. Both stages check staged and reused products before publication.

The DevelopmentEditor qualification verified staged Launcher Cook All, unchanged repeats and accepted-output preservation. [AssetCooker delivery record](../../build/validation/portfolio-reduction/assetcooker-stage-1-qualification/REPORT.md)

## SceneCooker

Owner: [Tools/Cooking/SceneCooker](../../Tools/Cooking/SceneCooker). Current scope: 28 files / 1,341 lines.

Maintainer pipeline library whose output supplies runtime cameras, lights, instances and animation. Keep its data contract understandable; reviewers do not operate it directly.

| ID | Keep this capability? | Current recommendation | Your answer |
| --- | --- | --- | --- |
| SC-01 | Metadata for whichever imported cameras/lights you retain, rather than cooking only mesh/material instances. A ⚫ must be reconciled with IM-04/IM-05.<br>**Current use:** Content: cameras/lights from the Modern Sponza base and Bistro sources feed scene metadata. Dropping metadata conflicts with IM-04/IM-05 and loses those authored scene properties.<br>**Removal footprint:** **If removed, gross baseline: 4 whole files / 133 lines**. | 🟢 | 🟢, required by imported cameras/lights |
| SC-02 | SceneCooker as a distinct cohesive library boundary within the content pipeline. A No merges its retained responsibility into the consuming cooker.<br>**Current use:** Workflow: every retained nonempty scene passes through this library to produce runtime scene records. A merge changes ownership of used code; it does not eliminate scene preparation.<br>**Removal footprint:** **Net savings: unproven.** Measured shared/replacement scope: **30 files / 1,430 lines**; these are not all deletable. | 🟢 | 🟢 |

Keep skeleton/animation builders under GF-01; remove morph payloads under GF-02. Complete scene generations, content identity and acceptance stay protected even if scene content becomes much simpler.

### SceneCooker: additional decision

| ID | Keep this capability or mechanism? | Precise removal boundary / retained behavior | Recommendation | Portfolio reason | Your answer |
| --- | --- | --- | --- | --- | --- |
| SC-03 | **Cook-time animation curve resampling**<br>The baker and header went from 169 to 150 lines. | Pass authored translation and scale keys to Ozz. Subdivide the authored spherical rotation arcs for Ozz’s normalized interpolation. Keep joint binds, authored timing and the existing per-item cook. | Keep retained LINEAR preparation | CesiumMan qualifies through the full-width Ozz archive. | Delivered |

SceneCooker builds one manifest for staging. glTF resolves each material variant mapping to the same imported primitive index used by instances. The cooker validates that index against the manifest references. Imported instance groups come from authored glTF instancing and keep that classification in the cooked manifest.

The scene manifest uses the `SCNE` tag after removing unused camera and instance-group flags. The asset cook observes the matching tool identity and regenerates scenes after the change. Launcher and GameFramework require the current tag. Rebuild and recook selected scenes before opening them in matching products. [Manifest contract](../../Engine/GameFramework/Public/Assets/Cooked/CookedSceneManifest.h)

The DevelopmentEditor cooker generated Sponza, Modern Sponza, Cesium Man and a two-instance glTF fixture. Launcher readiness and the GameFramework decoder admitted all four. The decoder rejected the old tag and truncated data. A failed asset recook preserved all four accepted manifests. The supervised cook published 98 textures for the repository's selected content. Launcher, Editor and Game builds passed for the scene contract in `ebbe2d837`. Scene rendering on both APIs remains to be verified.

The remaining scene cook is already constrained by retained cameras/lights, instances, variants and skeletal animation. GF-13 is the single decision about moving offline Ozz construction here; SC-03 concerns the curve-conversion implementation, not a second vote on runtime construction.

## MeshCooker

Owner: [Tools/Cooking/MeshCooker](../../Tools/Cooking/MeshCooker). Current scope: 7 files / 180 lines.

Maintainer pipeline library and a focused source-inspection boundary. Reviewers require prepared static/skinned meshes, not a mesh-conversion UI or SDK.

| ID | Keep this capability? | Current recommendation | Your answer |
| --- | --- | --- | --- |
| MC-01 | A separate MeshCooker library with a narrow checked mesh-writing contract. A No merges the responsibility; it does not remove mesh cooking.<br>**Current use:** Workflow: all ten nonempty retained levels require cooked mesh data. Removing this library boundary merges used functionality; the mesh validation/writing responsibility remains.<br>**Removal footprint:** **Net savings: unproven.** Measured shared/replacement scope: **7 files / 377 lines**; these are not all deletable. | 🟢 | 🟢 |

Static vertex/index/layout validity remains essential. Keep skeletal/skinning payload support under GF-01 and remove morph payload support under GF-02. This small library is not a large saving merely because it has its own folder.

## MaterialCooker

Owner: [Tools/Cooking/MaterialCooker](../../Tools/Cooking/MaterialCooker). Current scope: 8 files / 302 lines.

Maintainer pipeline library that preserves material meaning through to the demonstrated pixel. Reviewer controls operate on admitted runtime data rather than recooking source materials.

MaterialCooker writes one record per imported material. Cooked references and typed texture requests share a source- and policy-qualified identity. Each material reference carries its UV transform, address modes and strength. AssetCooker deduplicates requests after the scene workers settle, and SceneCooker publishes materials with the scene. The current material format uses the `MATL` tag. Older material files require recooking. [Cooked material contract](../../Engine/GameFramework/Public/Assets/Cooked/CookedMaterialAsset.h) · [Local delivery evidence](../../build/validation/portfolio-reduction/materialcooker-stage0/Cleanup.md)

| ID | Keep this capability? | Current recommendation | Your answer |
| --- | --- | --- | --- |
| MA-01 | A separate MaterialCooker library that carries admitted material semantics and texture references into runtime data.<br>**Current use:** Workflow: every retained nonempty scene has materials; their texture requests feed TextureCooker. Removing the library boundary does not remove material semantics or referenced textures.<br>**Removal footprint:** **Net savings: unproven.** Measured shared/replacement scope: **8 files / 434 lines**; these are not all deletable. | 🟢 | 🟢 |

Variant support follows GF-03 and subsurface support follows RE-10. Do not vote separately to remove their cooked representation while retaining the same runtime feature. Base PBR, alpha semantics, texture interpretation and raster/ray agreement remain correctness work.

## TextureCooker

Owner: [Tools/Cooking/TextureCooker](../../Tools/Cooking/TextureCooker). Current scope: 28 files / 1,877 lines. TextureCooker delivery is complete.

The standalone `cook-request-file` command reads the shared unversioned texture request list. It admits PNG and TGA through stb, JPEG through WIC, DDS through DirectXTex, and EXR through TinyEXR. Automatic requests use RGBA32F. Manual requests can opt into unsigned BC6H and retry with RGBA32F if the compression quality check fails. Compatible DDS requests preserve the source mip payloads.

TextureCooker resolves each source once for path validation and decode. The bounded worker batch stages complete `.stex` files and logs prepared source filenames. Core publishes after the batch settles. In the supervised path, TextureCooker publishes into private scratch and AssetCooker commits the final products and their dependency records. The Renderer reads the accepted textures. [Request command](../../Tools/Cooking/TextureCooker/Private/App/TextureCookerApplication.cpp) · [Processing](../../Tools/Cooking/TextureCooker/Private/Processing/TextureProcessor.cpp) · [AssetCooker publication](../../Tools/Cooking/AssetCooker/Private/Cooking/TextureCookPublication.cpp)

| ID | Keep this capability? | Current recommendation | Your answer |
| --- | --- | --- | --- |
| TX-01 | GPU block-compressed cooked textures and the associated offline processing.<br>**Current use:** Content/workflow: Bistro source metadata references DDS; retained PNG/JPEG materials also enter the block-compressed cook path. Removing compression changes actual GPU texture products, memory and preparation, not just unused input support.<br>**Removal footprint:** **Net savings: unproven.** Measured shared/replacement scope: **1 files / 402 lines**; these are not all deletable. | 🟢 | 🟢 |
| TX-02 | HDR texture inputs for lighting and environment work.<br>**Current use:** The engine default sky and Cornell Box use EXR. The Bistro download includes a Radiance sky outside the selected cook requests. Radiance `.hdr` and `.hdri` admission is retired. | Keep EXR for HDR inputs | 🟢 |
| TX-04 | A standalone TextureCooker executable, in addition to AssetCooker orchestration and shared texture contracts.<br>**Current use:** Workflow: AssetCooker launches this executable through cook-request-file for retained textures. It is an actively connected tool, although the reviewer bundle does not need to run it.<br>**Removal footprint:** **Net savings: unproven.** Measured shared/replacement scope: **5 files / 233 lines**; these are not all deletable. | 🟢 | 🟢 |

Correct sRGB/linear handling, normal-map processing, mip generation, dimensions and source/output identity remain requirements for admitted textures. Remove a decoder/dependency only after checking retained source and embedded textures. A ⚫ to HDR display, or removing the Reference renderer, does not justify dropping EXR environment/texture inputs needed by the real-time path.



Preserve unsupported BasisU admission rejection and GPU BC compression, DDS, PNG/JPEG and HDR/EXR support.

### TextureCooker: additional decisions

| ID | Keep this capability or mechanism? | Precise removal boundary / retained behavior | Recommendation | Portfolio reason | Your answer |
| --- | --- | --- | --- | --- | --- |
| TX-05 | **PSD/PIC/PNM-family texture source inputs**<br>**Delivered:** PSD, PIC, PNM, PPM and PGM fail texture admission. The stb binding compiles PNG and TGA. | Retain PNG and TGA decoding and reject the retired inputs before publication. | ⚫* | [Product scope](../Goals.md#product-scope) limits texture admission to the retained inputs. | ⚫*; follow recommendation |
| TX-06 | **BMP/GIF texture source inputs through WIC**<br>**Delivered:** BMP and GIF fail texture admission. WIC receives JPEG with a checked JPEG signature. The independent BMP screenshot writer remains available. | Retain JPEG input and BMP screenshot output. | ⚫* | [Product scope](../Goals.md#product-scope) retains texture cooking and native capture. | ⚫*; follow recommendation |
| TX-07 | **Texture request-file inspection/report command**<br>**Delivered:** The retired command returns a usage error. The remaining cook command publishes valid texture output and preserves accepted output when the source is missing.<br>**Frozen removal baseline:** **2 whole files / 49 lines**. | Keep request-file cooking, validation, help and failures. | ⚫ | [Product scope](../Goals.md#product-scope) keeps the required cooking workflow. | ⚫; follow recommendation |
| TX-08 | **BC6H and floating-point HDR cooked outputs**<br>**Current use:** Mixed: automatic default/material requests leave hdrEncoding at RGBA32F; the default EXR therefore uses float output. BC6H remains selectable in manual request files, with no automatic retained producer found. Do not label both outputs required by current content.<br>**Removal footprint:** **Net savings: unproven.** Measured shared/replacement scope: **1 files / 402 lines**; these are not all deletable. | No needs one chosen quality/memory policy for retained environments. Keep an explicit fallback where compression quality is inadequate; retaining EXR input alone does not decide the GPU representation. | 🟢; default **RGBA32F**, keep **BC6H opt-in** | [performance](../Goals.md#software-and-analysis): quality/memory tradeoffs can justify both outputs; input format is a different decision. | 🟢; follow recommendation, RGBA32F default and BC6H opt-in |

Local delivery evidence covers the native texture requests, decoder admission, processing and publication, and the historical progress check. [Native request inventory](../../build/validation/portfolio-texturecooker-stage0-20261128/report.md) · [Decoder admission](../../build/validation/portfolio-reduction/texturecooker-stage-1/REPORT.md) · [Processing and publication](../../build/validation/portfolio-reduction/texturecooker-stage-2/REPORT.md) · [Cleanup](../../build/validation/portfolio-reduction/texturecooker-cleanup/REPORT.md) · [Closeout verification](../../build/validation/portfolio-reduction/texturecooker-closeout/REPORT.md)

## ShaderCompiler

Owner: [Tools/Shaders/ShaderCompiler](../../Tools/Shaders/ShaderCompiler). Current scope: 88 files / 7,113 lines.

Maintainer-only compilation, publication and symbol preparation. Reviewers can explore supported GBuffer/lighting/reconstruction modes using precompiled artifacts and inspect matching source.

| ID | Keep this capability? | Current recommendation | Your answer |
| --- | --- | --- | --- |
| CP-01 | Compiler backend selection. The Slang backend was retired in `3bfe7837a`. DXC builds HLSL for both DXIL and SPIR-V. | Keep one compiler route | Slang retirement delivered in source |
| CP-02 | Shader symbols, source correlation and the relevant native debug exports.<br>**Current use:** Workflow: optional Launcher --debug-info and GPU-debug consumers need matched shader symbols/source. Not every ordinary cook enables exports, but removal would break the retained specialist debugging capability.<br>**Removal footprint:** **If removed, gross baseline: 3 whole files / 641 lines**. | 🟢 | 🟢 |
| CP-03 | Optional stand-alone shader analysis/report/export modes beyond runtime reflection, compiler diagnostics and the symbols/source data needed by your debuggers.<br>**Baseline use:** ShaderCompilerCliValidation requested the optional stats report. The retained checks exercise compilation, reflection and symbols.<br>**Removal footprint:** **If removed, gross baseline: 2 whole files / 43 lines**. | ⚫ | ⚫ |
| CP-04 | Keep one Sparkle source preparation path for mounted shader source, include expansion and invalidation. Sparkle tracks inactive authored includes and rejects them when missing.<br>**Earlier delivery:** **131 physical lines removed net.** The cook expands source and derives the dependency closure and optional debug source from one snapshot. The separate closure parser and forwarding include resolver are retired. [Stage evidence](../../build/validation/portfolio-reduction/shadercompiler-stage-2/REPORT.md) | 🟢; keep the consolidated source preparation | 🟢; retained design accepted |

DXIL follows RH-01 and SPIR-V follows RH-02. DXC/HLSL is the current compiler route. Retain shader symbols, native
source correlation, typed host/shader ABI checks, runtime reflection and transactional publication. ShaderMake
dispatches bounded parallel compilation. The cook holds one result per distinct producer and verifies each registration
against it. The runtime and debug writers consume that same batch. Each cook captures authored source once per path
across the Engine and Showcase mounts. Dependency selection and debug export use that snapshot. The cook checks captured
files after compilation before
publishing. [Compiler batch](../../Tools/Shaders/ShaderCompiler/Private/Cooking/Compilation/ShaderCompileBatch.cpp) · [Source preparation](../../Tools/Shaders/ShaderCompiler/Private/Compiler/ShaderSourcePreprocessor.cpp)

The CLI validation script passed full and selective cooks, serial and parallel output equality, invalid selectors and debug export for 33 DXIL and 33 SPIR-V jobs. A focused check exercised shared producer results and same-hash inputs with different bytes. Native debugger correlation remains a separate qualification check. [CLI validation](../../Tools/Shaders/ShaderCompiler/ValidateShaderCompilerCli.cmake)

#### Shared compiler results measurement

The shared batch and its callers reduced 11 files from 1,026 to 964 physical lines (931 to 870 nonblank) between `c0d46d3ee` and `654ddc02a`. The count includes the replacement batch, reflection validation handoff and both publication consumers. Source preprocessing has its own scope under CP-04. [Per-file source diff](../../build/validation/shader-sharing/footprint.txt)

The optimized DevelopmentEditor cook used the unchanged 33-shader Showcase catalog, DXIL SM 6.6 and SPIR-V 1.6, and up to eight ShaderMake workers per target. The control restores a per-registration result array on the same binary and producer selection. Cold starts with empty cooked output. Warm repeats the full cook against existing output and still compiles the entire catalog. Changed-include appends a comment to the fixture copy of `/Engine/Common/Math.hlsli` and uses `--changed`.

The table reports per-mode medians from three paired runs without sampled competing builds. The other three pairs overlapped native compilation and remain in the local receipt. Values run from per-registration copies to shared results. Memory is process-tree peak commit.

| Cook | Producers | Wall time (s) | Peak commit (MiB) |
| --- | ---: | ---: | ---: |
| Cold | 66 → 66 | 17.11 → 19.88 | 687.69 → 692.31 |
| Warm | 66 → 66 | 16.79 → 18.64 | 693.06 → 691.87 |
| Changed include | 36 → 36 | 17.71 → 17.03 | 691.82 → 691.61 |

Every catalog job had a distinct compiler input for the tested configuration. The cold samples were slower with shared results, while warm and changed-include wall times varied across pairs. The comparison establishes no wall-time or peak-memory savings for this catalog.

The edited include invalidated both targets for exactly 18 shader types. The incremental map, library and dependency manifest matched a clean full cook of the edited source byte for byte. A failing include cook preserved the accepted output. A separate two-registration fixture reduced four producers to two, retained all four debug receipts and matched the separately compiled runtime files byte for byte. [Local cook measurements and validation](../../build/validation/shader-sharing/REPORT.md)

### ShaderCompiler: additional decisions

In the frozen 7,938-line baseline, cook publication is 1,524, planning 1,016, compile batching 991, and DXIL/SPIR-V/Slang reflection occupies substantial compiler code. These areas contain retained debugging and ABI work; the optional analysis folder alone is just 43 lines.

| ID | Keep this capability or mechanism? | Precise removal boundary / retained behavior | Recommendation | Portfolio reason | Your answer |
| --- | --- | --- | --- | --- | --- |
| CP-05 | **Single registered-shader compilation selector**<br>**Current use:** Optional with a caller: --shader-id is exercised by ShaderCompilerCliValidation. the Showcase batch requests a full cook, so removal affects focused manual iteration and validation, not its existing cook command.<br>**Removal footprint:** **Net savings: unproven.** Measured shared/replacement scope: **3 files / 366 lines**; these are not all deletable. | No compiles a larger selection. Keep the small useful selector; it is distinct from removing optional analysis/export UI. | 🟢 | [product scope](../Goals.md#product-scope): focused shader iteration directly serves your retained development workflow. | 🟢; follow recommendation |
| CP-06 | **Changed-source/include-closure incremental selection**<br>**Current use:** Optional with a caller: --changed is exercised by ShaderCompilerCliValidation; the Showcase batch issues an unfiltered cook. Include-closure identity also supports retained invalidation and must be separated from this optional selection interface.<br>**Removal footprint:** **Net savings: unproven.** Measured shared/replacement scope: **7 files / 673 lines**; these are not all deletable. | No falls back to broader compilation. Preserve correct invalidation and accepted-output publication; do not drop dependency tracking while claiming incremental correctness. | 🟢 | [product scope](../Goals.md#product-scope): fast iteration must still invalidate the actual dependent shaders correctly. | 🟢; follow recommendation |
| CP-07 | **Bounded parallel compiler sessions**<br>**Current use:** Workflow: bounded compiler sessions execute real shader cook jobs. This benefits preparation for both APIs; it is a maintainer throughput choice, not a requirement of a particular scene asset.<br>**Delivered footprint:** **62 physical lines removed net** across the batch and its caller and publication paths. [Cook measurements](#shared-compiler-results-measurement). The original 991-line batching inventory includes retained behavior. | Keep bounded parallel compiler sessions, one result per distinct compiler input and deterministic accepted-output publication. Keep the one-worker setting for diagnostic comparisons. | 🟢; bounded parallel sessions | [performance](../Goals.md#software-and-analysis): useful bounded iteration throughput with a serial diagnostic setting. | 🟢; bounded parallel sessions; follow recommendation |
| CP-08 | **Two symbol-export CLI routes: debug-info and debug-artifacts**<br>**Baseline use:** Launcher emitted --debug-info. The alternate route was manual. Keep the exact code, symbols and source association in the shared publisher.<br>**Removal footprint:** **Net savings: unproven.** Measured shared/replacement scope: **2 files / 260 lines**; these are not all deletable. | Keep **--debug-info** as the single public symbols switch because Launcher already uses it. Retire the separate --debug-artifacts interface after preserving its fresh-output/exact-code/source contract inside the shared publisher. Compiler, native crash mode and external debugger consumers must resolve the same matched exports. | ⚫*; keep **--debug-info** as the public route | [debugging evidence](../References.md#nvidia-production-studies): preserve matched code/symbol/source exports while consolidating optional interface duplication. | ⚫*; keep **--debug-info** as the public route; follow recommendation |
| CP-09 | **ShaderCompiler catalog/inspection CLI commands**<br>**Baseline use:** ShaderCompilerCliValidation exercised listing and inspection. The retained cook path validates the registered contracts and uses the shader-target enum.<br>**Removal footprint:** **If removed, gross baseline: 6 whole files / 170 lines**. | Remove optional command presentation after checking your automation. Preserve shader-target enumeration and its supported mappings under RH-08. | ⚫* | [product scope](../Goals.md#product-scope): optional reporting can go; target enums, contract checks and runtime reflection stay. | ⚫*; follow recommendation |
| CP-10 | **Host/shader ABI verification and runtime reflection data**<br>**Current use:** Workflow/runtime: all retained maps use compiled shader contracts and runtime parameter/reflection layouts on D3D12/Vulkan. Removing verification/data wholesale risks real host/shader mismatches; optional report UI is separate.<br>**Removal footprint:** **Net savings: unproven.** Measured shared/replacement scope: **21 files / 2,134 lines**; these are not all deletable. | No risks accepting mismatched shader layouts. Keep the real consumed contract; remove duplicate representations only after tracing Renderer/RHI consumers. | 🟢 | [debugging evidence](../References.md#nvidia-production-studies): inspectable correct shader integration is stronger evidence than fewer validation lines. | 🟢; follow recommendation |

Sources: [cook options](../../Tools/Shaders/ShaderCompiler/Private/Cli/ShaderCookOptions.cpp), [planning](../../Tools/Shaders/ShaderCompiler/Private/Cooking/Planning/ShaderCookPlanBuilder.cpp), [debug artifact writer](../../Tools/Shaders/ShaderCompiler/Private/Cooking/Publication/ShaderDebugArtifactWriter.cpp), [ABI verification](../../Tools/Shaders/ShaderCompiler/Private/Verification/ShaderParameterStructVerifier.cpp). CP-08 must follow the protected GPU-diagnostics boundary before touching manifests or identity data.

The default cook selects DXIL SM 6.6 and SPIR-V 1.6. The shader-target enum also serves focused cooks that request another supported profile. Cook selection and publication refer to the same validated shader catalog.

## ToolSupport

Owner: [Tools/Support/ToolSupport](../../Tools/Support/ToolSupport). Current scope: 18 files / 1,149 lines. Implementation of TS-01 through TS-04 is complete.

ToolSupport owns the shared tool entry, error output and artifact paths. Core owns workspace roots and child-process execution. TextureCooker resolves texture sources, ShaderCompiler owns its workspace mounts, and The Showcase batch preflights ShaderCompiler, AssetCooker and TextureCooker before cooking. AssetCooker resolves TextureCooker when the texture stage needs it.

| ID | Keep this capability? | Current recommendation | Your answer |
| --- | --- | --- | --- |
| TS-01 | Shared tool startup, error and artifact-path contracts. **Baseline review scope:** 6 files / 282 lines. | 🟢 | 🟢 |
| TS-02 | General multi-project discovery. Showcase is the single product across Core, Launcher, cookers, and CMake. Engine and Shared shader roots remain internal. **Baseline review scope:** 5 files / 524 lines. | ⚫ | ⚫ |

### ToolSupport: additional decisions

| ID | Keep this capability or mechanism? | Precise removal boundary / retained behavior | Recommendation | Portfolio reason | Your answer |
| --- | --- | --- | --- | --- | --- |
| TS-03 | **General scene-family and variant presentation metadata.** Baseline review scope: 8 files / 1,053 lines. | Keep explicit scene entries and their required asset packs. | ⚫* | Explicit scene entries support the curated [product scope](../Goals.md#product-scope). | ⚫*; follow recommendation |
| TS-04 | **Unused catalog capability and admission branches.** Baseline review scope: 6 files / 760 lines. | Keep source availability, manual-download errors, and integrity checks for retained packs. | ⚫* | The retained acquisition path reports the input required by the [product scope](../Goals.md#product-scope). | ⚫*; follow recommendation |

The [Showcase catalog contract](../../Tools/Support/ToolSupport/Public/ProjectLevelCatalog.h) feeds Launcher and AssetCooker. Prepared runtime readiness reads cooked outputs directly.

## Showcase scenes and conversion scripts

Owner: [Projects/Showcase](../../Projects/Showcase), especially [Levels.catalog](../../Projects/Showcase/Levels.catalog). Current source/script scope: 13 files, 624 physical lines; asset binaries and level data are outside those counts.

Scenes are reviewer-facing demonstrations; acquisition and conversion scripts serve you. Include each retained scene and its real dependencies in the prepared experience, with an intentional starting camera/configuration.

The catalog contains the ten selected scenes. The table below preserves the scene decisions and identifies current retained scene/conversion routes. Source suitability and redistribution status still need checking for public presentation.

| ID    | Keep this scene or scene family?                                                                                                                                                                                                                                                                                                                                                                                                                                                                                    | Current recommendation | Your answer |
|-------|---------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------|------------------------|-------------|
| PR-01 | Empty, for startup, failure handling and a minimal runtime loop.<br>**Current use:** Content: present in the catalog and as Empty.level, with zero scene-asset references. Its minimal startup role is distinct from all importer/cooker dependencies.<br>**Removal footprint:** **If removed, gross baseline: 1 whole files / 19 lines** + **7 lines in 1 shared file**. Includes text level/catalog data; binary assets excluded.                                                                                 | 🟢                     | 🟢          |
| PR-02 | CornellBox and the owned conversion needed to reproduce it, for bounded transport and lighting checks.<br>**Current use:** CornellBox.level uses the prepared CornellBox2026.glb. The converter reads the pinned publisher glTF and produces the GLB and material PNGs. The level also uses the publisher EXR sky. [Conversion recipe](../../Projects/Showcase/Assets/Meshes/CornellBox/Conversion/README.md)                                                                                                       | 🟢                     | 🟢          |
| PR-03 | Classic Sponza as a short geometry/material regression loop.<br>**Current use:** Content: Sponza.level resolves to the publisher Sponza.gltf with PNG/JPEG references. Its classic asset tree is separate from the Modern Sponza base.<br>**Removal footprint:** **If removed, gross baseline: 1 whole files / 31 lines** + **9 lines in 1 shared file**. Includes text level/catalog data; binary assets excluded.                                                                                                 | 🟢                     | 🟢          |
| PR-04 | BistroExterior as the substantial presentation/performance workload. The inspected local source is FBX.<br>**Current use:** Content: BistroExterior.level resolves to BistroExterior.fbx, referencing external DDS and declaring a camera/light. Removing its data must not delete the shared Bistro pack while InteriorWine remains.<br>**Removal footprint:** **If removed, gross baseline: 1 whole files / 19 lines** + **12 lines in 1 shared file**. Includes text level/catalog data; binary assets excluded. | 🟢                     | 🟢          |
| PR-05 | BistroInteriorWine as a second substantial scene.<br>**Current use:** Content: BistroInteriorWine.level resolves to BistroInterior_Wine.fbx with external DDS and a camera. It shares the downloaded Bistro pack with Exterior.<br>**Removal footprint:** **If removed, gross baseline: 1 whole files / 19 lines** + **12 lines in 1 shared file**. Includes text level/catalog data; binary assets excluded.                                                                                                       | 🟢                     | 🟢          |
| PR-07 | **Modern Sponza Candles**<br>Showcase uses the base scene.                                                                                                                                                                                                                                                                                                                                                                                                                                                          | Retire                 | Retired     |
| PR-08 | **Modern Sponza: Knight**<br>Retired with its FBX skeletal conversion. A Showcase conversion prepares the Modern Sponza base and Curtains as one glTF. PR-11 supplies the retained skeletal playback and qualification input.                                                                                                                                                                                                                                                                                       | Retire                 | Retired     |
| PR-11 | CesiumMan as a retained animation demonstration. Depends on GF-01.<br>**Current use:** Content: CesiumMan.level references CesiumMan.gltf, with one skin and the unnamed LINEAR TRS clip at index 0. This is the retained skeletal playback and qualification input.<br>**Removal footprint:** **If removed, gross baseline: 1 whole files / 20 lines** + **9 lines in 1 shared file**. Includes text level/catalog data; binary assets excluded.                                                                   | 🟢                     | 🟢          |
| PR-12 | LPSHead and its conversion scripts as a dedicated material/subsurface demonstration.<br>**Current use:** Content: LPSHead.level references LPSHead.glb and a JPEG texture. The source OBJ conversion remains its reproducibility route; this does not require PLY.<br>**Removal footprint:** **If removed, gross baseline: 5 whole files / 232 lines** + **10 lines in 1 shared file**. Includes text level/catalog data; binary assets excluded.                                                                   | 🟢                     | 🟢          |
| PR-15 | DamagedHelmet as an additional material example.<br>**Current use:** Content: DamagedHelmet.level references its glTF/JPEG inputs and needs missing-tangent generation for its normal map. Its preparation path remains selected.<br>**Removal footprint:** **If removed, gross baseline: 1 whole files / 20 lines** + **9 lines in 1 shared file**. Includes text level/catalog data; binary assets excluded.                                                                                                      | 🟢                     | 🟢          |
| PR-16 | ABeautifulGame as another scene/content route.<br>**Current use:** Content: ABeautifulGame.level references glTF/JPEG inputs with normal-mapped primitives missing tangents. Source transmission/volume declarations do not by themselves prove complete runtime support.<br>**Removal footprint:** **If removed, gross baseline: 1 whole files / 20 lines** + **9 lines in 1 shared file**. Includes text level/catalog data; binary assets excluded.                                                              | 🟢                     | 🟢          |

Modern Sponza uses the base atrium with Curtains. PR-11 retains CesiumMan as the skeletal animation example. Keep the conversions required by CornellBox and LPSHead.

Any future Stanford readmission requires a reproducible supported non-PLY route. PLY import is selected for removal under IM-03/RV-05.

A ⚫ removes the associated level/catalog/thumbnail/acquisition/conversion obligations when unused. It does not authorize deleting unrelated local downloads or captures. Removing a scene does not automatically retire a rendering algorithm still needed by another scene.

## CMake and repository automation

Owners are [CMake](../../CMake) and root/module build files. The hosted source-check workflow, batch style wrapper and optional sanitizer configuration have been removed.

The workspace supports native builds, local runtime staging, cook tools and selected-scene preparation. Shipping Editor and Shipping Game remain available for local performance work. The release publisher was retired.

| ID | Keep this capability? | Current recommendation | Your answer |
| --- | --- | --- | --- |
| BU-01 | Shared/DLL builds for Sparkle engine modules, private per-module PCHs and efficient incremental iteration.<br>**Current use:** Sparkle engine targets are shared libraries. Dependencies and helpers retain static and object linkage where needed. Exports, deployment and incremental behavior remain in build qualification. | 🟢, DLL only | 🟢, DLL only |
| BU-02 | Rider as the only supported maintainer IDE, with one proven Windows toolchain/project workflow. Use the shared Rider CMake presets.<br>**Current use:** Workflow/target: installed Rider 2026.1.2 includes CMake support introduced as Beta in 2026.1. Use the CMake project model. The isolated candidate at `973ffd4e6` recorded Rider navigation, builds and source breakpoints. The [rebased native receipt](../../build/validation/portfolio-reduction/buildpackaging-stage1/live-20261206/REPORT.md) tracks the current source identity; matched timing still gates adoption.<br>**Removal footprint:** **Current code savings: 0 files / 0 lines.** Rider-only is a support policy: dropping exclusivity does not remove current code. IDE-only branch cuts are LA-04, not additional savings here. | 🟢; keep **Rider direct CMake** | 🟢, Rider only |
| BU-03 | Standalone Launcher configure/build, independent of the full engine build.<br>**Current use:** Workflow: the separate Launcher CMake entry point exists and supports preparing Launcher without configuring the engine suite. It is a maintainer path, not a scene-format dependency.<br>**Removal footprint:** **Net savings: unproven.** Measured shared/replacement scope: **1 files / 34 lines**; these are not all deletable. | 🟢 | 🟢 |
| BU-06 | Your refinable local style tooling and focused source checks. Hosted GitHub automation is removed under BU-11. No broad external-contributor build matrix or reviewer test setup is required.<br>**Current use:** Workflow: repository style tooling and existing source checks inspect the maintained code. No scene requires a formatter at runtime; removal would discard your requested code-quality workflow.<br>**Removal footprint:** **If removed, gross baseline: 6 whole files / 329 lines**. | 🟢 | - |

### Maintainer development workflow

Rider is the intended IDE. Use the source workspace for dependency and asset sync, native builds, shader and content cooking, and debugging.

Keep Sparkle engine modules as DLLs with explicit exports, consistent ABI/CRT use, owned allocation/global-state boundaries and correct runtime staging. Retain private target/module PCHs and explicit includes; narrow dependencies so private edits do not rebuild unrelated modules. No-change builds should avoid unnecessary compilation, relinking, recooking and deployment. Verify private-source edits, public-header edits, shader edits and dependency changes separately, including the invalidation each genuinely requires. Bound compilation concurrency and PCH creation rather than applying conflicting flags indiscriminately. No measured speedup or automatic DLL hot-reload feature is claimed by this decision.

BU-01 removes the alternate static Sparkle engine variant, not every STATIC/OBJECT library in CMake. Upstream libraries, cooker helpers and shader registration carriers may still need those forms. Preserve required exported contracts and registration behavior for the single shared-engine configuration.

### Windows build route

Rider opens the CMake project directly. The suite and standalone Launcher use clang-cl, lld-link, Ninja Multi-Config and shared engine libraries. Ninja schedules up to 16 compile jobs and two link jobs. Configure from a fresh build tree and supply the matching x64 Windows SDK, Microsoft STL/CRT and Qt kit. Keep all six build profiles, private PCHs, dependent static and object targets, and configuration-correct runtime deployment. DXC builds both runtime shader targets. [Maintainer setup](../Engineering.md#rider-on-windows)

Verify Rider profile selection, build, deployment and native source breakpoints for Launcher, Editor and Game. Compare cold, no-op, one-file, public-header, PCH and link propagation with the frozen timing protocol. Verify Native Clean for the selected route and preserve source caches and cooked outputs. [Maintainer preparation](#reviewer-delivery-and-maintainer-preparation)

### Build and automation decisions

Retain the workspace cook tools, standalone Launcher, both graphics APIs, native GPU diagnostics, parallel execution and PowerShell style tooling.

| ID | Keep this capability or mechanism? | Precise removal boundary / retained behavior | Recommendation | Portfolio reason | Your answer |
| --- | --- | --- | --- | --- | --- |
| BU-09 | **Unused build-feature combination matrix**<br>**Current use:** Optional combinations plus real composition: standalone Launcher and intentional debug/capture modes use build switches. No map requires every speculative combination; remove only combinations outside the retained product/debug contract.<br>**Removal footprint:** **Net savings: unproven.** Measured shared/replacement scope: **5 files / 197 lines**; these are not all deletable. | Retire unused optional-subsystem combinations. Preserve composition switches needed by BU-03 and intentional capture/crash-debug modes, plus both retained APIs. Do not replace a matrix with duplicated build policy. | ⚫*; keep **suite, standalone Launcher and intentional diagnostics** | [product scope](../Goals.md#product-scope): qualify real products and diagnostic modes, not speculative subsystem combinations. | ⚫ |
| BU-10 | **Batch wrapper around PowerShell code-style tooling**<br>**Delivery:** The batch wrapper was retired. CMake/CodeStyle.ps1 is the maintained local entry point.<br>**Removal footprint:** **If removed, gross baseline: 1 whole files / 49 lines**. | Use one documented PowerShell/Rider external-tool command, updating callers. Keep the formatter, project-specific style rules and your ability to refine them under BU-06. Only a small wrapper is at issue. | ⚫*; keep **PowerShell style entry point** | [code ownership/style](../References.md#code-style): keep refinable style rules through one supported entry point; tiny direct savings. | ⚫ |
| BU-11 | **Existing lightweight GitHub source checks**<br>**Delivery:** The hosted source-check workflow is absent. Local PowerShell style checks remain available.<br>**Removal footprint:** **If removed, gross baseline: 1 whole files / 41 lines**. | Remove the GitHub source-check workflow and its exclusive automation hooks. Retain local PowerShell/Rider formatting and refinable project style rules under BU-06. This removes automatic hosted checks; no replacement CI matrix is requested. | ⚫ | [product scope](../Goals.md#product-scope): your decision removes hosted source-check automation while retaining your local maintainer style workflow. | ⚫ |
| BU-12 | **Optional native sanitizer build support**<br>**Delivery:** The optional sanitizer build setting and helper are absent. Normal build profiles and native diagnostics remain in scope.<br>**Removal footprint:** **If removed, gross baseline: 1 whole files / 28 lines**. | Remove the optional sanitizer build flag, configuration helper and otherwise unused sanitizer-specific options/callers. Keep normal debug builds, native symbols/PDBs, compiler errors, GPU validation, breadcrumbs and crash-debugging support. This does not alter production thread ownership, worker execution or synchronization. | ⚫ | [product scope](../Goals.md#product-scope): your decision removes this optional instrumentation mode; the retained native/GPU diagnostic and concurrency contracts remain required. | ⚫ |

[workspace features](../../CMake/Workspace/Features.cmake), [local style entry point](../../CMake/CodeStyle.ps1).

## Third-party integration maintenance

Owner: [ThirdParty](../../ThirdParty), with runtime semantic adapters in their consuming modules.

You maintain the selected integrations and understand their Sparkle contracts. Reviewers receive required runtime payloads/notices, while optional external debugging tools keep separate prerequisites.

| ID | Keep this policy/capability? | Current recommendation | Your answer |
| --- | --- | --- | --- |
| TP-01 | Use the already integrated libraries for logging, JSON, processes, tasks, windows/input, UI, allocation and shader compilation, while owning Sparkle's contracts and policy. A ⚫ implies selectively replacing those integrations.<br>**Current use:** Workflow/runtime: retained applications, import/cook/shader paths and both APIs have real library consumers. CesiumMan retains Ozz; FBX retains Assimp. Remove dependencies only after each last consumer disappears.<br>**Removal footprint:** **Net savings: unproven.** Measured shared/replacement scope: **41 files / 6,214 lines**; these are not all deletable. | 🟢 | 🟢 |
| TP-02 | Keep upstream patches and forks whose behavior retained workflows require. The current patch files cover Assimp, cgltf, enkiTS, Ozz, ShaderMake and VMA. Retiring a patch requires an equivalent or removing the dependent capability. | 🟢* | 🟢; retain required maintained patches/forks |

Keep ozz for retained basic skeletal animation and Assimp for the retained static Bistro FBX routes. Further dependency retirement follows the last real consumer; SDK payloads retire after their actual integrations disappear. TP-05 now explicitly reviews the native NVAPI provider; prove its complete last-consumer closure before retiring SDK acquisition or headers. Keep Aftermath, Streamline and native DRED separate. Bindings and patches count as first-party understanding/maintenance regardless of their folder.

### Third-party maintenance: additional decisions

| ID | Keep this capability or mechanism? | Precise removal boundary / retained behavior | Recommendation | Portfolio reason | Your answer |
| --- | --- | --- | --- | --- | --- |
| TP-03 | **Project-maintained enkiTS runtime patch surface**<br>**Current use:** Workflow/runtime: Launcher, content loading, frame execution and preparation still call the task runtime. Entire-fork removal is not supported by the current consumer graph; audit extensions individually.<br>**Removal footprint:** **Net savings: unproven.** Measured shared/replacement scope: **3 files / 790 lines**; these are not all deletable. | Re-audit each extension against remaining Launcher, loading, frame and shutdown consumers. Retire only extensions whose last consumer disappears; retained completion, failure and native-argument lifetime contracts must have a proven replacement. Do not promise the whole fork can go. Remove only unused fork extensions; retain task dependencies, range jobs, cancellation/settlement and parallel consumers across engine/tools. Scheduler removal is not this decision. | ⚫* | [ownership](../Goals.md#north-star): own every retained scheduler extension and retire only proven unused obligations. | ⚫*; follow recommendation, retire only unused extensions |
| TP-04 | **Pinned Slang debug/source-correlation patches** | Retired with the Slang integration in `3bfe7837a`. DXC supplies the retained debug exports. | Follow CP-01 and CP-02 | [Debugging evidence](../References.md#nvidia-production-studies) | Patch retirement delivered in source |
| TP-05 | **Native NVAPI ray-tracing provider and SDK integration**<br>**Delivery:** The PTLAS-specific provider and NVAPI SDK integration were retired. The remaining standard acceleration and diagnostic paths qualify with the final RHI candidate.<br>**Removal footprint:** **If removed, gross baseline: 3 whole files / 315 lines**. | The inspected provider exposes PTLAS capabilities/building. Retire it and the SDK only after checking all remaining native, shader and build consumers. Standard DXR, Aftermath/DRED, Streamline/DLSS and generic NVIDIA tool launch remain separate. | ⚫* | [product scope](../Goals.md#product-scope): the selected PTLAS cut should retire its exclusive dependencies, not other NVIDIA SDKs. | ⚫*; follow recommendation, verify last consumers before retiring PTLAS-specific NVAPI |

Maintained patches count toward the code Sparkle maintains. Upstream feature scope and build costs are separate measurements. [enkiTS integration](../../ThirdParty/enkits/Dependency.cmake) · [Runtime patch](../../ThirdParty/enkits/Patches/enkiTS-sparkle-runtime.patch) · [ShaderMake compiler contract patch](../../ThirdParty/shadermake/Patches/ShaderMakeCompilerContract.patch)

## Documentation and future scope

Owners: [Docs](..), source instructions, build/cook documentation and dependency notices.

Write a short runtime walkthrough and code-architecture entry point for reviewers, plus precise development/build/cook guidance for you. Avoid contributor onboarding and generic engine-consumer documentation.

| ID | Keep this commitment? | Current recommendation | Your answer |
| --- | --- | --- | --- |
| DO-01 | Require three complete case narratives before delivering the selected engine. Recommend finishing the reviewer walkthrough and inspectable architecture first; case narratives can draw on that work.<br>**Removal footprint:** **Current code savings: 0 files / 0 lines.** Delivery prerequisite/case-writing policy only; no implemented engine subsystem is removed by relaxing it. | ⚫ | - |
| DO-02 | Treat optional future rendering/SDK/neural features as current development prerequisites. Recommend keeping them outside the current reviewer delivery unless separately selected.<br>**Removal footprint:** **Current code savings: 0 files / 0 lines.** Future-feature requirement policy only; unimplemented research does not provide current deletion savings. | ⚫ | - |

The already chosen direction remains: Sparkle is the main piece, every retained first-party responsibility must be understood, and separate experiment repositories come after cleanup. Preserve the useful professional/role references and current correctness limitations. Remove completed diaries, duplicate policy and obsolete feature instructions as their owners change.

### Documentation: additional decision

| ID | Keep this capability or mechanism? | Precise removal boundary / retained behavior | Recommendation | Portfolio reason | Your answer |
| --- | --- | --- | --- | --- | --- |
| DO-03 | **Permanent detailed cleanup worksheet after delivery**<br>**Removal footprint:** **Current code savings: 0 files / 0 lines.** Documentation-only worksheet retirement; a compact accepted-scope record must replace it. No runtime/source-code saving booked. | Once choices are implemented, keep a compact accepted-scope record and the actual architecture/data-flow entry point; retire completed action detail. Do not erase unresolved decisions or required ownership explanations. | ⚫ | [reviewer usability](../Goals.md#review-and-transfer): durable architecture guidance should replace completed planning detail. | - |

## Larger cuts that would reopen earlier decisions

These rows preserve the disposition of the earlier larger-cut review. RV-01 records the selected Launcher change. RV-02 through RV-04 retain their named capabilities.

| ID | Keep this earlier commitment? | What No would buy and cost | Recommendation | Portfolio reason | Your answer |
| --- | --- | --- | --- | --- | --- |
| RV-01 | **Launcher developer workflows.** Quick Start retains scene acquisition and diagnostic launch under LA-14. The maintainer owns build through Rider and dependency Sync, content cook and Clean through batch commands. | Retire the developer workflow pages | ⚫ | Reviewer delivery and direct Rider iteration | ⚫ |
| RV-02 | **In-process Editor map switching**<br>**Removal footprint:** **Net savings: unproven.** Measured shared/replacement scope: **16 files / 1,460 lines**; these are not all deletable. | Retain in-process Editor map switching under ED-10/GF-04. Apply GF-09's simple loading/empty failure-state lifecycle without previous-world rollback. Preserve asynchronous parallel loading, responsive UI, separate game/render threads and safe publication/retirement; one-scene-per-process is not selected. | 🟢; keep **in-process map switching** | [product scope](../Goals.md#product-scope): useful inspection behavior, with a larger simplification available only if you accept relaunching. | 🟢 |
| RV-03 | **Current typed ECS scene implementation**<br>**Removal footprint:** **Net savings: unproven.** Measured shared/replacement scope: **10 files / 543 lines**; these are not all deletable. | Retain the existing typed ECS/component-storage representation and improve its ownership and data-oriented layout. Simplify scheduling/orchestration while preserving parallel component ranges and game/render ownership. A representation rewrite or monolithic serial scene object is not selected. | 🟢; keep **current typed ECS**, narrowed | [ownership](../Goals.md#north-star): narrow existing responsibilities before undertaking a representation rewrite. | 🟢 |
| RV-04 | **In-repository static FBX pipeline** | Retain Assimp for both Bistro meshes and their external textures, materials, transforms, cameras and lights. | Retain | Both Bistro levels require static FBX. | Retain |
| RV-05 | **PLY source import without a retained PLY scene**<br>**Current use:** No retained input: the agreed 11 maps contain no PLY source reference and Stanford is retired. Your removal decision supersedes IM-03; FBX still keeps shared Assimp integration alive.<br>**Removal footprint:** **If removed, gross baseline: 2 whole files / 37 lines**. | Remove the PLY adapter, dispatch/admission, build option and otherwise unused PLY-specific callers. This explicitly supersedes the earlier IM-03 keep answer. The adapter is only 37 lines; Assimp remains required by the retained FBX pipeline. Do not delete shared Assimp or material/geometry conversion with the PLY-only code. | ⚫; remove PLY-only support | [product scope](../Goals.md#product-scope): no retained source needs PLY; your RV-05 answer supersedes the earlier IM-03 selection. | ⚫ |

Execute the [reduction order](#reduction-order). RV-02 through RV-04 retain in-process switching, typed ECS and Bistro FBX. RV-05 retires PLY-only support.

For each accepted cut, list the actual producer, consumers, state lifetime, build membership and dependency before editing; then remove its last-use closure in one coherent change. For each retained large subsystem, produce a short path from entry point to final consumer that you can explain yourself. This planning pass does not implement new decisions.

## Precise deletion names and protected neighbors

For each pending removal or narrowing, follow its implementation owner and trace the producer and last consumer. Include indirect helpers, build/SDK components, generated products and validation/docs callers. Preserve live shared consumers and prove final closure during implementation.

Use the decision ID and the full capability name when discussing a cut. Broad words below are search terms, not deletion boundaries. A file containing both responsibilities must be narrowed before removal.

| Name of the removable item | Explicitly retained neighbor |
| --- | --- |
| **Launcher GPU-crash incident observer, history/catalog and managed inspector workflow** | Native crash dump/debug-data persistence, DRED/Aftermath breadcrumbs/markers, Vulkan checkpoints, matched shader identity and bounded completion. |
| **Independent Reference path-tracer renderer and its checkpoint/export pipeline** | The real-time path tracer; shared BSDF/material/sampling code with real-time consumers; external/analytic validation controls and ordinary screenshots. |
| **Mesh/texture/shader inspection panels and their unused diagnostic producers** | Scene outliner/inspection, signal/debug views, shader compile/reload, ABI reflection, native captures and shader symbols. |
| **Morph target/weight deformation pipeline** | Skeletons, skeletal clips, poses, joint palettes, skinning, previous-frame motion and required BLAS/TLAS updates. |
| **Maintainer build setup** | Rider CMake and the required x64 SDK, compiler, STL/CRT and Qt inputs. |
| **HDR display/output mode support** | HDR/EXR source textures, floating-point lighting data, exposure, SDR tone mapping and chosen HDR texture encoding. |
| **Optional shader catalog/analysis reports** | Compiler errors, host/shader ABI checks, consumed reflection and debugger/source-correlation artifacts. |
| **Generated native/third-party compilation outputs in a chosen clean scope** | Downloaded sources, original assets and unrelated captures/user state; source-cache retirement is a separate last-consumer decision. |
| **Cook-time animation curve resampling or runtime offline Ozz construction, if replaced** | Correct clip interpolation/bind data and basic skeletal playback. Neither name permits deleting all animation preview/evaluation code. |
| **PTLAS-specific NVAPI provider, if its last consumer disappears** | Standard DXR BLAS/TLAS/refit, Aftermath/DRED, Streamline/DLSS and optional Nsight/RenderDoc/PIX launch. |

## Audit coverage and next implementation boundary

The live inventory covers the first-party code/script owners under the stated counting rule. The [reduction order](#reduction-order) routes outstanding adoption and qualification through the original decision IDs.

| Audited area | Decision coverage / remaining implementation question |
| --- | --- |
| Launcher GUI, native build/toolchains, operation service, startup/CLI, scene run/sync, cook and maintenance | LA-01 through LA-28 cover the user-facing obligations and the largest independent mechanisms. Trace unused observers, display models and operation fields to their final consumers after answers. The baseline source audit located LA-13 in the former `Private/Startup/LauncherShadowExecution.*` and its GUI/CLI callers; the earlier not-found note was incorrect. Its two dedicated files were counted explicitly in that baseline. |
| Editor workspace/widgets/icons, scene commands, viewport/settings, console, inspection panels | ED-01 through ED-24 bound live edits, save behavior and optional presentation. Retire panel-only Renderer/host producers too; do not keep expensive producer work after removing its window. |
| World/ECS, loading/staging, asset readers, animation, resource stores, render extraction | GF-01 through GF-16 cover representation, execution, publication/copying and preparation. Asset allocation bounds, safe handoff, clean failure states and partial-construction cleanup remain correctness work; GF-09 removes whole-world rollback. |
| Application capture, restart/settings and diagnostics | AP-01 through AP-11 plus the protected diagnostics table distinguish normal runtime, development and native fault collection. |
| Core/Platform and shared tool catalogs/paths | CO/PL/TS decisions distinguish reusable mechanisms from product policy. No independent gameplay, physics, audio, networking, scripting, controller/VR or public-plugin module appears among the current module owners; do not manufacture savings from absent systems. |
| Importers, cookers and source-content routes | IM/AC/SC/MC/MA/TX and PR decisions cover the admitted data path. MeshCooker and MaterialCooker remain intentionally small retained boundaries; no extra format/schema abstraction is justified just to simplify their names. |
| ShaderCompiler, source mounts/reflection, debug publication and maintained patches | CP/TP decisions preserve the measured-frame/debugging path. CP-04 keeps one mounted source snapshot for dependency selection and debug export. |
| Build graph, runtime staging, style and CI | BU/TP/DO decisions cover the actual repository automation. Rider direct CMake owns the native build route. |
| Showcase scenes, conversion scripts, shader assets, Renderer and RHI | Existing PR/SH/RE/RH answers remain authoritative. Source formats, generated data, SDK/build consumers and runtime contracts must be pruned with their retired features; shader/RHI algorithms are not indirectly removed by a tool UI decision. |

For an accepted No, the implementation starts with a bounded list of exact files/functions/fields, their remaining consumers and the retained behavior that must still work. For a conditional No, first show the smaller replacement and acceptance limits. Validate affected success/failure paths and remove superseded code in the same change. Do not keep compatibility branches or add a new generic framework to manage this cleanup.

## GPU crash diagnostics preservation and removal

**Breadcrumb support is a retained requirement.** LA-15/AP-07 remove extra incident management, not native crash diagnostics. This boundary supersedes any broader interpretation of "remove post-crash handling" elsewhere in the plan. In particular, Launcher crash-state polling can go while the engine's bounded SDK collection-status wait must remain where required to finish writing the dump.

The following source owners were inspected. Their presence is source evidence, not proof of correctly decoded crash output on a GPU.

| Keep or protect | Current owner and reason |
| --- | --- |
| D3D12 DRED setup and fault collection | `Engine/RHI/Private/D3D12/Device/D3D12RhiDiagnostics.cpp` enables DRED before device creation. The device owns the diagnostics used by queues and presentation. `D3D12Dred.cpp` reads automatic breadcrumbs and device-removal and page-fault data. `GpuCrash/D3D12GpuCrashReport.cpp` captures the report after a device loss. |
| D3D12 Aftermath marker emission | `D3D12GpuCrash.cpp` and `Commands/D3D12RenderCommandList.cpp`: preserve command-list contexts, begin/end/insert markers and queue/recording context needed to interpret them. |
| Vulkan diagnostic checkpoints | `Engine/RHI/Private/Vulkan/Diagnostics/GpuCrash/VulkanGpuCrash.cpp` configures and emits checkpoints on supported devices. `Commands/VulkanRenderCommandList.cpp` supplies command scopes, and `VulkanGpuCrashReport.cpp` collects queue checkpoint data after loss. |
| Marker identity, text and lifetime | `Engine/RHI/Private/Diagnostics/GpuCrash/GpuCrashMarkers.cpp` owns semantic scope nesting, marker/token resolution and stable marker storage. The crash session retains the registry for the process lifetime. |
| SDK callbacks and bounded completion | `GpuCrashSession.cpp` sequences SDK shutdown, closure of writer intake and finalization after active writer borrows drain. `AftermathCrashDumps.cpp` loads and verifies the SDK and polls for dump completion. `GpuCrashCallbacks.cpp` routes callback data and controls access to the writer. |
| Native diagnostic persistence | `Engine/RHI/Private/Diagnostics/GpuCrash/GpuCrashIncidentSink.cpp`, its header and `GpuCrashIncidentFiles.cpp`: preserve writing the dump, shader debug information, native diagnostic data and marker context required for external investigation. The RHI crash session owns the writer and settles it after native callbacks stop borrowing its storage. |
| Matching symbols and source identity | ShaderCompiler publishes debug exports and CMake publishes product receipts and stages the pinned SDK. `GpuCrashIdentity.cpp` records executable, SDK and shader identity, associates a matching product receipt when available, and compares a selected shader export to the active cooked map and library. Nsight matches individual shader binaries and symbols during inspection. |
| Debugger and diagnostic-mode launch | Launcher selects the diagnostic product and forwards activation arguments. Application translates `--gpu-crash-debugging aftermath` and the optional `--shader-export` into graphics launch options. Renderer composes the enabled tools and RHI validates the selected export and runs collection. |

The removal list is deliberately narrower:

| Remove | Exact intended boundary |
| --- | --- |
| Launcher incident presentation | Incident state, status display, refresh/inspection actions and incident-specific dialogs in `Private/Gui/GpuCrash/LauncherGpuCrashPanel.*`. Split out and retain tool configuration/launch and diagnostic-mode controls before removing the incident UI. |
| Launcher incident observation | `ObserveGpuCrash` and associated backend/service observers, callbacks and polling. Preserve active operation state and child exit/error reporting. |
| Crash-manifest readiness | Launcher forwards activation settings. The normal scene-ready signal replaces the incident announcement, manifest parser and separate diagnostic readiness validator. |
| Managed incident handoff | Launcher incident-specific inspector actions and the custom receipt/terminal-state/bundle workflow in `CMake/Diagnostics/OpenGpuCrash.ps1` and its callers. Retain a simple explicit debugger launch plus any data/tool inputs needed for manual diagnosis. |
| Extra incident catalogs and reporting | State polling, report/index presentation and bespoke packaging solely serving the removed managed incident workflow. Retain any minimal sidecar/metadata needed to associate breadcrumbs, native faults, shaders, dumps and symbols. |
| Automatic analysis or recovery workflow | Remove such orchestration wherever it exists; do not add it. External Aftermath/Nsight tools perform investigation. Necessary engine-side collection after device loss remains. |

Before an implementation cut, show its exact files/functions and classify each responsibility as removed, preserved or moved. Mixed files must be split or narrowed before deletion. No folder-wide GPU-crash deletion, blanket removal of manifests/JSON, or blanket ban on post-fault work is justified by LA-15/AP-07.

Acceptance requires a diagnostic-mode run on each retained supported API: ordinary frames emit meaningful scopes; a controlled GPU-fault reproduction in a dedicated diagnostic run produces a readable dump/native diagnostic result with identifiable scopes and matched shader/debug data. Check marker lifetime across command-list reuse/frames in flight and collection completion during device loss/shutdown. Report unavailable, truncated or incomplete data explicitly; do not present missing markers as success. Validate that the external tools can consume the retained outputs without Launcher incident management. Choose the actual fault reproduction and environment before executing it; no crash was induced while preparing this plan.

## Reference Path Tracer retirement

AP-03 and RE-04 are implemented in source. Editor and Game share the real-time lighting path under RE-02. The retirement removes the dedicated render mode, session and accumulation, shader kernels and registrations, Editor progress controls, and Application EXR export and checkpoint handling. The surviving viewport presentation and foreground capture use the real-time frame. The texture cooker still supports EXR inputs.

The [runtime requirements](../Roadmap.md#runtime-requirements) cover the remaining image, lifetime and performance checks.

## Coupled decisions to resolve together

These are consequences of the IDs above, not additional votes.

| Primary choice | Coupled scope |
| --- | --- |
| RE-04 / AP-03 Reference removal | Apply the module removal table above; RE-02 is the sole lighting path. Preserve only code with an actual retained consumer. |
| GF-01 / GF-02 animation and morphs | Keep basic skeleton/clip import, cooking, pose evaluation, skinning, previous-frame data, ray-tracing geometry updates and Ozz for CesiumMan. Remove morph-only tracks, weights, storage and GPU paths without deleting shared skeletal machinery. |
| IM-02 / IM-03 source formats | BistroExterior and BistroInteriorWine require the static FBX import path and its Assimp dependency. Stanford scenes are retired. IM-03/RV-05 remove PLY-only support. |
| GF-04 / GF-09 scene replacement | Keep Editor Open Level and asynchronous switching, but remove previous-world rollback. Explicit empty/loading failure state, CPU reader settlement, game/render handoff and Renderer/GPU resource retirement remain required. |
| CO-01 runtime console/CVars | Editor console ED-11, application CVar overrides AP-06 and registration/execution users. Retained rendering settings still need their own explicit configuration path. |
| RH-02 Vulkan | Native backend, shader SPIR-V path, build/SDK inputs, Streamline interop, captures, deployment and independent GPU/image checks. |
| RH-03 PTLAS | RHI descriptors/commands/providers; Renderer scene partition/update state; settings persistence; Editor panel; shaders; vendor-specific build inputs still required by other features. |
| LA-14 / AP-05 / RH-09 native crash diagnostics | Protect breadcrumbs/markers, DRED, supported Vulkan checkpoints, required fault collection/persistence and bounded completion, debug identity and launch/staging. Follow the explicit keep/remove table above. |
| LA-15 / AP-07 extra incident management | Remove only the Launcher observation/UI and extra managed reporting/handoff workflow identified above. Native post-fault collection, marker sidecars and matched debug metadata remain protected. |
| RE-08 / RE-09 DLSS | Retain shared Streamline while either feature uses it; remove only feature-specific resources/options when one is retired. |
| RE-05 / RE-10 GBuffer and subsurface retention | Keep both GBuffer algorithms and their layouts/registrations, and subsurface material import/cook/runtime fields, shader math/payload/debug views and relevant UI. Dedicated scene choices remain separate. |
| RE-13 / RE-14 presentation | Renderer/shader paths, settings, Editor controls, native presentation metadata where applicable and tests of retained output. |
| TS-02 project generality | Launcher project resolution, ToolSupport, cook planning, CMake project discovery. |
| BU-01 shared engine | Keep DLL exports/ABI, private PCHs, necessary static/object contributors and registration behavior, incremental builds and runtime closure. Remove only the alternate static-engine variant. |
| BU-02 / LA-04 Rider-only IDE | Use Rider direct CMake with clang-cl and Ninja Multi-Config. Preserve the required Windows SDK, STL/CRT and Qt inputs. |

## Acceptance by workflow

| Workflow | Required evidence | Outside that workflow |
| --- | --- | --- |
| Your development iteration | Rider load/navigation/build/debug, DLL/PCH iteration, dependency Sync, content cook and Clean through batch commands, Editor shader reload and protected native diagnostics | A matrix of other IDEs, other developers onboarding, general SDK/extension workflows |
| Reviewer Quick Start | From a fresh reviewer location, open delivered Launcher, exercise supported Sync, and launch prepared Editor and Game scenes on D3D12 and Vulkan. | Automatic downloading or rebuilding during launch |
| Reviewer exploration | Editor/Game controls, approved effect switches, debug views, movement/animation and return to supplied state work using prepared data | Editing source, compiling shaders or operating content converters |
| Reviewer code inspection | Matching source identity, obvious application/module entry points, traceable data flow and concise ownership/tradeoff explanations | An independent source build, developer installation or external adoption requirement |

Single-maintainer scope does not relax correctness, reproducibility, input/publication safety or your understanding of retained code. Verify the development workflow and the prepared scene walkthrough separately. Runtime tests do not establish build-iteration performance, and successful builds do not establish reviewer/GPU/image correctness. External source-build reproduction is optional evidence, not reviewer acceptance.

## Review basis

The [footprint comparison above](#where-the-code-footprint-actually-is) uses the frozen 25 November baseline and the 6 December submission changelist. Historical use and removal estimates retain their original source scope. Current adoption, product evidence and the next required checks are recorded by the [reduction order](#reduction-order) and the module evidence below.

Reviewed paths include Launcher workflow/toolchain/state/GUI owners, scene loading and world publication, Ozz load-time builders, Editor saving/commands, import/texture admission, shader compilation/debugging, dependency recipes and package composition. The source evidence supports the named mechanisms and their containing footprint, not a complete correctness audit or a guaranteed deletion percentage. References' archived role/persona studies inform relevance; they do not establish current vacancies, hiring outcomes or a requirement to reproduce another project's feature count.

The Launcher changes above are selected scope. The proposed Editor authoring cut still needs the walkthrough and maintainer check. The Desktop inventory and this record do not qualify implementation, images, GPU faults or reviewer delivery.

At 10?15 hours per week, start with complete removal chains and small bounded refinements before representation/format rewrites. After answers, derive implementation order from the actual retained dependencies and the two user workflows. Keep reviewer delivery and your personal understanding of the surviving source as the completion criteria.
