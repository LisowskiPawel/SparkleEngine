# GameFramework and scene runtime: staged reduction plan

[Execution order and shared delivery rules](README.md) | [Closed scope record](../PortfolioScopeDecisions.md) | [Engineering](../../Engineering.md)

Continue loader and publication code with small local scenes. [Stage protocol](README.md#stage-protocol)

Use the [code queue](README.md#suggested-execution-order) to choose work and the module qualification stage to record product evidence.

[Design and baseline record](../../../build/validation/portfolio-reduction/gameframework-stage-0/design.md) | [Stage 2 lifecycle evidence](../../../build/validation/portfolio-reduction/gameframework-stage-2/REPORT.md) | [Closeout evidence](../../../build/validation/portfolio-reduction/gameframework-closeout/REPORT.md)

## Outcome and ownership

Replace general loading/resource orchestration with an owned small runtime scene path while preserving typed ECS, parallel work and safe game/render publication.

**Retain:** Basic CesiumMan skeleton playback and skinning, material variants, authored instance groups, typed ECS, immutable Editor read views, incremental render identity/publication and in-process asynchronous map switching. Separate game/render threads and data-oriented parallel ranges are mandatory.

**Target flow:** One prepared scene -> bounded parallel read/decode -> level-owned reusable resources and typed world -> parallel system ranges -> immutable Editor/render publication -> reader settlement and fence-based retirement.

Dominant execution owner for: GF-01, GF-02, GF-03, GF-04, GF-05, GF-06, GF-07, GF-08, GF-09, GF-10, GF-11, GF-12, GF-15, GF-16, RV-02, RV-03.

SceneCooker owns offline Ozz preparation. Showcase cooks each scene-bearing level from one source. [SceneCooker scope](../PortfolioScopeDecisions.md#scenecooker)

## Adapt the surviving design

- **One level lifecycle:** Use one level session, bounded parallel read/decode jobs and level-owned resource arrays. Retire the active world at load admission and publish the next world after owner-thread installation settles. Keep partial-load cleanup, admission bounds, worker and reader settlement, and fence-based retirement.
- **Smaller world contracts:** one prepared scene feeds typed ECS and parallel transform/animation/extraction ranges. Move Ozz offline preparation to SceneCooker, then remove runtime-only preparation arguments/intermediates. Narrow the existing level grammar and published read-view contents; preserve immutable lifetime and incremental resource/identity publication without whole-storage copying where safe.

**Source design.** Trace the changed load, world, Editor/render handoff and teardown. Use a small local switch, cancellation or failure check. Preserve immutable views, bounded parallel ranges and queue retirement. Match full-scene cost and animation in product qualification.

**References used in the stages.** [Code organization examples](../../References.md#code-style), [Integration precedents](../../References.md#integration-precedents), [glTF and material references](../../References.md#path-transport-and-materials). Each prompt identifies the counterpart and the local source shape to accept.

Use the [shared source design checks](README.md#reshape-the-surviving-design) in the affected stage.

## Footprint and reduction obligation

The GameFramework snapshot is **199 files / 10,417 lines**, down 1,806 lines from 12,223. See the [6 December source inventory](../PortfolioScopeDecisions.md#where-the-code-footprint-actually-is) for the counting basis.

Measured containing scopes that need a smaller replacement (overlapping; **not deletable totals**):

| Decision | Existing shared/replacement scope |
| --- | --- |
| GF-06 | 8 files / 617 lines |
| GF-12 | 17 files / 1,092 lines |
| GF-16 | 1 files / 159 lines |

## Named retirement closure

These are source-audit seeds for the owning stages, including indirect code/build/data paths. Follow the shared last-consumer fixed-point procedure; names alone are not a blind delete list. Refresh actual callers before editing. Remove a closure row only when its owning stage is verified complete; split a partially delivered row rather than retain a completed diary. Full third-party runtime/build removals require their own last-consumer proof.

| Decision / owning stage | Direct system and secondary retirement to close | Protected surviving consumers / boundary |
| --- | --- | --- |
| GF-02; stage 1 | Qualify retained skinning on the regenerated contracts after the remaining prerequisites below are met. | Joint and weight data, animation poses, previous-frame geometry and RT acceleration updates. |

## Stage 4: Close reduced runtime path and explain ownership

**Code acceptance.** Simplify installed-world identity and the Editor/render publication contract through the actual owners. Reject stale events after switching, preserve sampled skinning inputs and immutable reader lifetime. Document the load, edit, publish and retirement path. Build changed clients and check a small world switch plus a retained edit or skinning control. [Runtime record](../../../build/validation/portfolio-reduction/gameframework-stage-4/REPORT.md)

### Remaining publication size work

Stage 2 removed 232 lines from the load lifecycle. The 375-line support-code allocation leaves a 143-line design objective for retained publication. [Support-code allocation](README.md#remaining-reduction-work)

Trace level identity from the installed world to the immutable Editor read view, edit acceptance and render submission. Use the current direct `WorldEditPayload` submission as the starting point. Remove repeated scene-change bookkeeping once an existing owner can supply the needed identity. Keep generation or equivalent identity where it prevents reuse of retired entities/resources. Verify held read views, edit/undo after a scene switch, delta ordering, reference reuse, and GPU retirement through the real owners. Keep layout, allocation and external-input admission at the appropriate boundaries. [LevelSession](../../../Engine/GameFramework/Private/Level/LevelSession.cpp) · [RenderFrameSubmissionExtractor](../../../Engine/GameFramework/Private/World/Extraction/RenderFrameSubmissionExtractor.cpp) · [WorldReadView](../../../Engine/GameFramework/Public/World/WorldReadView.h)

## Product qualification stage

### Stage 1: Remove morph targets throughout the pipeline

Decisions: GF-02. [Implementation evidence](../../../build/validation/portfolio-reduction/gameframework-stage-1/REPORT.md).

- Reuse the isolated 19-joint palette and Vulkan moving-depth observations after checking the relevant inputs. Compare CesiumMan's previous-frame skinned output and motion vectors against a matching native control on D3D12 and Vulkan.

### Load cost, GPU retirement and playback

For GF-08, GF-09 and GF-15, use a local scene first for delayed upload and fence completion during switch, reload and close in Game and Editor on both APIs. The full Modern Sponza/Bistro workload supplies its own matched load, memory and overlap cells. Recook CesiumMan against the current Ozz product and observe previous-frame skinning, animated RT and readiness from a confirmed level handoff. [Owner observations](../../../build/validation/portfolio-reduction/gameframework-closeout/REPORT.md)
