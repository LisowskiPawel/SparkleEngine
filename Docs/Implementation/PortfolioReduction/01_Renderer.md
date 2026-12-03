# Renderer: staged reduction plan

[Execution order and shared delivery rules](README.md) | [Closed scope record](../PortfolioScopeDecisions.md) | [Engineering](../../Engineering.md)

Remaining: partial Stage 0 qualification and **four delivery stages (1-4)**. The [shared stage protocol](README.md#stage-protocol) applies. Remove each verified stage in its delivery change and list only unmet work in partial stages.

**Execution order: 01 of 21 (first focused visit).** Start: Stages 0-1 in Wave 1. Resume / dependency: Stages 2-4 in Wave 7, after runtime/content contracts are narrowed. Use the [stage queue](README.md#suggested-execution-order) for ready work. Dominant owners can change this module earlier as part of an owned change.

## Outcome and ownership

Keep one focused real-time path-traced renderer and its owned frame graph; remove the independent offline/reference renderer and unused presentation modes across the repository.

**Retain:** Frame graph, raster and ray-traced GBuffer, inline/ray-pipeline shader paths, ReSTIR indirect, TLAS refit, DLSS SR/RR, subsurface, alpha/two-sided parity, automatic/manual exposure and signal views. Preserve separate render-thread ownership, parallel preparation/recording and queue overlap.

**Target flow:** Game-owned immutable scene deltas -> parallel render preparation -> owned frame graph -> native RHI contexts/queues -> checked real-time output and fence retirement.

Dominant execution owner for: AP-03, RE-01, RE-02, RE-03, RE-04, RE-05, RE-06, RE-07, RE-08, RE-09, RE-10, RE-11, RE-12, RE-13, RE-14, RE-15. Cross-module deletion/refactoring is authorized for this owner's complete system; keep touched module dependency/lifetime rules.

## Adapt the surviving design

- **One lighting owner:** after Reference retirement, narrow host-facing settings, scene/frame inputs, render-state ownership, pass scheduling and output contracts to the retained real-time path. Remove Reference-only mode dispatch, accumulation/export state and shared fields with no real-time consumer. Both GBuffer algorithms, subsurface and other selected controls remain real choices.
- **Explicit retained passes:** compose the frame from recognizable per-pass operations and typed resource/parameter contracts. After display/lens and conditional automatic-batching cuts, remove unused graph edges, resources, shader permutations, grouping keys and policy branches through their consumers. Keep authored instances, existing temporal inputs needed by real-time rendering, parallel preparation/recording and queue lifetime.

**Structural acceptance:** map the complete retained frame on both APIs, exercise both GBuffer routes and animated geometry, and compare resources/state/branches plus the required image/cost bounds. Reject a one-option lighting selector, combined mega-pass file or blanket deletion of temporal/capture resources still used by the frame.

**References used in the stages.** [Integration precedents](../../References.md#integration-precedents), [Code organization examples](../../References.md#code-style), [Color and presentation references](../../References.md#decals-grading-and-hdr), [glTF and material references](../../References.md#path-transport-and-materials), [Native tools and APIs](../../References.md#tools-and-apis). Each prompt identifies the counterpart and the local source shape to accept.

Apply the [shared before/after design gate](README.md#reshape-the-surviving-design) within the existing owning stages; these requirements do not authorize additional feature cuts.

## Footprint and reduction obligation

Containing module baseline: **619 files / 36,806 physical code/script lines**. Assigned cross-module whole-file retirement candidates: **53 files / 3,095 lines**; assigned shared spans: **57 lines in 1 files**. These are unique allocations from the [ledger](README.md#footprint-and-size-targets), not a guaranteed net diff. Required replacements/callers, moved code and new retained behavior are accounted there. Data-only changes do not count as native code savings.

Measured containing scopes that need a smaller replacement (overlapping; **not deletable totals**):

| Decision | Existing shared/replacement scope |
| --- | --- |
| AP-03 | 2 files / 310 lines |
| RE-07 | 2 files / 521 lines |
| RE-13 | 8 files / 132 lines |

## Named retirement closure

These are source-audit seeds for the owning stages, including indirect code/build/data paths. Follow the shared last-consumer fixed-point procedure; names alone are not a blind delete list. Refresh actual callers before editing. Remove a closure row only when its owning stage is verified complete; split a partially delivered row rather than retain a completed diary. Full third-party runtime/build removals require their own last-consumer proof.

| Decision / owning stage | Direct system and secondary retirement to close | Protected surviving consumers / boundary |
| --- | --- | --- |
| RE-04, AP-03; stage 1 | Independent Reference PT and all artifact/session machinery. Close render-mode/CVar/UI/defaults, accumulation/convergence/checkpoint/resume, work/session graph/resources, dedicated shader registrations/includes, Application artifact encoders/writers/publication, readback queues, CLI/export/cook/package expectations and obsolete validation/docs. Repeat for helpers made unused by those deletions. | Real-time tracing/RNG/material/light math, ordinary screenshots/readback, TinyEXR input, required symbols/source and frame graph; academic external references are not executable Reference code. |
| RE-13; stage 2 | HDR display/output-color modes beyond SDR. Retire output policy selectors, settings persistence/defaults/UI, display-specific metadata/color-space negotiation, calibration/export branches and exclusive shader parameters; trace neutral RHI enums/helpers for remaining consumers. | Linear/HDR lighting math, EXR/HDR texture input, BC6H/RGBA32F textures, correct SDR presentation and retained neutral format support. |
| RE-14; stage 2 | Vignette/chromatic-aberration effects. Retire shader/pass helpers, registrations, constant-buffer fields, settings/CVars/UI/persistence/defaults and otherwise unused resource/graph bindings. Rebuild both native shader targets/layouts. | Exposure, tonemapping, reconstruction, other kept signal/debug outputs and ABI alignment. |
| RE-07; stage 3 | Automatic mesh grouping/batch policy. Retire grouping/planning/cache/dirty invalidation state, batching-only render extraction fields and corresponding settings/UI/shader flags if the qualified direct path replaces them. | Explicit authored instance groups, resource reuse, data-oriented instance packets, parallel extraction/recording and frozen quality/performance/memory bounds. |

## Retained frame and recording vocabulary

Keep `RenderFrame` for frame-slot scene/view data and `RenderFrameGraph*` for topology/resources. `PassCommandContext` is narrower than `RenderCommandContext`; native recording contexts stay backend-private. Name queues for their payload. Avoid general context/service/resource bags.

## Stage 0: freeze the remaining real-time baseline

Continue from the [recorded baseline](../../../build/validation/portfolio-reduction/renderer-stage-0/BASELINE.md), [source/design checkpoint](../../../build/validation/portfolio-reduction/renderer-stage-0/REPORT.md) and [frozen checks](../../../build/validation/portfolio-reduction/renderer-stage-0/CHECKS.md).

- After the pinned Knight texture batch publishes, capture both APIs and GBuffer routes at 0, 0.5 and 1 s. Record resolved controls, camera, clip, temporal identity and raw signals.
- Finish the retained Sponza investigation under the frozen presentation setting. Trace the outlier paths in indirect lighting and check material coverage and image comparisons on matching inputs and temporal state. Resolve the CornellBox shadow-support disagreement and bound the direct-light energy comparison at the frozen rectangle and camera. Keep failed and unmatched comparisons unqualified.
- Repeat the frozen ShippingGame cost workload three times per case and API after the cook and build activity settle. Record process commit and tracked device allocation high-water. Capture displayed-frame timing with an available trace session. PresentMon session admission was denied.

Record results in the ignored baseline evidence. Apply [CodeStyle](../../CodeStyle.md) to repairs and follow the [shared diagnostic protection rules](README.md#renderer-and-rhi-diagnostic-retention). Remove the section and its queue entry when the frozen baseline checks are complete.

## Stage 1: Delete the independent Reference renderer as one system

Decisions: RE-04, AP-03.

Continue from the [isolated candidate and checks](../../../build/validation/portfolio-reduction/renderer-stage-1/REPORT.md) and the [frozen qualification bounds](../../../build/validation/portfolio-reduction/renderer-stage-0/CHECKS.md).

- For D3D12 ray Bistro and CesiumMan's first pose, match resident textures and prior-frame inputs, then locate the first differing native lighting signal. Establish repeatable initial and temporal inputs for Vulkan Sponza before judging the candidate. Pair the remaining final frames without accepting existing lighting differences as a baseline.
- Finish live scene-edit invalidation, remaining provider and native capture failure coverage, and shutdown with admitted capture work through the retained owners in the frozen checks. Exercise the sequential scene switches reported in the [Showcase Stage 3 matrix](../../../build/validation/portfolio-reduction/showcase-stage-3/REPORT.md#prepared-runtime-matrix).
- Resolve the peak commit overruns on both APIs. Complete matched cost measurements on the refreshed candidate, including tracked device high-water and displayed-frame timing. PresentMon session admission was denied.
- Reconcile the isolated retirement patch with concurrent Editor changes and adopt it as one change after qualification. Verify ordered composition through the real-time graph and native capture through its consumer. Check the owning paths for forwarding, duplicate state and avoidable [templates](../../CodeStyle.md#templates). Recook active outputs and verify the registrations, TinyEXR input, package membership, shared consumers and CodeStyle against the closure manifest. Record the final footprint including all replacements.

Use the [shared stage protocol](README.md#stage-protocol) and [diagnostic protection rules](README.md#renderer-and-rhi-diagnostic-retention). Remove this section, its queue entries and its closure row once the required checks pass.

## Stage 2: Remove advanced HDR display and lens effects

Decisions: RE-13, RE-14.

**Implementation prompt:**

```text
Implement Stage 2 of Docs/Implementation/PortfolioReduction/01_Renderer.md: Remove advanced HDR display and lens effects.

Apply the shared Stage protocol in Docs/Implementation/PortfolioReduction/README.md#stage-protocol.

Required delivery:
Keep one explicit SDR presentation/output-color policy. Remove HDR display selection/metadata/branches and vignette/chromatic-aberration parameters, shader stages/settings/UI/defaults. Preserve EXR/HDR lighting inputs, internal linear/HDR math, sky environments and ordinary screenshot output. Keep resource transitions and CPU/shader ABI in sync.

Acceptance criteria
- Reference shape. Study ITU HDR, Windows Advanced Color and Vulkan HDR metadata in Docs/References.md#decals-grading-and-hdr. Keep linear lighting, output transform and swap-chain presentation as distinct responsibilities. The present path has one SDR contract and no lens/HDR-display routing or duplicate CPU/shader parameters.
- No removed display/lens setting survives a profile or persisted option. SDR output, exposure/reconstruction and raw signal checks match defined tolerances on both backends. Runtime image parity is checked after regenerated shaders, not inferred from a host build.

Failure modes to reject
- HDR display retirement deletes linear/HDR lighting inputs or a stale settings/shader field keeps a removed effect alive.
- Regenerated CPU/shader layouts disagree or SDR/exposure/reconstruction output regresses.
```

## Stage 3: Remove automatic mesh batching only through its cost gate

Decisions: RE-07.

**Implementation prompt:**

```text
Implement Stage 3 of Docs/Implementation/PortfolioReduction/01_Renderer.md: Remove automatic mesh batching only through its cost gate.

Apply the shared Stage protocol in Docs/Implementation/PortfolioReduction/README.md#stage-protocol.

Required delivery:
Keep explicit authored instance groups and shared geometry/material resources; remove only automatic grouping/cache/planner policy if the chosen direct path stays within fixed retained-scene CPU/GPU/memory budgets. Preserve data-oriented instance packets, parallel extraction/recording and stable object identity. If a smaller parallel equivalent cannot meet the gate, retain the necessary optimized mechanism and leave this stage open.

Acceptance criteria
- Reference shape. Study glTF 2.0 specification in Docs/References.md#path-transport-and-materials and NVRHI Programming Guide in Docs/References.md#tools-and-apis. Trace authored instances to shared mesh/material handles and direct parallel recording. Keep identity and range preparation out of submission. Accept the smaller path only within the existing cost bounds.
- Compare Knight and Bistro geometry counts, draw/dispatch/build costs, CPU/GPU frame distributions and peak memory with equivalent images. Removing automatic batching cannot imply per-instance geometry duplication, serial loops or deleting explicit group support.

Failure modes to reject
- Automatic batching removal also deletes explicit instances, duplicates geometry or serializes extraction/recording.
- The direct path violates frozen frame/memory/image bounds; the cut is declared passed despite an inconclusive comparison.
```

## Stage 4: Simplify the surviving real-time frame path

Decisions: RE-01, RE-02, RE-03, RE-05, RE-06, RE-08, RE-09, RE-10, RE-11, RE-12, RE-15.

**Implementation prompt:**

```text
Implement Stage 4 of Docs/Implementation/PortfolioReduction/01_Renderer.md: Simplify the surviving real-time frame path.

Apply the shared Stage protocol in Docs/Implementation/PortfolioReduction/README.md#stage-protocol.

Required delivery:
Collapse mode-routing/state wrappers and repeated representations made obsolete by stages 1/2. Keep frame-graph ownership, resource/queue lifetime and the selected algorithms. Repair surviving producer/consumer boundaries through RHI and ShaderAssets without a renderer rewrite or new rendering SDK feature campaign.

Acceptance criteria
- Reference shape. Study Epic Render Dependency Graph in Docs/References.md#code-style and Falcor graph compilation in Docs/References.md#integration-precedents. Read graph construction, compile/invalidation and recording as distinct steps. Typed pass parameters expose dependencies and each pass owns its shader/resource mechanics instead of expanding a frame-wide coordinator.
- A specialist can trace GBuffer -> transport/reuse -> reconstruction -> exposure -> SDR and identify resource resets, temporal resets and queue dependencies. Preserve failed and inconclusive comparisons. Current real-time image/Vulkan startup/material-parity issues remain open until actually observed fixed; removal builds do not close them.

Failure modes to reject
- Mode consolidation hides a rendering/queue dependency defect or deletes a retained GBuffer/lighting/debug route.
- Old and new state/parameter representations remain, or new global locks/drains remove frame parallelism.
```

## Cleanup stage

**Implementation prompt:**

```text
Implement the cleanup stage in Docs/Implementation/PortfolioReduction/01_Renderer.md. Review Engine/Renderer across the whole owner and its real callers. Ship ready deletions in the current session.

Apply the shared Stage protocol in Docs/Implementation/PortfolioReduction/README.md#stage-protocol.

Start with frame graph preparation and recording, pass diagnostics, resource binding and provider startup. Delete redundant host logging and debug formatting with no consumer. Before removing a preparation-side range check, trace the admitted range through scene submission to use. Preserve binding, output and lifetime guarantees at their owners. Preserve the graph failure cause, named pass scopes, useful timing and memory evidence, captures and selected signal views. Treat diagnostics visible to a graphics reviewer as valuable only when they have a live Sparkle consumer and a comparable NVIDIA precedent.

Exercise affected graph creation and real-time execution on each affected backend. Use the existing capture or signal view to check the retained pass identity and diagnostic output.

Acceptance criteria
- Reference shape. Study Falcor pass profiling in Docs/References.md#tools-and-apis and NVIDIA engineering standards in Docs/References.md#code-style. Keep pass scope and graph failure evidence with their existing owners. Delete only proven nonessential formatting and duplicate checks so a pass reads as record work, with RHI submission and diagnostic mechanics outside it.
- Review FrameGraph and RenderCoordinator templates for concrete entry points where all callers follow the same path. Preserve typed pass dependencies and parallel recording.
```

## Ownership handover

Before closing the last stage, read the surviving implementation with its callers and explain its data flow, invariants, threading, failures and destruction in plain source-oriented terms. Remove newly unused state/types/files/build membership, temporary validation code and duplicated comments/docs. Keep evidence outside active plans and current architecture guidance with its proper owner. The shared completion gate applies even to an all-retained module; do not invent deletions to satisfy a line quota.

Take the next ready implementation prompt. Prune verified actions and continue independent work while any checks stay open.
