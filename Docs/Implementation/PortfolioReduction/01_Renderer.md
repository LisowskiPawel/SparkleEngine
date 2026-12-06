# Renderer: staged reduction plan

[Execution order and shared delivery rules](README.md) | [Closed scope record](../PortfolioScopeDecisions.md) | [Engineering](../../Engineering.md)

Reconcile the direct batching candidate and finish independent retained-frame work. The dedicated retirement plan owns the cross-module Reference removal and its adoption gate. [Reference Path Tracer retirement](ReferencePathTracerRetirement.md) · [Stage protocol](README.md#stage-protocol)

Use the [code queue](README.md#suggested-execution-order) to choose work and the module qualification stage to record product evidence.

## Outcome and ownership

Keep one focused real-time path-traced renderer and its owned frame graph; remove the independent offline/reference renderer and unused presentation modes across the repository.

**Retain:** Frame graph, raster and ray-traced GBuffer, inline/ray-pipeline shader paths, ReSTIR indirect, TLAS refit, DLSS SR/RR, subsurface, alpha/two-sided parity, automatic/manual exposure and signal views. Preserve separate render-thread ownership, parallel preparation/recording and queue overlap.

**Target flow:** Game-owned immutable scene deltas -> parallel render preparation -> owned frame graph -> native RHI contexts/queues -> checked real-time output and fence retirement.

Dominant execution owner for: AP-03, RE-01, RE-02, RE-03, RE-04, RE-05, RE-06, RE-07, RE-08, RE-09, RE-10, RE-11, RE-12, RE-13, RE-14, RE-15. Cross-module deletion/refactoring is authorized for this owner's complete system; keep touched module dependency/lifetime rules.

## Adapt the surviving design

- **One lighting owner:** after Reference retirement, narrow host-facing settings, scene/frame inputs, render-state ownership, pass scheduling and output contracts to the retained real-time path. Remove Reference-only mode dispatch, accumulation/export state and shared fields with no real-time consumer. Both GBuffer algorithms, subsurface and other selected controls remain real choices.
- **Explicit retained passes:** compose the frame from recognizable per-pass operations and typed resource/parameter contracts. Remove unused graph edges, resources, shader permutations and policy branches through their consumers. Remove automatic grouping keys only after the batching cut qualifies. Keep authored instances, existing temporal inputs needed by real-time rendering, parallel preparation/recording and queue lifetime.

**Source design.** Trace the changed passes through their native callers and preserve both GBuffer routes, temporal inputs and capture resources. Use a focused scene or shader build for code acceptance. Paired animation, image and cost cases belong to product qualification.

**References used in the stages.** [Integration precedents](../../References.md#integration-precedents), [Code organization examples](../../References.md#code-style), [Color and presentation references](../../References.md#decals-grading-and-hdr), [glTF and material references](../../References.md#path-transport-and-materials), [Native tools and APIs](../../References.md#tools-and-apis). Each prompt identifies the counterpart and the local source shape to accept.

Use the [shared source design checks](README.md#reshape-the-surviving-design) in the affected stage.

## Footprint and reduction obligation

The Renderer snapshot is **580 files / 33,522 lines**, down 3,284 lines from 36,806. See the [6 December source inventory](../PortfolioScopeDecisions.md#where-the-code-footprint-actually-is) for the counting basis. The remaining whole-file candidates include Application, Editor and HLSL consumers and are tracked in the [shared footprint](README.md#footprint-and-size-targets).

Measured containing scopes that need a smaller replacement (overlapping; **not deletable totals**):

| Decision | Existing shared/replacement scope |
| --- | --- |
| RE-07 | 2 files / 521 lines |

The [Reference retirement plan](ReferencePathTracerRetirement.md) records the isolated candidate's measured reduction and the checks required to adopt it.

## Named retirement closure

These are source-audit seeds for the owning stages, including indirect code/build/data paths. Follow the shared last-consumer fixed-point procedure; names alone are not a blind delete list. Refresh actual callers before editing. Remove a closure row only when its owning stage is verified complete; split a partially delivered row rather than retain a completed diary. Full third-party runtime/build removals require their own last-consumer proof.

| Decision / owning stage | Direct system and secondary retirement to close | Protected surviving consumers / boundary |
| --- | --- | --- |
| RE-07; stage 3 | Automatic mesh grouping/batch policy. Retire grouping/planning/cache/dirty invalidation state, batching-only render extraction fields and corresponding settings/UI/shader flags if the qualified direct path replaces them. | Explicit authored instance groups, resource reuse, data-oriented instance packets, parallel extraction/recording and frozen quality/performance/memory bounds. |

## Retained frame and recording vocabulary

Keep `RenderFrame` for frame-slot scene/view data and `RenderFrameGraph*` for topology/resources. `PassCommandContext` is narrower than `RenderCommandContext`; native recording contexts stay backend-private. Name queues for their payload. Avoid general context/service/resource bags.

## Stage 3: Remove automatic mesh batching only through its cost gate

**Code acceptance (RE-07).** Reconcile the [isolated direct path](../../../build/validation/portfolio-reduction/renderer-stage-3/direct-path/REPORT.md). Trace the optional grouping keys, settings and scratch state to their final consumers. Use a small authored-instance control to prove that stable identity, shared handles, data-oriented instance packets and parallel recording remain. Build the actual producer and consumers and record the net change. The production switch stays on its current implementation until the cost and image gate passes.

## Stage 4: Simplify the surviving real-time frame path

**Code acceptance.** Keep graph declaration, compilation and parallel recording explicit. Verify typed bindings through both shader builds and check OutputEncodingCS with the matched current cook. Remove redundant routing and state where the retained producer and consumer prove it safe. Preserve both GBuffer paths, temporal resets, providers, signals and frame/readback retirement. Use Empty, CornellBox or a focused fixture to exercise the affected path. [Frame-path evidence](../../../build/validation/portfolio-reduction/renderer-stage-4/REPORT.md) · [Material controls](../../../build/validation/portfolio-reduction/renderer-stage-4/material-controls/REPORT.md) · [Sampler bindings](../../../build/validation/portfolio-reduction/renderer-stage-4/sampler-closure/REPORT.md)

## Cleanup stage

**Code acceptance.** Trace scene sequencing and structural/material revisions from [RenderSceneMutation.cpp](../../../Engine/Renderer/Private/Scene/RenderSceneMutation.cpp) through GameFramework, frame preparation, GPU upload, shader reload, provider and capture consumers. Remove redundant tracking and bindings while preserving stale-work rejection, temporal data, stable handles, fences and native diagnostics. Compile affected owners and examine the actual producer/consumer arguments and lifetime before closure. [Cleanup record](../../../build/validation/portfolio-reduction/renderer-cleanup/REPORT.md)

## Product qualification stage

Finish each case against matched inputs. Report the exact scene, API, route and missing prerequisite per blocked case.

### Stage 0: freeze the remaining real-time baseline

Continue from the [recorded baseline](../../../build/validation/portfolio-reduction/renderer-stage-0/BASELINE.md), [source/design checkpoint](../../../build/validation/portfolio-reduction/renderer-stage-0/REPORT.md) and [frozen checks](../../../build/validation/portfolio-reduction/renderer-stage-0/CHECKS.md).

- The Modern Sponza cells wait for the pinned texture batch. Once ready, capture both APIs and GBuffer routes at 0, 0.5 and 1 s. Record resolved controls, camera, temporal identity and raw signals.
- Finish the retained Sponza investigation under the frozen presentation setting. Trace the outlier paths in indirect lighting and check material coverage and image comparisons on matching inputs and temporal state. Resolve the CornellBox shadow-support disagreement and bound the direct-light energy comparison at the frozen rectangle and camera. Keep failed and unmatched comparisons unqualified, including the [CornellBox raster lighting repeatability observations](../../../build/validation/portfolio-reduction/renderer-stage-2/REPORT.md#verified-outputs-on-5-december).
- Repeat the frozen ShippingGame cost workload three times per case and API after the cook and build activity settle. Record process commit and tracked device allocation high-water. Capture displayed-frame timing with an available trace session. PresentMon session admission was denied.

### Candidate adoption

- **Reference.** Run the [dedicated qualification and adoption stages](ReferencePathTracerRetirement.md#stage-2--qualify-the-retained-real-time-path).
- **Batching.** Match Vulkan Modern Sponza and Bistro images and stock repeatability, resident textures and prior-frame inputs. Check live draw/dispatch/AS work and the paired ShippingGame CPU, GPU and displayed-frame distributions, commit/device high-water and settlement under P1/P2. Adopt only after the recorded gate passes. [Batching evidence](../../../build/validation/portfolio-reduction/renderer-stage-3/REPORT.md) · [Frozen checks](../../../build/validation/portfolio-reduction/renderer-stage-0/CHECKS.md#positive-failure-and-lifetime-exits)

### Retained frame

Match the final candidate's regenerated DXIL and SPIR-V products to its runtime registrations. Verify reflected layouts, retired shader ID rejection and exact debugger/source identity. Exercise raster wireframe, GPU-scene instances, retained material and lighting views, and the HDR sky on both APIs. Cover both GBuffer paths and the retained tracing frontends where supported. Reuse these observations for adopted products with matching identities. [Candidate shader checks](../../../build/validation/portfolio-reduction/shaderassets-stage1-20261206/REPORT.md)

On the matching build, observe both GBuffer routes and APIs, retained signals, exposure/reconstruction and SDR, history, capture and retirement. Verify UV transforms, sampler address modes and occlusion strength. Recheck Vulkan swapchain allocation and provider startup. Route reproducible defects to their source owner. [Native checks](../../../build/validation/portfolio-reduction/renderer-stage-4/frame-qualification/REPORT.md)
