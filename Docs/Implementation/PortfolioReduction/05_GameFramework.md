# GameFramework and scene runtime: staged reduction plan

[Execution order and shared delivery rules](README.md) | [Closed scope record](../PortfolioScopeDecisions.md) | [Engineering](../../Engineering.md)

Status: active. Follow the [shared stage protocol](README.md#stage-protocol).

**Execution order: 05 of 21 (first focused visit).** Stage 1 qualification remains in Wave 2. Resume / dependency: Stage 2 qualification and Stage 3 implementation in Wave 6; stage 4 in Wave 7 after Application. Use the [stage queue](README.md#suggested-execution-order) for ready work. Dominant owners can change this module earlier as part of an owned change.

[Design and baseline record](../../../build/validation/portfolio-reduction/gameframework-stage-0/design.md)

## Outcome and ownership

Replace general loading/resource orchestration with an owned small runtime scene path while preserving typed ECS, parallel work and safe game/render publication.

**Retain:** Basic Knight/Cesium skeleton playback and skinning, material variants, authored instance groups, typed ECS, immutable Editor read views, incremental render identity/publication and in-process asynchronous map switching. Separate game/render threads and data-oriented parallel ranges are mandatory.

**Target flow:** One prepared scene -> bounded parallel read/decode -> level-owned reusable resources and typed world -> parallel system ranges -> immutable Editor/render publication -> reader settlement and fence-based retirement.

Dominant execution owner for: GF-01, GF-02, GF-03, GF-04, GF-05, GF-06, GF-07, GF-08, GF-09, GF-10, GF-11, GF-12, GF-15, GF-16, RV-02, RV-03.

Delegated complete systems: GF-13 -> [SceneCooker](14_SceneCooker.md); GF-14 -> [SceneCooker](14_SceneCooker.md). Cross-module deletion/refactoring is authorized for this owner's complete system; keep touched module dependency/lifetime rules.

## Adapt the surviving design

- **One level lifecycle:** Use one level session, bounded parallel read/decode jobs and level-owned resource arrays. Retire the active world at load admission and publish the next world after owner-thread installation settles. Keep partial-load cleanup, admission bounds, worker and reader settlement, and fence-based retirement.
- **Smaller world contracts:** one prepared scene feeds typed ECS and parallel transform/animation/extraction ranges. Move Ozz offline preparation and Knight source composition to SceneCooker, then remove runtime-only preparation arguments/intermediates. Narrow the existing level grammar and published read-view contents; preserve immutable lifetime and incremental resource/identity publication without whole-storage copying where safe.

**Structural acceptance:** draw the sole load -> world -> Editor/render handoff and teardown flow; exercise rapid switch/cancel/failure and moving Knight/Cesium. Show fewer state holders and task adapters with bounded memory and retained parallel overlap. A one-item runtime composer, disguised staging world or mutable shared read view fails.

**References used in the stages.** [Code organization examples](../../References.md#code-style), [Integration precedents](../../References.md#integration-precedents), [glTF and material references](../../References.md#path-transport-and-materials). Each prompt identifies the counterpart and the local source shape to accept.

Apply the [shared before/after design gate](README.md#reshape-the-surviving-design) within the existing owning stages; these requirements do not authorize additional feature cuts.

## Footprint and reduction obligation

Containing module baseline: **219 files / 12,223 physical code/script lines**. Assigned cross-module whole-file retirement candidates: **8 files / 355 lines**; assigned shared spans: **1 lines in 1 files**. These are unique allocations from the [ledger](README.md#footprint-and-size-targets), not a guaranteed net diff. Required replacements/callers, moved code and new retained behavior are accounted there. Data-only changes do not count as native code savings.

Measured containing scopes that need a smaller replacement (overlapping; **not deletable totals**):

| Decision | Existing shared/replacement scope |
| --- | --- |
| GF-06 | 8 files / 617 lines |
| GF-08 | 4 files / 614 lines |
| GF-09 | 7 files / 397 lines |
| GF-12 | 17 files / 1,092 lines |
| GF-15 | 16 files / 651 lines |
| GF-16 | 1 files / 159 lines |

## Named retirement closure

These are source-audit seeds for the owning stages, including indirect code/build/data paths. Follow the shared last-consumer fixed-point procedure; names alone are not a blind delete list. Refresh actual callers before editing. Remove a closure row only when its owning stage is verified complete; split a partially delivered row rather than retain a completed diary. Full third-party runtime/build removals require their own last-consumer proof.

| Decision / owning stage | Direct system and secondary retirement to close | Protected surviving consumers / boundary |
| --- | --- | --- |
| GF-02; stage 1 | Qualify retained skinning on the regenerated contracts after the remaining prerequisites below are met. | Joint and weight data, animation poses, previous-frame geometry and RT acceleration updates. |
| GF-08; stage 2 | Match the Knight/Bistro load and overlap measurements against a frozen control. | Parallel I/O and decode, owned source bytes, physical settlement and failure cleanup. |
| GF-09 and GF-15; stage 2 | Qualify delayed reader and queue retirement during level changes and close with SceneCooker Stage 2. | Empty/loading publication, deduplicated arrays, and independent CPU/GPU resource lifetimes. |
| GF-16; stage 3 | Finish copy-work and retained-reader qualification on the largest supported scene. | Immutable publication with stable component spans and independent render resource lifetime. |
| GF-12; stage 3 | Remove the general level grammar/intermediate parser models, plural composition aliases, duplicated dispatch/writer/projection fields and obsolete defaults while implementing the single prepared-scene contract. | Retain camera/light/sky and approved per-object maintainer fields, one writer, precise errors and safe parallel publication. |

## Stage 1: Remove morph targets throughout the pipeline

Decisions: GF-02. [Implementation evidence](../../../build/validation/portfolio-reduction/gameframework-stage-1/REPORT.md).

- Qualify animated Knight on D3D12 and Vulkan when the selected asset has joint bindings and moving tracks. The current Knight cook has no skeleton or clip. Showcase PR-08 owns the missing motion source.
- Compare CesiumMan's previous-frame skinned output and motion vectors against a matching native control on D3D12 and Vulkan.

## Stage 2: Replace loading/staging/resource orchestration as one lifecycle

Decisions: GF-08, GF-09, GF-15. [Implementation evidence](../../../build/validation/portfolio-reduction/gameframework-stage-2/REPORT.md).

- Repeat Knight and Bistro load, memory and game/render overlap measurements against a frozen control with matching inputs and rendering settings. The [prepared-scene evidence](../../../build/validation/portfolio-reduction/showcase-stage-2/REPORT.md#current-sceneasset-candidate) covers the earlier Knight CPU workload.
- With [SceneCooker Stage 2](14_SceneCooker.md#stage-2-qualify-the-prepared-scene-for-shipping-and-both-apis), delay the real upload and graphics/compute/copy completion boundaries during level changes, reload and close in Game and Editor on D3D12 and Vulkan. Observe retirement and reuse through final settlement.

## Stage 3: Simplify level description and immutable view publication

Decisions: GF-12, GF-16, GF-10, GF-11.

The [payload and snapshot receipt](../../../build/validation/scene-payload-snapshots-20261201/REPORT.md) covers unchanged row-array reuse and held readers through level replacement. Measure the copy work and retained-reader behavior at the largest supported scene size.

**Implementation prompt:**

```text
Implement Stage 3 of Docs/Implementation/PortfolioReduction/05_GameFramework.md: Simplify level description and immutable view publication.

Apply the shared Stage protocol in Docs/Implementation/PortfolioReduction/README.md#stage-protocol.

Required delivery:
Consume the prepared scene from SceneCooker stage 2. Narrow the level parser and writer to one scene reference and the approved camera, light, sky and object settings. Validate saved references against the loaded scene. Maintain one current grammar, owned representations and useful errors. Verify bounded copy work and held read views using the current immutable row arrays.

Acceptance criteria
- Reference shape. Study Epic module organization in Docs/References.md#code-style. Keep one level grammar and writer, with parsing, publication and UI policy at their owners. Use NVIDIA Donut's change-driven scene refresh as a precedent for updating only the affected data. https://github.com/NVIDIA-RTX/Donut/blob/e50042f4bbd762971cc90431261e967404855b81/src/engine/Scene.cpp#L560-L665
- Keep SceneAssetPayload private to scene installation and trace added or retained fields to their install consumer. Preserve the typed identities and ownership in WorldReadView and RenderSceneDelta. Confirm that WorldReadView reuses unchanged arrays and holds them for readers across level replacement.
- Corrupt/escaping/missing inputs fail before unsafe publication. Maintainer save/load works with Editor stage 3 and old disposable output is regenerated. A camera/property change has measured bounded copy work; no serial UI/render lock replaces it. Stable render identities and animated deltas survive switch/reload.

Failure modes to reject
- Parser/view simplification preserves two grammars/storage copies or breaks approved saved fields.
- A smaller view races mutable world storage, loses render identity, or serializes Editor/render readers.
```

## Stage 4: Close reduced runtime path and explain ownership

Decisions: GF-01, GF-03, GF-04, GF-05, GF-07, RV-02, RV-03.

**Implementation prompt:**

```text
Implement Stage 4 of Docs/Implementation/PortfolioReduction/05_GameFramework.md: Close reduced runtime path and explain ownership.

Apply the shared Stage protocol in Docs/Implementation/PortfolioReduction/README.md#stage-protocol.

Required delivery:
Consume SceneCooker-prepared Ozz runtime data and single prepared Knight scene; remove runtime offline-builder/old multi-asset adapters only in the stages owned by SceneCooker. Consolidate remaining neutral data contracts and component/resource iteration with current typed ECS. Keep intentionally retained material-variant/authored-instance capabilities even where current inputs do not exercise them.

Acceptance criteria
- Reference shape. Study Ozz offline builder and runtime sampling job in Docs/References.md#integration-precedents and Epic module organization in Docs/References.md#code-style. Runtime samples prepared data through a bounded job and commits its result at the game-owned boundary. Keep clip construction in the cooker and native task/storage mechanics out of the host flow.
- Trace a Knight joint and an edited object from cooked identity through game jobs, immutable view, render extraction, GPU use and retirement. Run Empty, Knight, CesiumMan and Bistro switching under both APIs with cancellation/failure. Publish net source/state/storage reduction; retained feature support is demonstrated or its qualification stays open.

Failure modes to reject
- Runtime still builds offline Ozz data or follows hidden multi-asset fallback routes.
- Knight animation/RT updates fail, or kept variants/instance capability are silently removed because current content lacks them.
```

## Cleanup stage

**Implementation prompt:**

```text
Implement the cleanup stage in Docs/Implementation/PortfolioReduction/05_GameFramework.md. Review Engine/GameFramework across the whole owner and its real callers. Ship ready deletions in the current session.

Apply the shared Stage protocol in Docs/Implementation/PortfolioReduction/README.md#stage-protocol.

Start with level parsing, scene admission, asynchronous load settlement and world publication. Delete duplicate validation of immutable data, unused failure events, repeated logging and exception translation with no recovery. Keep external input admission, rejection of superseded results, reader-lifetime checks, cancellation and settlement, and the accepted-world failure policy.

Exercise an actual level change, a bad input and the affected cancellation or publication path. Confirm that a rejected or superseded load cannot publish.

Acceptance criteria
- Reference shape. Study enkiTS C task scheduler API in Docs/References.md#integration-precedents and Epic module organization in Docs/References.md#code-style. Read cancellation, settlement and publication separately. Remove repeated admission checks and relogging while keeping a single owner for mutable state and lifetime, with no general failure/event forwarding layer.
- Review ECS iteration, cooked asset readers and render handle templates. Prefer concrete operations where callers are fixed and preserve type separation, publication and data layout.
```

## Ownership handover

Before closing the last stage, read the surviving implementation with its callers and explain its data flow, invariants, threading, failures and destruction in plain source-oriented terms. Remove newly unused state/types/files/build membership, temporary validation code and duplicated comments/docs. Keep evidence outside active plans and current architecture guidance with its proper owner. The shared completion gate applies even to an all-retained module; do not invent deletions to satisfy a line quota.

Take the next ready implementation prompt. Prune verified actions and continue independent work while any checks stay open.
