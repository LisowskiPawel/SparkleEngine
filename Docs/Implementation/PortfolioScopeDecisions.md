# SparkleEngine scope decisions

[Goals](../Goals.md) · [Engineering](../Engineering.md) · [Code style](../CodeStyle.md) · [Roadmap](../Roadmap.md) · [References](../References.md) · [Career and portfolio](../Studies/CareerAndPortfolio.md)

[Run the refactor](#run-the-66k-refactor) · [Budget](#measurement-and-budget) · [Protected capabilities](#protected-capabilities) · [Minimal GameFramework](#minimal-gameframework) · [Architecture precedents](#architecture-precedents-for-the-refactor) · [Required behavior](#required-behavior-through-every-reduction) · [Graphics stages](#graphics-review-and-refactoring-stages) · [Support work](#support-work-alongside-graphics) · [Conditional changes](#conditional-changes) · [Evidence gates](#implementation-and-evidence-gates)

## Route to 66,000 maintained lines

The goal is a smaller owned rendering system that demonstrates the [target persona](../Goals.md#target-persona). An
engineer should be able to trace a scene from authored inputs to a measured frame on both APIs, inspect shader and
resource contracts, and reproduce a difficult rendering or GPU lifetime investigation.
Keep [the three cases](../Goals.md#the-three-cases) executable as evidence develops.
The [career study](../Studies/CareerAndPortfolio.md#professional-baseline) identifies what this adds to the existing
rendering and technical-art experience. [Rendering research](../References.md#rendering-research)
and [integration precedents](../References.md#integration-precedents) supply methods and contracts. Future NRD, SHaRC,
NRC and other roadmap extensions are outside this refactoring pass.

### Run the 66k refactor

> Use this scope record and the Desktop footprint review to bring SparkleEngine to at most 66,000 maintained lines. Keep
> Graphics at 65–69% in the final snapshot and preserve the required behavior. Repeatedly select, implement and verify
> bounded reductions. Intermediate snapshots may fall outside the final Graphics range.
> Continue until the completion criteria below are met or a concrete blocker prevents further authorized progress.

1. **Resume from live evidence.** Inspect the worktree and existing validation receipts. Refresh the footprint with its
   existing script, verify the embedded snapshot and record the revision, fingerprint, maintained lines, Graphics share
   and gaps by owner. Keep the planning baseline for comparison. Isolate overlapping work and respect concurrent builds
   and edits. Identify the first unresolved stage from the current source and receipts. Start with Stage 0 and the
   graph/parameter boundary on a fresh run.
2. **Select the next bounded batch.** Prefer the largest remaining credible reduction with a real consumer and a narrow
   proof. Use the stage order and owner budgets to steer effort. Start replacement work with exact owners, last
   consumers, retained guarantees, failure cases and expected net savings.
   Review [source placement](#verify-source-placement-before-moving-code) before choosing the replacement owner. Close
   the dependency chain across code, shaders, data, settings and build membership. Carry larger compatible reductions
   through validation even when they temporarily move the split outside the final range. Record the change and remaining
   gaps by owner so concurrent workers can rebalance in later batches.
3. **Implement and verify.** Apply the [generalization rules](../CodeStyle.md#generalization-and-content)
   and [ownership precedents](#architecture-precedents-for-the-refactor). Prefer shared property-driven mechanisms where
   current consumers share a contract. Follow
   the [per-view behavior rules](../CodeStyle.md#runtime-cvars-and-shader-rules)
   when changing debug views or presentation. Pass the [architecture review](#architecture-review-for-each-batch), then
   verify
   through the normal entry points under the [evidence gates](#implementation-and-evidence-gates). Record the real
   before/after delta, support and Graphics allocations, actual checks, findings and open gates. Charge all replacement
   code to its actual owner.
4. **Refresh and continue.** Refresh the Desktop report after each verified batch. Keep the latest accepted snapshot,
   measured delta and remaining gaps with the validation receipts. Reconcile open stages with the live tree. If a batch
   misses its savings, look for a better candidate or rebalance across later batches. If a build, hardware or content
   input blocks one gate, keep that gate open and continue independent work. A candidate, completed stage or local
   blocker is an intermediate result. Carry enough evidence forward for another session to resume without rerunning
   unaffected checks.
5. **Close only on the measured result.** The current snapshot must show **at most 66,000 maintained lines** and
   **65–69% Graphics**. Verify the retained Editor/Game walkthrough on both native APIs and the affected architecture,
   behavior, lifetime, image and performance gates against the final source and products. Pass the
   [Launcher and Editor visual gate](#launcher-and-editor-visual-acceptance) before closing the refactor. Report
   measured totals,
   relevant evidence and any open gate. A matching line count with an unverified protected path is still in progress. If
   every authorized route is exhausted, state the remaining gap, blocked gates and the specific scope decision or
   prerequisite needed to proceed.

**Generalization is part of acceptance.** For a shared-path change, name the existing consumers and which properties can
vary. Show that another compatible value, asset or use enters through the same contract. The sky texture rule below is
the model. Scene composition selects the image and the shader interprets it, while texture mechanisms handle ordinary
resource properties. Apply the same reasoning to pass declarations, bindings, residency and native interop. Keep API
obligations and real limits explicit. Do not book abstractions, speculative options, formatting, comment removal or
metric changes as reductions.

### Measurement and budget

The 19 December baseline is HEAD b36f3cec53 plus the worktree frozen for the original 66k review, fingerprint
f4f5c3199eb7. The Desktop footprint counts nonblank physical lines, including comments, in maintained native code,
shaders, build files, scripts and configuration. Maintained patches contribute their added nonblank lines. This snapshot
includes 1,867 present files, omits 111 absent tracked paths and includes non-ignored untracked files. Vendored and
fetched code, generated outputs, prose and binary assets do not contribute maintained lines.

Use the map's **Modules → Graphics** ownership for the split. RHI, Renderer and Shader assets make up Graphics.
ShaderCompiler, cooking, Engine Assets outside Shaders, host diagnostics entry points and other rendering dependencies
remain in their primary owners. Keep the classification fixed when comparing candidates. Record ownership transfers
separately and measure the complete repository delta.

| Footprint owner                                               |   Baseline | Target allocation | Net reduction sought |
|---------------------------------------------------------------|-----------:|------------------:|---------------------:|
| **Repository**                                                | **91,121** |        **66,000** |           **25,121** |
| **Graphics**                                                  | **60,816** |        **44,050** |           **16,766** |
| RHI                                                           |     29,747 |            21,547 |                8,200 |
| Renderer                                                      |     26,093 |            18,293 |                7,800 |
| Shader assets                                                 |      4,976 |             4,210 |                  766 |
| **Support groups**                                            | **30,305** |        **21,950** |            **8,355** |
| Content and shader tools                                      |     11,319 |             8,119 |                3,200 |
| World and hosts                                               |      4,837 |             3,387 |                1,450 |
| Editor and Launcher                                           |      4,492 |             3,342 |                1,150 |
| Foundations                                                   |      4,121 |             3,121 |                1,000 |
| Showcase and content                                          |      3,238 |             2,338 |                  900 |
| Build, third-party integrations and repository infrastructure |      2,298 |             1,643 |                  655 |

The planning point keeps Graphics at **66.7%** of the whole, matching the baseline to one decimal place. The budget
calls for about **27.6%** net reduction in each broad group, with two-thirds of the savings inside Graphics. Use
**65–69% Graphics** as the final acceptance range. At 66,000 lines it gives Graphics 42,900–45,540 and support
20,460–23,100.
Use the live owner totals to plan where to rebalance. Above 23,100 support lines, every excess support line must come
out before the final 65% Graphics floor is possible. Above 45,540 Graphics lines, every excess Graphics line must come
out before the final 69% ceiling is possible. Those thresholds apply even if the repository reaches 66,000 total.
If the compatible savings run out, report the gap and the choices for review. Strengthening an invariant, useful
diagnostic or readable boundary can justify adding lines locally.

The allocations reserve room for each retained owner. Measure progress against the live Desktop footprint and the
candidate receipts. The material opportunity is in host-side rendering mechanisms for resource and pass declarations,
recording and submission, lifetime, data preparation and binding. Smaller shader changes should make the lighting
easier to study and verify.

### Protected capabilities

#### RHI

- **RH-01/02/04/08.** Own both D3D12 and Vulkan through device creation, resource and descriptor management,
  presentation, shader targets and ABI, native interop, acceleration structures, barriers and queue submission. Keep
  applicable independent graphics, compute and copy work, worker-owned recording and retirement on every queue that used
  the resource. Use D3D12MA and VMA within the engine's own allocation and lifetime policy.
- **RH-05/06/07/09.** Keep RenderDoc and PIX capture integration, non-Shipping PIX markers, DRED, supported Vulkan
  checkpoints, Aftermath markers, matched shader identity and native fault
  output. Keep native timestamp queries for GPU timing evidence on both APIs.
  [Diagnostic boundary](#gpu-crash-diagnostics-preservation-and-removal)

#### Renderer

- **RE-01/02/03/05/06.** Keep the owned frame graph with explicit pass dependencies, transients, history, aliasing and
  parallel recording. Both rasterized and ray-traced GBuffer algorithms feed the single real-time path tracer. Keep
  direct and indirect lighting, ReSTIR and standard BLAS/TLAS build and update.
- **RE-08–12/15.** Keep DLSS Super Resolution and Ray Reconstruction via Streamline, subsurface material support, alpha
  masking and two-sided semantics, manual and histogram exposure, and material/GBuffer/lighting debug views. Keep
  explicit SDR presentation and the HDR lighting and texture data it consumes.

#### Shader assets and rendering data

- **SH-01–03.** Keep inline ray queries and RT pipelines where the frame consumes them, wireframe and GPU-scene views,
  and the built-in environment collection. Preserve shared material and transport semantics, explicit signal and layout
  contracts, and matching shader artifacts on both APIs.

#### GameFramework and scene runtime

- **GF-01/03–05/07/10–12 and RV-02/03.** Keep basic skeletal clips, material variants, asynchronous in-process
  switching, minimal level-local identity and typed data-oriented storage, authored instances, immutable Editor reads,
  incremental render publication and the level document format. Scene replacement uses an explicit empty/loading failure
  state. Preserve allocation bounds, cancellation, safe partial construction, stable identities and prior-frame
  geometry.
- **Execution ownership.** Preserve separate game and render threads, bounded frame lead, immutable handoffs, parallel
  preparation/loading/cooking/compilation, worker-owned recording and queue-specific retirement. Keep lifetime checks at
  consumption and immutable-input validation at admission. [Engineering](../Engineering.md#execution-ownership)

#### Editor, Launcher and application hosts

<a id="editor"></a>
<a id="launcher"></a>
<a id="application-hosts"></a>

- **Editor and Game.** Keep distinct hosts. Retain inspection, live adjustment of supported objects/cameras/lights/sky,
  material variants, in-process switching, undo/redo and accepted saves, render controls, debug views, console/CVars,
  preferences, capture, and Editor shader compile/reload. Preserve the existing title bar, icons and native interaction.
  Bind shader compilation at Editor construction when the source host can supply it. Keep cooked-shader reload
  available in prepared builds. ED-08/09/21–23 govern persistence and transactions.
- **Reviewer Quick Start.** Keep scene browsing and artifact readiness, explicit API/diagnostic launch settings,
  relocated path support, failure output and the scene-ready handshake. Quick Start serializes operations that share the
  catalog and settles child work on close. A prepared bundle must launch Editor and Game on both APIs without maintainer
  tools. Per-scene source acquisition belongs to the source-checkout workflow.
- **Maintainer preparation.** Rider CMake owns the native DLL build, with clang-cl, Ninja Multi-Config, private PCHs and
  a standalone Launcher build. Use pinned dependency
  Sync, [Showcase cook](../../Projects/Showcase/CookContent.bat), [Clean](../../Clean.bat) and Editor shader reload.
  Preserve incremental preparation, safe cache coordination and the four cleanup scopes. Protect authored inputs,
  acquired sources, user state and captures.

#### Content and shared foundations

<a id="core"></a>
<a id="platform"></a>
<a id="sourceimporters"></a>
<a id="assetcooker"></a>
<a id="scenecooker"></a>
<a id="meshcooker"></a>
<a id="materialcooker"></a>
<a id="texturecooker"></a>
<a id="shadercompiler"></a>
<a id="toolsupport"></a>
<a id="showcase-scenes-and-conversion-scripts"></a>

- **Showcase and assets.** Keep one project and the [selected catalog](../../Projects/Showcase/Levels.catalog),
  including the authored cases and conversion needed for reproduction. Assets owns workspace layout and admitted content
  contracts. Keep glTF/GLB via cgltf, static FBX via Assimp for Bistro, imported camera/light data, supported tangent
  generation and basic Ozz playback. Keep bounded incremental cooking, checked scene/mesh/material writers, the
  supervised TextureCooker, CPU block compression and HDR/EXR inputs. Keep native GPU sampling of the cooked formats on
  D3D12 and Vulkan. Keep RGBA32F as the default HDR output and BC6H as an option.
  [Texture compression and quality checks](../../Tools/Cooking/TextureCooker/Private/Processing/TextureProcessor.cpp)
- **ShaderCompiler.** Keep DXC for DXIL and SPIR-V, one mounted-source and include-invalidation path, single-shader and
  changed-source selection, bounded compiler work, runtime reflection and ABI checks, and matched debugging artifacts
  through the public symbol export. Share the authored source snapshot and the cook's unambiguous fallback binding
  assignment across producers. Preserve each declared layout and keep native reflection with its target. Verify that
  reversing target order preserves native code and ABI, and that a single-target selection preserves the other target's
  accepted entries. Preserve accepted outputs across failed compile and reload.
- **Core, Platform and ToolSupport.** Keep product-independent logging, events, CVars and process supervision. Preserve
  SDL3, windowed and borderless presentation, input affinity and immediate/deferred ownership, shared tool admission and
  explicit artifact paths. Keep narrow module contracts and library patches with live consumers.

#### GPU crash diagnostics preservation and removal

Preserve semantic scopes and marker lifetime through command-list reuse, native fault data and bounded callback/write
settlement. RHI owns collection and persistence. ShaderCompiler and product receipts supply matched symbols and source
correlation. Open engine-written dumps in Nsight Graphics with the corresponding build and symbols. Use the Launcher
diagnostic toggle or the host's diagnostic startup flag, and use PIX/RenderDoc through supported capture selection.
LA-15 and AP-07 retire Launcher incident observation, catalogs, presentation and automated recovery. The scene-ready
handshake and native diagnostics remain required.
Keep native object names with the backend owners that create command lists, heaps, allocations and acceleration
structures. Preserve resource registration with Aftermath, validation messages and timestamp queries on both backends.

The viewport screenshot request carries its [RHI readback](../../Engine/RHI/Public/Capture/RhiCaptureService.h)
until the native submission finishes. Keep the staging resource and recording objects alive until completion, and
reject stale frame identities and requests beyond the renderer's capacity. Verify complete pixel rows, resize, and
shutdown with pending work on D3D12 and
Vulkan. [Epic GPU readback ownership](https://dev.epicgames.com/documentation/unreal-engine/API/Runtime/RHI/FRHIGPUMemoryReadback)

### Required behavior through every reduction

The named capabilities and contracts below are protected from removal. Implementations may shrink or move while their
normal entry points, outputs, failure behavior and ownership remain viable. For each cut, name the exact removable
functions, types, settings, shader registrations, targets and products. Trace their last consumers and identify the
surviving path in the same change. A shared file, similarly named native operation or inactive mode is insufficient
evidence for deletion.

| Protected capability                                                                           | Behavior the smaller implementation must preserve                                                                                                                                                                                                                                                                                                                                                                                                                          |
|------------------------------------------------------------------------------------------------|----------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------|
| **D3D12 and Vulkan backends** (RH-01/02/04)                                                    | Independently create a native device, admit required features, load the API's shaders, create and bind resources, upload, record graphics/compute/copy work, build/update BLAS and TLAS, dispatch rays, and present. Preserve resize and device-loss handling. Keep D3D12 heap/descriptor and allocator/fence semantics, and Vulkan image layouts, stage/access masks, queue-family handling and command-pool/descriptor lifetimes. Exercise actual commands on both APIs. |
| **Queue submission and retirement** (RH-04, RE-01)                                             | Preserve concurrent per-worker recording, meaningful queue overlap, ownership transfers and inter-queue waits. Descriptors, upload pages, transient allocations, pipelines and old shader generations remain alive until their last queue use completes. Test delayed completion and reuse on all affected queues.                                                                                                                                                         |
| **Frame pipeline, frame graph and passes** (RE-01)                                             | Preserve frame admission, scene/view preparation, pass declaration, compilation, recording, submission and presentation as identifiable steps. Keep resource read/write declarations, ordered dependencies, output-based culling, imported/exported state, transitions, aliasing intervals, persistent history and queue scheduling. Compare pass outputs and graph/queue traces for raster, compute and RT paths, including resize and history reset.                     |
| **Surface and motion data** (RE-05/06/10/11, GF-01, SH-01)                                     | Preserve both rasterized and ray-traced GBuffer paths and the inline-query and RT-pipeline paths they consume. Keep compatible position/depth, normals, material, alpha-mask, sidedness and motion semantics. Skeletal playback keeps current and previous geometry, intersections and refit/rebuild behavior. Inspect material views and motion in static and animated scenes.                                                                                            |
| **Real-time transport and presentation** (RE-02/03/10–12/15, SH-02/03)                         | Preserve direct light, visibility/shadows, indirect lighting and ReSTIR temporal/spatial reuse, subsurface response, sky/environment lighting, auto/manual exposure and SDR tone mapping. Preserve material, GBuffer, lighting, wireframe and GPU-scene views. Compare Cornell Box signals, scene changes and temporal stability at equivalent quality. Keep HDR lighting and EXR/HDR texture inputs.                                                                      |
| **DLSS Super Resolution and Ray Reconstruction** (RE-08/09)                                    | Keep both through Streamline, with supported-device/API admission, render/output extents, jitter/motion/depth/exposure conventions, history reset and correct resource lifetimes. RR keeps noisy color, material guides and hit distance. Exercise each on a supported configuration and verify the existing ordinary rendering path when a feature is unavailable.                                                                                                        |
| **Shader contract and reload** (RH-08, CP-02/04–07/10, AP-01)                                  | Keep HLSL registration and DXC production of DXIL/SPIR-V, include-driven incremental selection, runtime reflection and host/shader ABI checks. Preserve atomic publication of mutually compatible artifacts, accepted output on failed/cancelled cook or reload, in-flight generation retirement and matched symbols. Exercise the Editor's real reload path and a rejected candidate.                                                                                     |
| **Native capture and fault evidence** (RH-05/06/07/09, AP-05)                                  | Preserve PIX and RenderDoc frame capture, meaningful markers, DRED, supported Vulkan checkpoints and Aftermath dumps with matched shader debug data. Check command-list reuse, bounded writer settlement and readable output in the native tools. Preserve screenshot capture independently of diagnostic launch.                                                                                                                                                          |
| **World, loading and publication** (GF-01/03–05/07/10–12)                                      | Keep game-thread mutation, immutable Editor reads, ordered and bounded game-to-render handoff, level-local identity and typed scene data, explicit instances, resource reuse and parallel load/extraction. Preserve asynchronous in-process switching, scene-ready reporting, cancellation, stale-publication rejection and the declared empty/loading failure state. Exercise repeated switching and shutdown with work in flight.                                        |
| **Prepared Showcase and authoring** (LA-01/06/22/26/27, ED-01–11/15–18/21–23)                  | Start both hosts from Quick Start with matching cooked data and explicit API selection. Preserve readiness/failure explanations, per-scene acquisition in a source checkout, inspection, live settings and scene edits, undo/redo, accepted saves, reset/reload, capture and keyboard/viewport interaction. Keep distinct product launch and maintainer paths.                                                                                                             |
| **Asset preparation and workspace** (IM-01/02/04/05/07, AC-01/02/06, TX-01/02/04/08, BU-01–03) | Preserve the retained catalog's glTF/GLB, static Bistro FBX, skeletal clips, material variants, camera/light data and texture formats, including HDR and BC6H. Keep Rider configure/build/debug, pinned Sync, incremental/parallel cook, relocated layout, standalone Launcher and scoped Clean. Exercise representative cook/load round trips and failure paths without losing accepted assets or user data.                                                              |

Use the [Roadmap runtime limits](../Roadmap.md#runtime-requirements) and
the [evidence gates](#implementation-and-evidence-gates) for the applicable rows. Record the pinned inputs, API,
observation and remaining unexercised cases with every claimed saving.

### Minimal GameFramework

**Decision GF-05 / RV-03.** Keep the smallest typed scene runtime that serves the retained Renderer, Editor and Game
workflows. The earlier commitment to keeping the existing ECS representation now protects its required behavior and
ownership boundaries. Private storage and scheduling can change or shrink. Keep only the identity, typed rows and range
operations with current consumers. A fuller ECS can be added later inside GameFramework when a real simulation workload
needs it. Generic registries, archetypes, queries, dynamic system registration, plugin hooks and a general system
scheduler are outside this pass. A second compatibility world or generic adapter layer would add another authority.

| Owner                             | Minimum to retain                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                          |
|-----------------------------------|--------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------|
| **GameFramework game scene**      | Own mutable level state, level-local identity and lifecycle, mesh instances and transforms/visibility, cameras, lights, sky, material selection, skeletal pose state and level resource references. Keep async load, bounded installation, cancel/settle, supported edits and level save. Use dense typed rows and range-friendly working data where access patterns justify them. Workers read stable inputs and write disjoint ranges. Keep dependency-correct camera, animation and extraction phases.                                  |
| **Editor and Application**        | Editor consumes an owning immutable WorldReadView and submits commands scoped to its world generation. Preserve selection, history, save and scene-ready behavior. Application composes schedulers, input, window, GameFramework and Renderer, and passes the completed frame submission onward. Renderer remains absent from GameFramework's dependencies.                                                                                                                                                                                |
| **Game-to-render boundary**       | Publish an owned, renderer-neutral RenderFrameSubmission. Keep ordered structural updates and scene reset identity, dynamic state, camera data and owning references to genuinely shared immutable assets. Use explicit bounded handoff. Preserve stable object mapping, data required for previous-frame motion/skinning and the distinction between scene generation and per-frame identity. The contract excludes GameFramework row indices as storage addresses, registry access and borrowed pointers into live game or Editor state. |
| **Renderer render scene and RHI** | Render-thread-owned RenderScene applies admitted updates and owns its render representation. Renderer retains its separate owners for cache/residency, GPU scene preparation and history. RHI owns native contexts, resource/descriptor lifetime and submission on both APIs. Preserve independent render preparation and recording, explicit waits and all-queue retirement. Changing ECS storage must not require changes to native backend interfaces or synchronize every frame at the GPU.                                            |

Start
from [GameWorldState](../../Engine/GameFramework/Private/World/GameWorldState.h), [ComponentStorage](../../Engine/GameFramework/Private/World/ECS/ComponentStorage.h), [frame ranges](../../Engine/GameFramework/Private/World/Systems/GameWorldSystems.cpp), [read-view publication](../../Engine/GameFramework/Private/World/GameWorldPublication.cpp)
and [frame extraction](../../Engine/GameFramework/Private/World/Extraction/RenderFrameSubmissionExtractor.cpp).
GameWorldState
allocates level-local slots and owns the camera, light and mesh rows. ComponentStorage copies a row array on the first
edit while a published view still holds it.
Mesh rows, bindings and worker outputs already rely on the same dense order. Investigate duplicate data,
lookup/forwarding steps and avoidable whole-row copies before changing that representation. Prefer concrete scene
storage. Review the existing ComponentStorage template against its actual callers and copy-on-write invariant. Keep it
only while a replacement would duplicate that invariant or weaken snapshot safety. Preserve distinct lifetimes for
mutable rows, immutable Editor snapshots, render packets and GPU resources. Keep variant mappings with the level and
key them by cooked mesh resource. Retain the installed base material of each affected instance for undo and unmapped
variants. Save the current selection as per-instance material overrides and publish edits through ordinary render
deltas.

The scene-load workers decode disjoint mesh ranges and construct the next world before it reaches the game thread.
After both tasks settle, the game thread finishes initial frame preparation and publishes the world.
A cancelled load can discard an unpublished world without exposing partial rows. This follows the load, join and
activate sequence
in [NVIDIA Donut](https://github.com/NVIDIA-RTX/Donut/blob/52efbe37d7f550ea1c5c7ee02b75404ec7c72c09/src/app/ApplicationBase.cpp).

Build the render submission from the settled game state. The Editor captures an owning read view, and level saving
captures an authored document before submitting I/O. A reset to the loading state publishes an explicit empty material
table and clears the previous
texture references before the next scene can be installed.
Trace the consumer through [RenderFrameSubmission](../../Engine/GameFramework/Public/Rendering/RenderFrameSubmission.h),
the [render coordinator](../../Engine/Renderer/Private/Concurrency/Coordinator/RenderCoordinator.cpp)
and [render-scene validation](../../Engine/Renderer/Private/Scene/RenderSceneValidation.cpp).

Keep the extension point at the data boundary. A future simulation system can provide new producers of scene state or
schedule independent ranges before publication. A future ECS may change game-side layout, queries or scheduling without
exposing its storage model to Editor, Renderer or RHI. Add a new render signal only for a named consumer. Use existing
task composition and explicit range dependencies. Keep orchestration readable as ordered actions such as advance scene
loading, apply edits and input, update frame data, publish and submit. Keep decoding, Ozz sampling, range processing and
publication mechanics with their owners. Avoid speculative data layouts and justify hot/cold separation with cache,
data-movement or frame-time evidence.

This supports a measured CPU-to-GPU ownership and concurrency case for
the [career target](../Studies/CareerAndPortfolio.md#persona-and-portfolio)
and [portfolio goals](../Goals.md#rendering-and-gpu-systems). [Engineering](../Engineering.md#execution-ownership)
defines the thread and lifetime rules, [Code style](../CodeStyle.md#function-responsibility-and-orchestration) governs
the workflow and helper split, [References](../References.md#integration-precedents) provides scene isolation and
task/lifetime precedents, and the [Roadmap](../Roadmap.md#runtime-requirements) supplies the acceptance limits.

#### GameFramework failure modes to exercise

| Failure mode                                                                       | Required observation through actual consumers                                                                                                                                                                                                                                                                                                                        |
|------------------------------------------------------------------------------------|----------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------|
| **Old-world edit or selection aliases a reused slot.**                             | Hold an Editor view across A → B → A, then attempt an old edit, undo and selection. Old view data remains readable for its owning lifetime. Commands for the retired world cannot mutate the new level. Fresh selection, history and saves work on the new generation.                                                                                               |
| **Same-scene edit invalidates all temporal state.**                                | Move a mesh, change material and navigate the camera without switching levels. The surviving update reaches the right render object. Scene generation and stable identities remain coherent. Use the existing camera-cut and scene-reset policies to invalidate history only where required.                                                                         |
| **A shared variant loses individual base materials.**                              | Select and undo variants on instances of one mesh with different base materials, including the fallback. Switch to a variant with no mapping for that mesh, keep a prior Editor view, and save and reload a selected variant. Verify the per-instance material handles, scene generation and serialized overrides.                                                   |
| **Dropped, repeated, stale or out-of-order frame data.**                           | Stall the render consumer while producing structural and dynamic changes. Frame lead remains bounded and the scene sees a coherent ordered stream. Prove rejection or recovery for stale and inconsistent updates without applying a partial delta or losing a required create/reset. A retired scene cannot appear in the new frame.                                |
| **Dense rows, bindings or worker outputs diverge.**                                | Exercise mixed static/skinned meshes, explicit groups, material edits, visibility and uneven range tails. Compare identities, row counts, transforms, binding indices and packet output with the baseline. Cover empty ranges and a scene large enough to use multiple workers.                                                                                      |
| **Racing readers, missed dependencies or failed workers publish a partial frame.** | Hold a read view while changing its source rows and delay one animation or extraction worker. Compare deterministic structural output and pose/transform values within declared tolerances. Readers see a complete version. Worker failure suppresses the incomplete publication and workers settle before backing storage is reclaimed.                             |
| **Cancelled or failed load installs stale/partial state.**                         | Cancel during read/decode and installation. Include a corrupt asset and a superseding scene request. The declared empty/loading failure state persists until a valid replacement completes. Late completions cannot install a retired request, and scene-ready fires only for a published level. Verify shutdown and retry.                                          |
| **Previous pose, transform or resource dies too soon.**                            | Switch scenes or resize with an old submission and GPU work in flight. Inspect motion, skinning, temporal reconstruction and BLAS/TLAS on D3D12 and Vulkan. CPU owners survive held views, jobs and packets, and native resources survive submission through last-use fences on every relevant queue.                                                                |
| **Fewer lines hide less parallelism or more whole-scene copying.**                 | Compare unchanged frames, localized edits, large scene switching and skeletal work. Report bytes copied and peak memory where practical, task overlap and frame lead, CPU/game/render distributions and relevant GPU intervals. Reject a global lock, per-frame GPU drain, unbounded queue, hidden serial replacement or solution outside agreed performance bounds. |

Before implementation, freeze a local baseline for GameFramework and its touched consumers. Start with one bounded
change to storage, publication or scheduling at a time. Use Empty for startup and teardown, Sponza or Bistro for loaded
world extraction and scene switching, and Cesium Man for pose, motion and retirement. Show normal Editor and Game
behavior on both APIs where the boundary crosses into rendering. Compare the result against the existing World and hosts
allocation. Attribute lines to their actual owners and include moved code and replacements in the net repository delta.

### Architecture precedents for the refactor

Start from the [primary reference](../References.md#primary-reference) for code, structure and design patterns. The
precedents below cover subjects it leaves out and give way to it where they disagree. The capabilities and limits in
this
record stay as decided.

A reviewer should be able to follow a familiar rendering architecture through Sparkle's own code. Use these references
to guide ownership and dependency choices in each batch. Keep module, type and function names tied to their actual
responsibilities. The [reference catalog](../References.md#integration-precedents) remains the source for broader
reading.

| Precedent                             | Recognizable shape in Sparkle                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                     | Reject a reduction if it produces this failure                                                                                                                                                                 |
|---------------------------------------|-----------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------|----------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------|
| **Epic threaded rendering**           | GameFramework owns mutable game-scene data, publishes an immutable update and retains its own small storage. The render thread applies ordered updates to its separate RenderScene. Start at [GameWorld publication](../../Engine/GameFramework/Private/World/GameWorld.cpp), follow [RenderFrameSubmission](../../Engine/GameFramework/Public/Rendering/RenderFrameSubmission.h) and the [render coordinator](../../Engine/Renderer/Private/Concurrency/Coordinator/RenderCoordinator.cpp), then inspect [scene mutation](../../Engine/Renderer/Private/Scene/RenderSceneMutation.cpp). A future ECS may change game-side storage behind the same boundary. [Epic threaded rendering](https://dev.epicgames.com/documentation/unreal-engine/threaded-rendering-in-unreal-engine) | Renderer reads game-side entities, both threads mutate one scene, or Editor commands bypass their owner. A proxy type alone cannot repair a lifetime or synchronization defect.                                |
| **Epic Render Dependency Graph**      | Frame assembly reads as named passes. Typed parameters declare inputs and outputs, graph compilation owns dependencies and scheduling, and execution records work against the resulting plan. Start at [frame graph construction](../../Engine/Renderer/Private/Frame/Graph/BuildRenderFrameGraph.cpp), [graph declaration](../../Engine/Renderer/Private/FrameGraph/FrameGraphDeclaration.cpp) and [graph compiler](../../Engine/Renderer/Private/FrameGraph/Compiler/FrameGraphCompiler.cpp). [Epic Render Dependency Graph](https://dev.epicgames.com/documentation/unreal-engine/render-dependency-graph-in-unreal-engine)                                                                                                                                                    | A pass touches resources outside its declaration, global state hides dependencies, ownership of barriers becomes ambiguous, or the graph turns into a serial list of calls.                                    |
| **NVIDIA NVRHI**                      | Keep a common RHI vocabulary for resources, bindings, commands and submission. Trace [submission state and completion](../../Engine/RHI/Private/Commands/RhiCommandSubmissionService.cpp) into both native backends. Model lifetime from actual recorded/submitted use, with worker-scoped recording and explicit queue completion. Preserve Sparkle's graph-to-RHI barrier boundary and owned implementations. [NVRHI Programming Guide](https://github.com/NVIDIA-RTX/NVRHI/blob/main/doc/ProgrammingGuide.md)                                                                                                                                                                                                                                                                  | Common code hides an API-specific hazard, graph and RHI become competing state authorities, or CPU completion permits native reuse before all dependent GPU work retires.                                      |
| **NVIDIA Donut and Streamline**       | Keep explicit composition and vendor integration where its outputs are used. [Provider composition](../../Engine/Renderer/Private/Providers/RendererImageProviderStack.cpp) selects the concrete path. [Streamline frame evaluation](../../Engine/Renderer/Private/Streamline/StreamlineFrameEvaluation.cpp) owns the shared token/view protocol. SR and RR keep their distinct inputs, tags, capability checks and temporal semantics. [Donut dependency composition](https://github.com/NVIDIA-RTX/Donut/blob/e50042f4bbd762971cc90431261e967404855b81/thirdparty/CMakeLists.txt), [Streamline SR and RR references](../References.md#reuse-reconstruction-and-caches)                                                                                                          | A general provider layer duplicates settings or erases feature-specific signals. Native interop escapes its boundary or ordinary rendering depends on a vendor feature being available.                        |
| **AMD GPUOpen Cauldron / FidelityFX** | Keep renderer-level work in API-neutral passes, then compose and inspect each native backend separately. Start at the [backend factory](../../Engine/RHI/Private/Device/RenderDeviceBackendFactory.cpp) and follow [D3D12](../../Engine/RHI/CMake/D3D12.cmake) and [Vulkan](../../Engine/RHI/CMake/Vulkan.cmake) build composition. Keep descriptor, barrier, queue, interop and device policy beside the backend that can validate it. [AMD Cauldron architecture](https://gpuopen.com/news/radeon-cauldron-new-sdk-framework/)                                                                                                                                                                                                                                                  | Shared structures leak native types into Renderer or GameFramework, duplicate API-neutral policy across backends, or reduce Vulkan and D3D12 to a lowest-common-denominator path that loses required behavior. |

#### Architecture review for each batch

Before editing, check how the [primary reference](../References.md#primary-reference) handles the same responsibility.
If
it does not cover the subject, choose the relevant NVIDIA, Epic or AMD precedent from the table. Then trace the
equivalent Sparkle path.
A batch that spans multiple boundaries checks each applicable precedent. After editing, record the resulting file and
symbol chain, the invariant and its owner, the dependency direction and the reason for any deliberate difference. Apply
the review to support modules too, using the composition and placement examples where native rendering precedents do not
apply.

- **Epic.** A reviewer can locate the mutable game scene, the immutable submission, the render-thread-owned scene and
  the pass declaration, compilation and execution steps. Check that public headers expose contracts, concrete mechanics
  stay with their private owners, and typed pass declarations still describe what recording uses.
- **NVIDIA.** A reviewer can follow device and command ownership, resource use and queue completion, then locate the
  vendor SDK bridge and its callers. Check that device/resource policy has one owner, temporary data survives its actual
  lifetime and SDK integration remains explicit.
- **AMD.** A reviewer can find the shared rendering mechanisms and independently trace D3D12 and Vulkan build
  composition, native commands and resource handling. Check that native policy stays with each backend and equivalent
  caller-side policy is shared only where the contracts match.

Review the final source from level data and game-owned rows through a named graph pass, native commands on each backend
and retirement. Reject any batch that blurs these boundaries, even when it reduces lines. Keep recognizable existing
entry points where they already fit. Move or rename code when it clarifies ownership and include the whole change in the
count. Adopting an external framework or a new SDK remains a separate scope decision.

#### Verify source placement before moving code

The current folder is a starting point for inspection. For each touched responsibility, identify its current file and
target, its producer and callers, the state or resource it owns, and its thread or lifetime. Compare that role with the
actual entry point and dependency direction in the relevant NVIDIA, Epic or AMD reference above. Record the **current
path → responsible owner → proposed file and target**, including why the placement fits Sparkle. If the current owner
already fits, keep the code there. If a mixed file contains several owners, move only the responsibility whose boundary
is wrong.

| Rule                                                   | Apply it to the changed path                                                                                                                                                                                                                                                                                                                                                                                                                                                             |
|--------------------------------------------------------|------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------|
| **Visibility follows the caller.**                     | Keep a contract in Public when an actual module boundary requires it. Put algorithms, transient records, native translation, and owner-specific helpers in Private beside the state or workflow they serve. Follow includes and links from the caller to confirm the direction.                                                                                                                                                                                                          |
| **Separate orchestration, declaration and execution.** | The frame workflow assembles named passes. The graph builder owns resource-use declaration, the compiler owns scheduling/barrier planning, and the pass owns binding and dispatch. Follow the current boundary between [FrameGraph](../../Engine/Renderer/Private/FrameGraph/FrameGraph.h), [graph declaration](../../Engine/Renderer/Private/FrameGraph/Builder/PassResourceBuilderParameterBindings.cpp) and [pass execution](../../Engine/Renderer/Private/Passes/Core/ShaderPass.h). |
| **Place shared code with the shared invariant.**       | Scene composition owns the choice and complete set of texture references. The texture cache owns admission, residency and retirement for those references, and the shaders own sky sampling. Remove the role-specific cache entry point through the [shared texture decision](#shared-textures-and-sky-lighting). Prefer a concrete existing owner when two real consumers share the same semantics and lifetime.                                                                        |
| **Keep native and toolchain mechanics traceable.**     | RHI common code owns the cross-backend contract. D3D12 and Vulkan each own their native translation, resources, queues and diagnostics. Compose backends and SDKs at the existing boundary. Keep vendor code and its build settings with the integration that owns them. Keep GameFramework storage and loaders out of Renderer and RHI.                                                                                                                                                 |

After a move, trace the normal caller again. Verify headers, namespaces, exports, source registration, shader
registrations and CMake target membership as applicable, and build the real consumers on affected configurations. Check
that the old path has no live callers or duplicate implementation. Review neighboring files for coherence and record
moved lines separately from true net savings.

### Launcher and Editor visual acceptance

The current Launcher and Editor presentation is protected. Keep visible hierarchy, layout, styling and interaction
states
for retained workflows. Authorizing an internal reduction leaves any deliberate visual redesign or removal of a visible
control, surface or asset as a separate scope decision.

- **Freeze the baseline before the first affected edit.** Capture the current accepted Launcher and Editor from the
  actual products. Record source and binary identity, font/icon and artwork inputs, theme, window size, DPI and UI
  state. For the Editor viewport, also pin the scene, camera, rendering settings and API. Reuse an existing capture
  only when its inputs and presentation match. Keep the original baseline for the final comparison.
- **Launcher.** Preserve Quick Start's hero, scene cards and thumbnails, title/application icon, dark palette,
  typography, spacing, scroll behavior and pinned footer. Compare scene states and selection, resize and narrow
  layout, profile/API dropdowns, diagnostic controls, keyboard focus, and status or failure feedback. Ensure assets
  still stage and load from the prepared delivery layout.
- **Editor.** Preserve the title bar, icons and glyphs, palette, toolbar and viewport controls, panel layout, Outliner
  and Inspector hierarchy, menus, selected/toggled states and tooltips. Compare an actual scene with matching framing
  and panel state. Check viewport sizing, legibility, nested View and Show menus, and layout after resize. Apply the
  rendering image checks separately to changes that affect viewport content.
- **Compare and inspect.** Capture the affected views before and after at matched conditions. Exercise the supported
  100%, 150% and 200% DPI in the final acceptance and cover the relevant DPI and window sizes for each batch.
  Use app-native or offscreen captures or an isolated GUI session. Inspect side by side and use an image diff where
  the region is stable. Account for expected dynamic content and rendering noise. Missing glyphs or artwork,
  changed hierarchy, clipping, overlap, wrong selection or focus feedback, displaced controls and unintended
  viewport changes fail the comparison.
- **Keep the result.** Record the captures, affected paths and observations with the batch evidence. Repair regressions
  within the batch or keep it open and continue independent work. If the required native capture is unavailable,
  record the missing case and keep the visual gate open. A code cut or passing build alone cannot qualify it.

### Conditional changes

| Decisions                    | Scope for a candidate                                                                                                                                                                                                                                                        |
|------------------------------|------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------|
| RE-07 and GF-07              | Remove automatic batching only after the representative cost check. Preserve explicit instances, motion, parallel extraction and mesh/material reuse.                                                                                                                        |
| GF-06/08/09/15/16            | Narrow world scheduling, loading, resource stores and copied read views with a measured replacement. Check actual ownership first. LevelResources is already level-owned. Preserve parallel work, safe publication and settlement. Whole-world rollback stays outside scope. |
| ED-08/09/21–23               | Undo/redo, supported saves and overrides remain selected. Revisit only after replaying both authoring and reviewer workflows and recording a scope decision.                                                                                                                 |
| LA-25 and CO-06              | Prefer direct Qt composition with the current appearance and actions. Verify the real host, tool and relocated workspace consumers before retiring earlier Core layout paths.                                                                                                |
| AC-07, TX-05/06 and TS-03/04 | Use explicit catalog paths and prune optional input formats or catalog branches after checking retained consumers. Preserve source availability, manual acquisition errors, bounds and integrity checks.                                                                     |
| CP-08/09                     | Keep native DXIL and SPIR-V ABI checks, runtime reflection and public debug export. Read includes from the cook's source snapshot and preserve authored line mapping, dependency identity and symbol correlation through selected recooks.                                   |
| TP-03                        | Keep enkiTS native C++ startup rollback, pinned workers, task ranges and DLL staging. Prepare the pinned patch through the shared dependency materializer.                                                                                                                   |
| BU-06 and DO-01–03           | These decisions remain open. Local style validation applies. Future feature work and case write-ups have their own acceptance.                                                                                                                                               |

**Keep completed cuts closed.** Reference rendering and its export path, PTLAS, HDR display modes, vignette and
chromatic aberration, morph targets, Launcher build/cook/Clean UI and incident workflows, broad project discovery and
the retired Slang route stay outside the target. Count a residual only if it exists in the candidate baseline and its
last-use closure is proven. Keep retired mesh/texture/shader inspection panels, optional shader report modes, PLY-only
intake and FBX embedded-texture extraction out of the refactor. Preserve their live neighbors in the retained scope.
Earlier decision rows and estimates are in repository history.

### Lessons from the support reductions

These snapshots were remeasured from the committed trees with the Desktop inventory rule. The last row is the frozen
planning worktree.

| Snapshot                        | Repository | Graphics | Support | What the source comparison shows                                                                    |
|---------------------------------|-----------:|---------:|--------:|-----------------------------------------------------------------------------------------------------|
| 5f6339937                       |    109,598 |   62,709 |  46,889 | Starting point for this comparison                                                                  |
| bb568ed31                       |    105,899 |   62,516 |  43,383 | Launcher 5,723 → 2,729 lines                                                                        |
| 310812531                       |     98,122 |   63,147 |  34,975 | GameFramework 7,672 → 4,583, Editor 7,085 → 4,467, Core 5,049 → 2,604 and Application 1,967 → 1,227 |
| b36f3cec53 plus working changes |     91,121 |   60,816 |  30,305 | Further reductions in both groups, with several ownership moves still in the changelist             |

Support accounts for 16,584 of the 18,477 net lines removed across this range, about 90%. The largest early gain came
from narrowing obligations across owners. The repository net includes replacement lines and credits a moved
implementation only once.

Transfer the useful pattern to rendering. Give each policy one authority, remove its superseded callers and build paths
together, and charge moved code to its new owner. Keep bounded work and immutable publication through the smaller
workflow. Verify the retained product and failure paths before booking savings.

### Graphics review and refactoring stages

**Stage 0 — freeze the comparison.** Record the exact source inventory, staged products, SDK/driver/GPU, cooked scene
and shader identities, scene settings and tolerances before edits. Capture the selected frame paths on both APIs, one
resize and scene-switch sequence, and the lifetime or failure paths relevant to the proposed batch. Map the producer,
consumer, lifetime, recalculation trigger, queue/thread, failure and best existing owner. Save a per-owner before/after
count with the evidence. Bound each change to one logical simplification. Stage 0 earns savings only after a separately
reviewed implementation.

| Stage                                                  | Source-backed investigation and refactor boundary                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                        | Qualification required before credit                                                                                                                                                                                                                                                                                                                                                      |
|--------------------------------------------------------|--------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------|-------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------|
| 1. Frame composition and pass declarations             | Preserve the readable OnRender phase sequence in [FramePipeline](../../Engine/Renderer/Private/Frame/FramePipeline.cpp) and the [frame's graph construction](../../Engine/Renderer/Private/Frame/Graph/BuildRenderFrameGraph.cpp). Keep graph-facing declaration with the builder and command binding and dispatch with pass execution. Review each pass for repeated resource declarations or metadata with identical consumers. Trace the binding from [graph declaration](../../Engine/Renderer/Private/FrameGraph/Builder/PassResourceBuilderParameterBindings.cpp) to RHI layouts and the runtime cache. Consolidate only facts with one source and lifetime. Keep typed compute, raster and RT pass contracts.                                                     | Build actual callers. Compare read/write usage and exports, active pass order, barriers and binding values. Compile both shader outputs and exercise reload, including rejected layouts and stale generations.                                                                                                                                                                            |
| 2. Frame-graph compiler and execution plan             | Start at [resource and execution compilation](../../Engine/Renderer/Private/FrameGraph/Compiler/FrameGraphCompiler.cpp), the [graph plan](../../Engine/Renderer/Private/FrameGraph/Compiler/FrameGraphPlan.h) and the [recording plan](../../Engine/Renderer/Private/FrameGraph/Compiler/FrameGraphRecordingPlan.h). Trace metadata from registry to compile nodes and recording chunks. Test which fields can be borrowed or derived and which are distinct planning, recording or runtime snapshots. Preserve product roots, culling, queue assignment, aliasing intervals, barriers, waits and workers.                                                                                                                                                               | Exercise imported state, UAV/AS hazards, retained history, alias reuse, graphics/compute/copy dependencies and delayed completion. Compare graph/queue traces and CPU scheduling/recording cost. Exercise resize, rebuild, stale resources and shutdown.                                                                                                                                  |
| 3. Native RHI resource and recording lifecycle         | Review [D3D12 commands](../../Engine/RHI/Private/D3D12/Commands) and [Vulkan commands](../../Engine/RHI/Private/Vulkan/Commands), paired recording upload pages and descriptor allocators, native device/queue setup and retirement. [Common submission state](../../Engine/RHI/Private/Commands/RhiCommandSubmissionService.cpp) already reasons about queue tokens and completion. Share a small typed policy when real callers have equal lifetime, failure and concurrency rules. Keep Vulkan native family/layout/stage/access, dynamic rendering and synchronization, and D3D12 native heaps, states, fences and allocator reuse in their backend.                                                                                                                 | Qualify both native backends independently with real presentation, concurrent recording, copy/use/retire, descriptor reuse after delayed multi-queue completion, pressure/failure and resize. Check DXR and Vulkan RT build, refit and dispatch. Preserve operation ordering and overlap.                                                                                                 |
| 4. Render-scene ingestion, residency and frame handoff | Trace [range preparation](../../Engine/Renderer/Private/Scene/Preparation/RenderScenePreparation.cpp), [scene mutation](../../Engine/Renderer/Private/Scene/RenderSceneMutation.cpp), [mesh residency](../../Engine/Renderer/Private/Meshes/GpuMeshCache.cpp), [texture residency](../../Engine/Renderer/Private/Textures/TextureCache.cpp) and the [RT scene](../../Engine/Renderer/Private/Scene/RayTracing/RenderRayTracingScene.cpp). Look for repeated IDs, descriptors, upload state and per-frame copies. Give mutable facts one owner and publish the minimum ordered values needed by the render scene. Keep separate cache policy where texture and geometry have distinct residency rules. RE-07 remains conditional, with explicit instance groups retained. | Compare immutable frame handoff, first correct frame, peak commit/VRAM, overlap and pacing under scene switch, camera cut, streaming, delayed upload and skeletal motion. For RE-07 measure instances, draw and dispatch counts, BLAS/TLAS traffic and quality-equivalent CPU/GPU timings.                                                                                                |
| 5. Lighting, shaders and image providers               | Follow [scene rendering passes](../../Engine/Renderer/Private/Passes/Scene/SceneRenderingPasses.cpp), [real-time path tracing](../../Engine/Renderer/Private/Passes/Lighting/RealTimePathTracerPasses.cpp), [lighting shaders](../../Engine/Assets/Shaders/Passes/Lighting) and [Streamline frame evaluation](../../Engine/Renderer/Private/Streamline/StreamlineFrameEvaluation.cpp). Compare repeated registration, bindings, defaults, material evaluation and frame/tag preparation. Retain the distinct estimators and temporal/spatial work, both GBuffer algorithms, both tracing mechanisms where consumed, and SR/RR-specific tags and signal semantics. Reuse shared Streamline ownership where it covers the invariant.                                       | Verify DXIL/SPIR-V reflection, signal units, Cornell Box lighting and temporal controls, alpha/two-sided agreement, exposure and debug outputs. Compare supported DLSS SR and RR with fixed guided inputs and image/time budgets. Exercise unsupported and failed feature admission and history resets. Record actual SDK/device/API support separately from base renderer qualification. |
| 6. Shader/native diagnostics and integration           | Trace [RHI shader load](../../Engine/RHI/Private/Shaders/GlobalShaderMapLoading.cpp), shader compiler publication, [native crash identity](../../Engine/RHI/Private/Diagnostics/GpuCrash/GpuCrashIdentity.cpp) and the [crash session](../../Engine/RHI/Private/Diagnostics/GpuCrash/GpuCrashSession.cpp). Separate admission, lazy lookups and final lifetime checks. Share repeated receipt/metadata handling only for an equal input and decision. Retain DRED, Vulkan checkpoints, Aftermath markers, bounded callback settlement and source/symbol correlation.                                                                                                                                                                                                     | Check a real shader cook/reload from its normal entry point, mismatch and cancellation, and a native diagnostic or existing replay under the applicable owner. Confirm the capture labels and matching symbols resolve to the exercised binary on each supported path.                                                                                                                    |

Inside Renderer, the graph, frame pipeline, binding/pipeline, shader parameters and general resources represent
**9,558** lines to inspect. Scene ingestion, handoff, view preparation, RT scene and mesh/texture residency represent
**9,071**. Passes, image providers and the remaining owners represent **7,464**. Initial savings allocations are 3,200,
2,850 and 1,750. Inside RHI the D3D12 and Vulkan branches contain **8,992** and **12,407** lines, with **8,348** in
common owners including build and diagnostics. Initial allocations are 2,400, 3,400 and 2,400. These are disjoint
measured owner slices. Stage review scopes can overlap. Assign a final diff to one owner per line. The shader allocation
covers duplicated scaffolding and truly shared semantics before any consideration of algorithm changes. If those changes
fall short, review the allocation against the evidence.

#### First investigations

- **Parameter ownership.** DeclareParameterUsages is the graph-facing entry point. Trace which payloads are graph
  dependencies, which are external descriptor tables, and where texture depth-read usage differs from depth-write.
  Put dispatch descriptors at the smallest shared boundary. Keep generation validation at admission and native binding
  at execution. The initial dependency correction is small relative to the 7,800-line allocation.
- **Planning versus execution state.** The transient plan derives physical descriptors from the registry. After any
  replacement GPU allocations, barrier planning seeds the recording baseline and the state it advances. Preserve both
  meanings. Exercise plan reuse and rebuild, and capture native evidence before changing queue-release transitions
  through Common or resource hazards.
- **Parallel recording ranges.** The recording plan owns chunk boundaries and the worker cost rule. The executor
  owns the ordered leases that go to submission. The initialization lease and coordinator-only passes run on the
  coordinator. A failed worker must settle the rest of its range before the batch is discarded. Exercise worker and
  serial recording, initialization, and rejected submission on both backend paths where applicable.
- **Native duplication versus API detail.** The two recording upload page implementations are a better first comparison
  than trying to share command lists. Trace page growth, CPU mappings, alignment, recording-thread ownership, frame
  reuse and completion before proposing one mechanical policy. Vulkan's dynamic-rendering attachment open/close state
  and D3D12's render-target binding differ by design. Start
  from [Vulkan recording](../../Engine/RHI/Private/Vulkan/Commands/VulkanRenderCommandGraphics.cpp)
  and [D3D12 recording](../../Engine/RHI/Private/D3D12/Commands/D3D12RenderCommandGraphics.cpp) when checking where
  sharing should stop.
- **Neural graphics integration.**
  [DLSS Super Resolution and Ray Reconstruction](../../Engine/Renderer/Private/Streamline/StreamlineDlssProvider.cpp)
  share native feature lifetime, frame admission, and evaluation. Both use the same frame-token and view-constants
  protocol. Preserve Ray Reconstruction's additional configuration and distinct noisy color, material and hit-distance
  inputs. The renderer retains each disabled feature until its last submission completes and reuses the same viewport
  owner if the feature is re-enabled before retirement.

  SparkleEngine currently initializes its Streamline runtime on D3D12. Exercise SR and RR on that setup, verify
  initialization rejects those selections on Vulkan, and run Vulkan with the ordinary renderer settings. Keep the
  device capability check and the independent renderer startup
  path. [Streamline runtime](../../Engine/Renderer/Private/Streamline/StreamlineRuntimeSupport.cpp)

### Shared textures and sky lighting

**Decision SH-03.** Treat a sky image as an ordinary texture asset. Scene/view composition chooses the environment image
and fallback. The sky pass and existing lighting shaders interpret the image as radiance using their projection,
sampler, tint and brightness. Retained ReSTIR and ray-miss lighting continue to use that same environment binding.
Texture handling takes its decisions from the asset and resource properties.
The [engine texture requests](../../Engine/TextureCookRequests.txt) use the same format as the
[Showcase requests](../../Projects/Showcase/TextureCookRequests.txt). Preserve the required default product paths and
include both request files when checking whether a texture cook can be reused.

| Boundary                                     | Refactor requirement                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                |
|----------------------------------------------|-------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------|
| **Texture cooking and validation**           | Use the normal texture recipe, cooked artifact and relative reference validation. Color space, HDR encoding, extent, format and mip policy are ordinary texture inputs. A built-in default may be authored as data, with linear HDR retained where required. Keep EXR, RGBA32F and BC6H on the shared route. The scene may reject an image incompatible with the sky shader's sampling contract.                                                                                                                                    |
| **Texture request, ownership and residency** | Render-scene composition supplies the complete set of texture references required by its consumers. The cache accepts those references through one entry point and uses the same canonical identity, deduplication, async read/decode, upload, descriptors, budgets and retirement. Compatible references to the same cooked image share storage even when they serve different consumers. Keep real format/view distinctions. A role change alone cannot create a new texture identity, residency tier or load path.               |
| **Where to start**                           | [Cooked texture paths](../../Engine/Assets/Private/Cooked/CookedAssetPaths.cpp) admit relative references under the cooked texture root. Keep both texture-root-relative paths and existing material references prefixed with `Textures/`. [TextureCacheRequests.cpp](../../Engine/Renderer/Private/Textures/TextureCacheRequests.cpp) resolves references at scene admission and shares residency across references to the same file. Keep request assembly, semantic defaults and missing-asset diagnostics with their consumers. |
| **Sky use**                                  | Keep the sky-specific binding and sampling at [the sky shader](../../Engine/Assets/Shaders/Passes/Lighting/Sky/Sky.hlsl) and [shared environment sampling](../../Engine/Assets/Shaders/Lighting/Sky.hlsli). Bind an ordinary texture to the graph resource and declare reads wherever that environment contributes. Preserve background appearance, indirect light, previous-frame behavior and environment changes. Sampler names describe filter and addressing state.                                                            |

**Failure cases to exercise.** Bind the same compatible cooked image to two consumers and verify one decode, upload and
resident resource. Replace the sky while another consumer still needs the old image, then complete a slow upload from
the prior scene. Verify that live references survive, stale completions cannot replace the active binding and released
resources retire after GPU use. Exercise custom, default, missing and corrupt textures through the ordinary path and
verify the existing scene failure/default behavior. Compare equivalent HDR precision, sampling and both background and
indirect-light output on D3D12 and Vulkan. Count the complete change, including the code that gathers texture
references. Shared functionality should eliminate a special path or duplicate policy across real consumers.

### Support work alongside graphics

| Owner                                            | Highest-value investigation                                                                                                                                                                                                                                                                                                                                                             | Consumer and acceptance boundary                                                                                                                                                                                                         |
|--------------------------------------------------|-----------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------|------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------|
| Content and shader tools                         | Compare [import dispatch](../../Tools/Import/SourceImporters/Private/SourceSceneImporter.cpp), scene/texture admission and the three cook invocations. Remove dead input branches through the retained scene catalog. Review common compile/result and publication metadata across DXIL and SPIR-V, and keep native reflection with its producers.                                      | Preserve Bistro FBX, glTF/GLB, skeletal playback, accepted outputs and actionable failures. Recook representative assets and both shader targets. Correlate debug symbols and reject incomplete or incompatible products.                |
| World and hosts                                  | Apply the [minimal GameFramework decision](#minimal-gameframework) to the game/load/renderer submission route and the common [Editor](../../Engine/Application/Private/Editor/Host/EditorApplication.cpp) and [Game](../../Engine/Application/Private/Game/GameApplication.cpp) phases. Look for duplicated presentation state and snapshot projections with matching validity windows. | Preserve typed range-friendly storage, scene editing ownership, async cancellation, handoff and independent loading/recording. Check prepared Editor and Game, repeated scene changes and cancellation during decode and before install. |
| Editor and Launcher                              | Follow consumers of [Editor history](../../Engine/Editor/Private/Scene/Transactions/EditorTransactionHistory.cpp), settings and viewport products. Keep Launcher tied to real readiness. Run the existing authoring/walkthrough decision gate before any persistence/history retirement. Concentrate on duplicate state or exclusive work of approved cuts.                             | Preserve Quick Start, runtime settings and debug views, matching Editor/Game launch, reset/reload and useful failures. Protect accepted saves and distinguish transient UI intent from authored edits.                                   |
| Foundations                                      | Trace [Core](../../Engine/Core), [Platform](../../Engine/Platform) and [ToolSupport](../../Tools/Support/ToolSupport). Simplify leftover forwarders and duplicated path or input decisions where the same owner can make the decision once.                                                                                                                                             | Keep Core product-independent and preserve native thread affinity, focus/input behavior, useful cancellation and callback lifetimes. Exercise actual shared-library consumers and the supported product layouts.                         |
| Showcase and content                             | Review [Assets](../../Engine/Assets) contract/level/publication owners and [the Showcase catalog](../../Projects/Showcase/Levels.catalog) as distinct lifetimes. Remove obsolete projections or format scaffolding only after walking readers and writers. Preserve [workspace composition](../../Engine/Assets/Private/Workspace/WorkspacePaths.cpp).                                  | Keep the supported scenes and publication guarantees. Check loader and cooker agreement, partial failure, stale products, retry and accepted authored output. Binary asset deletion earns no line savings.                               |
| Build, third-party and repository infrastructure | Review [presets](../../CMakePresets.json), [dependency recipes](../../ThirdParty), staging and maintenance ownership. Eliminate duplicate setup or recovery policies only through the supported entry point.                                                                                                                                                                            | Keep Rider, both API/SDK routes, debugger and NVIDIA products, pinned acquisition, parallel recipes and safe cache coordination. Check cold and warm routes, failure/rehydration and the reviewer bundle separately.                     |

### Implementation and evidence gates

1. **Start from a stable owner and a falsifiable claim.** Give the next prompt a stage, one path to trace, a
   maintained-line baseline and a narrow result. Name the capability/decision IDs, current owner, last consumer,
   dependencies and expected source deletion and replacement. Record any overlap with another batch. Begin with Stage 0
   and the Stage 1 graph/parameter boundary. Use that small change to test the method and qualify both APIs before
   widening the graph/RHI work.
2. **Preserve design and code style.** Keep workflow functions readable through intent-based verbs such as preparing the
   frame, compiling the graph and submitting owned work. Keep resource lifetime, native translation, decoding, sampling
   and error handling inside cohesive operations. Generalize over the same invariant with real consumers. Prefer direct
   typed contracts, small meaningful locals and explicit composition. Use concrete types and direct calls. Introduce no
   Sparkle-owned templates. Justify any retained compile-time boundary in touched code by naming its consumer and
   invariant. Use names and structure to explain routine work, and keep comments for critical constraints the code
   cannot express. Removing comments alone does not qualify as a functional refactor. Exclude formatting churn, dense
   boolean expressions, bundled statements, new dispatch wrappers, folder moves, generated copies and relocation into
   vendor code from reduction strategies. Follow the [expression rules](../CodeStyle.md#expressions-and-decisions)
   and [function responsibilities](../CodeStyle.md#function-responsibility-and-orchestration). Keep beneficial small
   boundaries.
3. **Prove the changed mechanism.** Use Empty for startup and teardown, Sponza for the source-to-present walkthrough and
   overlap, Cornell Box for controlled lighting/material signals, Cesium Man for animation and motion, and Bistro for
   FBX and larger content where the change needs those consumers. Freeze outputs and tolerances before edits. Compare
   both API runs at equivalent settings. Separate instrumented captures from optimized timings. Check CPU/UI and render
   work, GPU queue intervals, frame pacing, memory peaks and steady state, visibility/material/temporal output and
   failure recovery. The [Roadmap limits](../Roadmap.md#runtime-requirements) apply, including the 1080p 95th-percentile
   33.33 ms frame requirement. Use [Engineering's verification and evidence rules](../Engineering.md#verification) for
   the claim and environment.
4. **Preserve evidence that demonstrates the role.** Keep a trace from C++ declarations to DXIL/SPIR-V and GPU dispatch,
   a real frame-graph/queue/lifetime investigation, a controlled lighting and SR/RR study when supported, and a usable
   native debugging reproduction or scoped open gap. Explain the math, units, expected result, failure modes, ownership
   and rejected alternatives. Keep scripts and instrumentation with a real consumer and preserve temporary evidence
   outside product code.
5. **Account for the complete replacement.** Recount the actual candidate, including new files, shader variants,
   build/configuration and adapters. Record Graphics and support lines, share, measured net by owner and remaining gap.
   Use the footprint as a progress view. Accept savings for landed, verified changes and track runtime, image or
   performance gates separately. If a candidate misses its allocation while meeting the technical goal, keep the
   evidence and carry the gap forward. Reopen scope explicitly if the remaining 66k distance requires dropping a
   recorded capability.
