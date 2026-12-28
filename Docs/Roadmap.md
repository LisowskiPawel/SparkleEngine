# Roadmap

[Goals](Goals.md) | [Engineering](Engineering.md) | [Scope decisions](Implementation/PortfolioScopeDecisions.md)

This roadmap sets outcome priorities and product limits. The scope record owns module choices and their qualifications.

## Current priority

Finish a smaller, understandable engine whose retained behavior works end to end. Reduce support-system complexity while preserving owned rendering, concurrency, native diagnostics and the selected portfolio capabilities.

The local workflow builds Launcher, Editor and Game, cooks selected scenes and runs them from Launcher.

## Current development goals

1. **Focus the engine.** Complete approved removals and reshape surviving systems around the reduced scope, preserving thread, data and resource-lifetime boundaries.
2. **Establish correct rendering.** Verify the real-time lighting path, scene/material meaning, animation, temporal behavior and image quality on both APIs.
3. **Make inspection useful.** Provide intentional scene defaults, runtime controls, native debugging and clear source/architecture entry points.
4. **Meet product limits.** Measure frame time, startup, cancellation, memory and stability under declared conditions.

Track image, performance, native-API and diagnostic checks against the build and cooked inputs exercised.

### PBRT Landscape showcase

Support the full [PBRT Landscape glTF conversion](References.md#scene-sources) as a real-time path-traced showcase on
D3D12 and Vulkan. Bring up the core variant and qualify the extended variant for the showcase. Run it through Sparkle's
normal glTF import, cook and launch workflow. Preserve shared meshes and authored instance transforms through GPU scene
publication and ray tracing. Keep the scene available as a separately acquired example with its source revision and credits.

Qualify the full scene on both APIs. Verify the cooked placement count and geometry reuse, and capture the authored
cover view and views that expose foliage cutouts, diffuse transmission and water refraction. Use the supplied HDR sky and
compare captures with the published glTF references, recording differences in materials, camera and lighting. Record
time to first correct frame, peak system and GPU memory, and frame-time percentiles for a repeatable camera run on
declared hardware and settings. Apply the runtime limits below and publish the captures and measurement conditions
with the showcase.

## Runtime requirements

### Hardware

General prerequisites are Windows 11 x64 24H2 or newer, four physical cores/eight threads with SSE4.1, 16 GiB RAM and 8 GiB GPU memory. These floors do not establish support for a lower-end machine.

D3D12 requires feature level 12_1, Shader Model 6.6 and DXR 1.1. Vulkan requires 1.3 and the full rendering/RT, layout, descriptor, address and synchronization feature set used by the frame. Version support alone does not qualify the full rendering feature set. Report missing requirements before attempting the unsupported path.

### Time, memory and storage

| Operation | Limit on the benchmark system |
| --- | --- |
| First responsive UI or intentional Game output, cold file cache | 15 seconds |
| Default example selected to first correct frame | 30 seconds; other selected examples 60 seconds |
| Quit or cancellation | Game 5 seconds; Launcher/Editor finish owned work in 10 seconds |
| Runtime memory high-water | Process commit 12 GiB; tracked local GPU memory 7 GiB; no growth across repeated loops |
| Source preparation | Cold sync/configure/build/cook 120 minutes; warm no-change replay 15 minutes; peak system memory 32 GiB and working storage 100 GiB |
| Local Launcher readiness refresh | 5 seconds, with download/process time reported separately |

### Frame-rate test

Target at least 30 FPS at 1920x1080 under declared quality settings: presented, CPU and GPU 95th-percentile frame times must each be at most 33.33 ms. Qualify both APIs without reducing promised quality or counting generated frames. The execution plan owns the fixed measurement protocol and environment.

### Starting settings

Provide intentional, documented defaults and a reliable return to the supplied state. Keep normal presentation settings distinct from controlled benchmark settings.

## Later development

Develop two connected bodies of evidence: classical CPU/GPU/resource-lifetime studies with a difficult debugging case, then owned neural graphics with checked data, models, operators and held-out evaluation. Model production follows the classical-study results; final reproduction should explain both bodies of work.

Strengthen lighting/sampling and materials before extending reconstruction and caches. Qualify the retained DLSS path, then selected NRD/RELAX and AMD FSR work; XeSS remains a deferred comparison. Broader volumetrics, SHaRC, NRC and neural texture compression follow their required inputs. Finish SHaRC, including delivery and reproduction, before NRC production; neural texture compression requires the classical results and need not wait for NRC.

Use the [case framework](Goals.md#the-three-cases) to explain useful results and guide later development. Additional research, external adoption and another developer's source build are optional evidence, not prerequisites for inspecting the portfolio.

## Supporting-system simplification

Reduce maintained support code before adding optional capabilities. Retain a supporting system only for a real rendering, iteration, diagnostic or reproduction need. Prefer complete removals and direct library mechanisms over replacement frameworks; account for replacement and moved code in net savings.

The [accepted scope](Implementation/PortfolioScopeDecisions.md) owns exact selections and conditional cuts. The same record links to workflow evidence and outstanding qualification.

## Choosing the next task

Prefer an unmet dependency, a useful rendering improvement or a simplification that closes an evidence gap. Choose a bounded outcome and meaningful acceptance before implementation; reuse earlier observations only while their relevant inputs remain valid.

Use the [performance method](Engineering.md#performance-and-images) and [capability goals](Goals.md#technical-development) to choose evidence worth keeping. Analyze available results before adding more diagnostics infrastructure.
