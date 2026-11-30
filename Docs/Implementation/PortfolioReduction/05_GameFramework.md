# GameFramework and scene runtime: staged reduction plan

[Execution order and shared delivery rules](README.md) | [Closed scope record](../PortfolioScopeDecisions.md) | [Engineering](../../Engineering.md)

Status: planned, source inspected on 25 November 2026 at `039d7b802` with the current documentation working tree. No stage is delivered by writing this plan. The [shared stage protocol](README.md#stage-protocol) applies without duplication here; remove each verified stage in the delivery change.

**Execution order: 05 of 21 (first focused visit).** Start: Stages 0-1 in Wave 2. Resume / dependency: Stages 2-3 in Wave 6 after prepared scenes/animation; stage 4 in Wave 7 after Application. Use the [stage queue](README.md#suggested-execution-order) for ready work. Dominant owners can change this module earlier as part of an owned change.

## Outcome and ownership

Replace general loading/resource orchestration with an owned small runtime scene path while preserving typed ECS, parallel work and safe game/render publication.

**Retain:** Basic Knight/Cesium skeleton playback and skinning, material variants, authored instance groups, typed ECS, immutable Editor read views, incremental render identity/publication and in-process asynchronous map switching. Separate game/render threads and data-oriented parallel ranges are mandatory.

**Target flow:** One prepared scene -> bounded parallel read/decode -> level-owned reusable resources and typed world -> parallel system ranges -> immutable Editor/render publication -> generation/fence retirement.

Dominant execution owner for: GF-01, GF-02, GF-03, GF-04, GF-05, GF-06, GF-07, GF-08, GF-09, GF-10, GF-11, GF-12, GF-15, GF-16, RV-02, RV-03.

Delegated complete systems: GF-13 -> [SceneCooker](14_SceneCooker.md); GF-14 -> [SceneCooker](14_SceneCooker.md). Cross-module deletion/refactoring is authorized for this owner's complete system; keep touched module dependency/lifetime rules.

## Adapt the surviving design

- **One level lifecycle:** replace cross-pool chains, replacement-world staging and shared cross-scene stores together with one coordinator, bounded parallel asset jobs and level-owned reusable arrays/handles. Remove obsolete commit/rollback, store-acquisition and composition protocols from the surviving callers. An empty/loading failure state does not remove partial-load cleanup, admission bounds, physical settlement or generation/fence retirement.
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
| GF-02; stage 1 | Morph targets/weights/animation support. Trace imported/cooked schema fields, mesh/scene serialization/validators, blend-weight jobs/storage, components/views/deltas, shader bindings/layouts/includes/registrations and debug/UI/CVar fields. Remove exclusive adapters and regenerate disposable contracts. | Skeletal joint/weight/pose/skinning and previous-frame/RT geometry data; shared deformation helpers stay while used. |
| GF-06; stage 2 | Unnecessary world-system scheduling/orchestration machinery. Retire duplicate compiled system graphs/invoker wrappers/state mirrors only where the direct data-oriented range/dependency owner replaces them. Check Application scheduler/task adapters against frame, loading and Launcher consumers. | Parallel transforms/animation/extraction, deterministic merges, typed ECS, native task dependencies and separate game/render threads. |
| GF-08; stage 2 | Cross-pool per-asset read/decode handoff machinery. Close SceneLoadRun/WorkState/PackageBuilder chains, chained task/callback/result records, I/O-to-background adapters and duplicate settlement state. Re-audit each task extension after all domain users migrate. | One load coordinator with bounded parallel I/O/decode jobs, physical settlement, owned source bytes, cancellation and failure cleanup. |
| GF-09; stage 2 | Whole-world staging/rollback transaction. Retire SceneLoadWorldStaging, staged-world generation/commit/rollback wrappers, old-world preservation callbacks, duplicate stores/snapshots and Editor status branches unique to restoration. | Empty/loading failure behavior, partial-construction cleanup, stale-generation checks with live concurrent readers, immutable handoff and fence-based retirement. |
| GF-15; stage 2 | Shared cross-scene resource-store abstraction. Retire global/cross-level store maps, ownership/refcount adapters, resource-key mirrors and acquisition/release callbacks superseded by level-owned arrays. Check Renderer caches/handles and async upload readers before removing shared abstractions. | Within-level mesh/material/texture deduplication, stable handles, data-oriented parallel access and delayed CPU/GPU resource destruction. |
| GF-16; stage 3 | Unnecessary whole-storage read-view clones. Replace the actual clone/copy expression and duplicate snapshot backing only after tracing borrowed Editor and Renderer readers, component spans, invalidation and generation lifetimes. | Immutable publication with stable references/ranges; the whole containing view/store is not a deletion quote and no racing mutable fallback is allowed. |
| GF-12; stage 3 | Remove the general level grammar/intermediate parser models, plural composition aliases, duplicated dispatch/writer/projection fields and obsolete defaults while implementing the single prepared-scene contract. | Retain camera/light/sky and approved per-object maintainer fields, one writer, precise errors and safe parallel publication. |

## Stage 0: freeze the actual responsibility and smaller target

Trace SceneLoadExecutor/Run/PackageBuilder, SceneLoadWorldStaging, World/Resources, GameWorldSystems and immutable read-view builders to Renderer consumers. Record who owns world mutation, each task argument and resource handles. Inspect base/Curtains/Knight identity rebasing with SceneCooker before deleting runtime composition. Preserve read lifetime independently of whole-storage copy removal.

Start at these current sources (entry/retirement seeds, not a blind delete list):

- [Engine/GameFramework/Private/Level/Loading/SceneLoadExecutor.cpp](../../../Engine/GameFramework/Private/Level/Loading/SceneLoadExecutor.cpp)
- [Engine/GameFramework/Private/Level/Loading/SceneLoadRun.cpp](../../../Engine/GameFramework/Private/Level/Loading/SceneLoadRun.cpp)
- [Engine/GameFramework/Private/World/Loading/SceneLoadWorldStaging.cpp](../../../Engine/GameFramework/Private/World/Loading/SceneLoadWorldStaging.cpp)
- [Engine/GameFramework/Private/World/Systems/GameWorldSystems.cpp](../../../Engine/GameFramework/Private/World/Systems/GameWorldSystems.cpp)
- [Engine/Renderer/Private/Scene/Preparation/RenderScenePreparationRanges.cpp](../../../Engine/Renderer/Private/Scene/Preparation/RenderScenePreparationRanges.cpp)

**Implementation prompt:**

```text
Prepare Stage 0 of Docs/Implementation/PortfolioReduction/05_GameFramework.md: freeze the actual responsibility and smaller target.
Use the Stage protocol in Docs/Implementation/PortfolioReduction/README.md. Read this module plan and its relevant guides and receipts, refresh actual callers and preserve concurrent work.

If policy denies an action, skip it without retrying or bypassing the denial. If a prerequisite or check is unavailable, leave only the dependent change or qualification open. Record the specific blocker and resume condition in the existing plan, then deliver the next independent item in scope from the stage queue during this session.

Apply this plan's cleanup stage to the affected code. Remove noncritical logs, diagnostics, throws, catches, error handling, checks, asserts and UI copy. Keep critical behavior at its owner and add no clutter. Follow the shared NVIDIA-backed protection rules. Add no diagnostics, logs, assertions or validation checks in Renderer or RHI.

Acceptance criteria
- Reference shape. Study Epic module organization in Docs/References.md#code-style and enkiTS C task scheduler API in Docs/References.md#integration-precedents. Sketch level admission, independent resource ranges, settlement and immutable world publication. Assign each planned function one step and each file one lifetime, with native scheduling details private.
- Low-complexity acceptance. The proposed call path reads as intent-named steps with explicit inputs and results. Give each function one purpose and group mechanics by capability or lifetime. Reject long mixed-level functions, god files and forwarding-only splits in the proposed design. Plan concrete types and named operations under Docs/CodeStyle.md#templates. Trace existing templates to the callers that still need them and identify ones the change can remove.
- Trace the actual source, producer/consumer and lifetime chain. Identify the affected APIs, state, targets and outputs. List what is retired, who still consumes retained pieces and what remains unresolved.
- Specify the smaller survivor contract and footprint budget. Identify the existing owner checks and error reporting to reuse.
- Fix the relevant success, failure and lifetime checks and any comparison bounds needed to judge the candidate. Preserve the recorded concurrency and lifetime contracts.

Failure modes to reject
- Historical GameFramework paths, footprint counts or old receipts are treated as current without tracing actual callers/build inputs.

Start the first ready production change in the same session once its callers, required inputs and invariants are understood. Keep only the plan details or evidence needed for decisions that still depend on them.

Once this stage's deliverables and required acceptance checks are complete, delete the entire stage section from the plan in the same change, including this prompt. Deletion marks completion. Remove its completed queue and closure entries, repair links and keep the remaining stage numbers. For partial delivery, keep only the unmet work and checks.
```

## Stage 1: Remove morph targets throughout the pipeline

Decisions: GF-02.

**Implementation prompt:**

```text
Implement Stage 1 of Docs/Implementation/PortfolioReduction/05_GameFramework.md: Remove morph targets throughout the pipeline.
Use the Stage protocol in Docs/Implementation/PortfolioReduction/README.md. Read this module plan and its relevant guides and receipts, refresh actual callers and preserve concurrent work.

If policy denies an action, skip it without retrying or bypassing the denial. If a prerequisite or check is unavailable, leave only the dependent change or qualification open. Record the specific blocker and resume condition in the existing plan, then deliver the next independent item in scope from the stage queue during this session.

Required delivery:
Own the complete morph removal through SourceImporters, cooked scene/mesh contracts, world weight storage, Renderer payloads/shaders, animation weight channels, UI and build lists. Regenerate disposable cooked/shader output in place. Keep skeleton joints/weights, pose evaluation, GPU skinning, previous-frame deformation and RT acceleration updates. Do not remove a shared deformation file wholesale when skeletal consumers remain.

Implementation rules
- Follow the surviving-design and retirement closure in this plan through real producers, consumers, build and active outputs. Preserve retained behavior, concurrency, lifetimes and external ABI. Retire replaced internal paths with their consumers.
- Apply this plan's cleanup stage to the affected code. Remove noncritical logs, diagnostics, throws, catches, error handling, checks, asserts and UI copy. Keep critical behavior at its owner and add no clutter. Follow the shared NVIDIA-backed protection rules. Add no diagnostics, logs, assertions or validation checks in Renderer or RHI.

Acceptance criteria
- Reference shape. Study glTF 2.0 specification in Docs/References.md#path-transport-and-materials. Use glTF's distinct morph and skin data to trace removal of weight animation while retaining joint and weight skinning. The runtime loop consumes one skeletal path and keeps source translation in the importer.
- Low-complexity acceptance. Read the affected call path at the owning boundary. Intent names and explicit inputs and results show orchestration as ordered steps. Each function has one responsibility and each file groups one cohesive capability or lifetime. Split long mixed-level functions and god files by responsibility. Remove forwarding-only splits and duplicated state. Apply Docs/CodeStyle.md#templates. Avoid new Sparkle-owned templates and replace avoidable existing ones in the affected path with concrete types and named operations.
- Knight/Cesium import/cook/playback and moving geometry are correct on both APIs. Morph admission is explicitly unsupported; no morph-only fields/weights/registration/shader payloads or hidden default remain. Parallel animation/extraction jobs and array bounds remain valid.

Failure modes to reject
- Morph removal deletes shared skeletal weights, pose/previous-frame data or skinning code.
- Old morph payloads/shaders still cook/load, or the new representation is accepted only through a legacy reader.

Run focused checks through the changed owners and real retained callers using the shared protocol. Record the observed results, source and input identity, net footprint including added and moved code, and unmet acceptance.

Once this stage's deliverables and required acceptance checks are complete, delete the entire stage section from the plan in the same change, including this prompt. Deletion marks completion. Remove its completed queue and closure entries, repair links and keep the remaining stage numbers. For partial delivery, keep only the unmet work and checks.
```

## Stage 2: Replace loading/staging/resource orchestration as one lifecycle

Decisions: GF-06, GF-08, GF-09, GF-15.

**Implementation prompt:**

```text
Implement Stage 2 of Docs/Implementation/PortfolioReduction/05_GameFramework.md: Replace loading/staging/resource orchestration as one lifecycle.
Use the Stage protocol in Docs/Implementation/PortfolioReduction/README.md. Read this module plan and its relevant guides and receipts, refresh actual callers and preserve concurrent work.

If policy denies an action, skip it without retrying or bypassing the denial. If a prerequisite or check is unavailable, leave only the dependent change or qualification open. Record the specific blocker and resume condition in the existing plan, then deliver the next independent item in scope from the stage queue during this session.

Required delivery:
Remove cross-pool per-asset chains, whole-world rollback staging and shared cross-scene store abstraction together. Use one load coordinator with bounded parallel asset/chunk jobs and level-owned deduplicated mesh/material/texture arrays. Keep the accepted-data boundary and explicit empty/loading failure state; whole previous-world rollback is not retained. Quiesce only readers of retiring generations; keep UI/loading-frame and independent workers running. Simplify world-system scheduling around data-oriented ranges without reducing parallel transforms/animation/extraction.

Implementation rules
- Follow the surviving-design and retirement closure in this plan through real producers, consumers, build and active outputs. Preserve retained behavior, concurrency, lifetimes and external ABI. Retire replaced internal paths with their consumers.
- Apply this plan's cleanup stage to the affected code. Remove noncritical logs, diagnostics, throws, catches, error handling, checks, asserts and UI copy. Keep critical behavior at its owner and add no clutter. Follow the shared NVIDIA-backed protection rules. Add no diagnostics, logs, assertions or validation checks in Renderer or RHI.

Acceptance criteria
- Reference shape. Study enkiTS C task scheduler API in Docs/References.md#integration-precedents and Epic module organization in Docs/References.md#code-style. The coordinator reads as admit, schedule independent ranges, settle and publish. File decode and ECS commit stay with their owners. No central file combines I/O, task internals and mutable world policy.
- Low-complexity acceptance. Read the affected call path at the owning boundary. Intent names and explicit inputs and results show orchestration as ordered steps. Each function has one responsibility and each file groups one cohesive capability or lifetime. Split long mixed-level functions and god files by responsibility. Remove forwarding-only splits and duplicated state. Apply Docs/CodeStyle.md#templates. Avoid new Sparkle-owned templates and replace avoidable existing ones in the affected path with concrete types and named operations.
- Test cancel/reload/close at read, decode, world install and pending-render handoff. No partial world, use-after-free, deadlock, global recording lock or duplicated per-instance geometry. Knight/Bistro memory/load throughput and game/render overlap are measured. All retired coordinators/state/forwarders disappear with callers; a renamed layer stack is not completion.

Failure modes to reject
- A single load owner becomes a serial asset loop or world jobs lose their parallel ranges.
- World/resource cleanup frees live CPU/GPU references, duplicates geometry per instance or stops the whole scheduler.

Run focused checks through the changed owners and real retained callers using the shared protocol. Record the observed results, source and input identity, net footprint including added and moved code, and unmet acceptance.

Once this stage's deliverables and required acceptance checks are complete, delete the entire stage section from the plan in the same change, including this prompt. Deletion marks completion. Remove its completed queue and closure entries, repair links and keep the remaining stage numbers. For partial delivery, keep only the unmet work and checks.
```

## Stage 3: Simplify level description and immutable view publication

Decisions: GF-12, GF-16, GF-10, GF-11.

**Implementation prompt:**

```text
Implement Stage 3 of Docs/Implementation/PortfolioReduction/05_GameFramework.md: Simplify level description and immutable view publication.
Use the Stage protocol in Docs/Implementation/PortfolioReduction/README.md. Read this module plan and its relevant guides and receipts, refresh actual callers and preserve concurrent work.

If policy denies an action, skip it without retrying or bypassing the denial. If a prerequisite or check is unavailable, leave only the dependent change or qualification open. Record the specific blocker and resume condition in the existing plan, then deliver the next independent item in scope from the stage queue during this session.

Required delivery:
Consume the already-delivered one-scene runtime contract from SceneCooker stage 2; do not repeat its composition deletion. Narrow the remaining level parser/writer to one scene reference plus kept camera/light/sky and Editor-approved override fields. Maintain one grammar, owned representations and useful errors; no old/new schema versions. Reduce unnecessary whole-storage view clones with small immutable views/stable references or a proven smaller existing storage path. Keep one publication authority and safe borrowed lifetimes, not shared mutable view state.

Implementation rules
- Follow the surviving-design and retirement closure in this plan through real producers, consumers, build and active outputs. Preserve retained behavior, concurrency, lifetimes and external ABI. Retire replaced internal paths with their consumers.
- Apply this plan's cleanup stage to the affected code. Remove noncritical logs, diagnostics, throws, catches, error handling, checks, asserts and UI copy. Keep critical behavior at its owner and add no clutter. Follow the shared NVIDIA-backed protection rules. Add no diagnostics, logs, assertions or validation checks in Renderer or RHI.

Acceptance criteria
- Reference shape. Study Epic module organization in Docs/References.md#code-style. Use one owned level grammar and writer plus a narrow borrowed/immutable read view. Editing and rendering see explicit current data without cloned backing state or parser, lifetime and UI policy in one file.
- Low-complexity acceptance. Read the affected call path at the owning boundary. Intent names and explicit inputs and results show orchestration as ordered steps. Each function has one responsibility and each file groups one cohesive capability or lifetime. Split long mixed-level functions and god files by responsibility. Remove forwarding-only splits and duplicated state. Apply Docs/CodeStyle.md#templates. Avoid new Sparkle-owned templates and replace avoidable existing ones in the affected path with concrete types and named operations.
- Corrupt/escaping/missing inputs fail before unsafe publication. Maintainer save/load works with Editor stage 3 and old disposable output is regenerated. A camera/property change has measured bounded copy work; no serial UI/render lock replaces it. Stable render identities and animated deltas survive switch/reload.

Failure modes to reject
- Parser/view simplification preserves two grammars/storage copies or breaks approved saved fields.
- A smaller view races mutable world storage, loses render identity, or serializes Editor/render readers.

Run focused checks through the changed owners and real retained callers using the shared protocol. Record the observed results, source and input identity, net footprint including added and moved code, and unmet acceptance.

Once this stage's deliverables and required acceptance checks are complete, delete the entire stage section from the plan in the same change, including this prompt. Deletion marks completion. Remove its completed queue and closure entries, repair links and keep the remaining stage numbers. For partial delivery, keep only the unmet work and checks.
```

## Stage 4: Close reduced runtime path and explain ownership

Decisions: GF-01, GF-03, GF-04, GF-05, GF-07, RV-02, RV-03.

**Implementation prompt:**

```text
Implement Stage 4 of Docs/Implementation/PortfolioReduction/05_GameFramework.md: Close reduced runtime path and explain ownership.
Use the Stage protocol in Docs/Implementation/PortfolioReduction/README.md. Read this module plan and its relevant guides and receipts, refresh actual callers and preserve concurrent work.

If policy denies an action, skip it without retrying or bypassing the denial. If a prerequisite or check is unavailable, leave only the dependent change or qualification open. Record the specific blocker and resume condition in the existing plan, then deliver the next independent item in scope from the stage queue during this session.

Required delivery:
Consume SceneCooker-prepared Ozz runtime data and single prepared Knight scene; remove runtime offline-builder/old multi-asset adapters only in the stages owned by SceneCooker. Consolidate remaining neutral data contracts and component/resource iteration with current typed ECS. Keep intentionally retained material-variant/authored-instance capabilities even where current inputs do not exercise them.

Implementation rules
- Follow the surviving-design and retirement closure in this plan through real producers, consumers, build and active outputs. Preserve retained behavior, concurrency, lifetimes and external ABI. Retire replaced internal paths with their consumers.
- Apply this plan's cleanup stage to the affected code. Remove noncritical logs, diagnostics, throws, catches, error handling, checks, asserts and UI copy. Keep critical behavior at its owner and add no clutter. Follow the shared NVIDIA-backed protection rules. Add no diagnostics, logs, assertions or validation checks in Renderer or RHI.

Acceptance criteria
- Reference shape. Study Ozz offline builder and runtime sampling job in Docs/References.md#integration-precedents and Epic module organization in Docs/References.md#code-style. Runtime samples prepared data through a bounded job and commits its result at the game-owned boundary. Keep clip construction in the cooker and native task/storage mechanics out of the host flow.
- Low-complexity acceptance. Read the affected call path at the owning boundary. Intent names and explicit inputs and results show orchestration as ordered steps. Each function has one responsibility and each file groups one cohesive capability or lifetime. Split long mixed-level functions and god files by responsibility. Remove forwarding-only splits and duplicated state. Apply Docs/CodeStyle.md#templates. Avoid new Sparkle-owned templates and replace avoidable existing ones in the affected path with concrete types and named operations.
- Trace a Knight joint and an edited object from cooked identity through game jobs, immutable view, render extraction, GPU use and retirement. Run Empty, Knight, CesiumMan and Bistro switching under both APIs with cancellation/failure. Publish net source/state/storage reduction; retained feature support is demonstrated or its qualification stays open.

Failure modes to reject
- Runtime still builds offline Ozz data or follows hidden multi-asset fallback routes.
- Knight animation/RT updates fail, or kept variants/instance capability are silently removed because current content lacks them.

Run focused checks through the changed owners and real retained callers using the shared protocol. Record the observed results, source and input identity, net footprint including added and moved code, and unmet acceptance.

Once this stage's deliverables and required acceptance checks are complete, delete the entire stage section from the plan in the same change, including this prompt. Deletion marks completion. Remove its completed queue and closure entries, repair links and keep the remaining stage numbers. For partial delivery, keep only the unmet work and checks.
```

## Cleanup stage

**Implementation prompt:**

```text
Implement the cleanup stage in Docs/Implementation/PortfolioReduction/05_GameFramework.md. Review Engine/GameFramework across the whole owner and its real callers. Ship ready deletions in the current session.

Follow the shared cleanup rules in Docs/Implementation/PortfolioReduction/README.md. Remove noncritical diagnostics, logs, throws, catches, error handling, checks, asserts and unnecessary UI copy, including exclusive support code. Preserve critical failures and protected graphics evidence. Add no diagnostics, logs, assertions or validation checks in Renderer or RHI.

Start with level parsing, scene admission, asynchronous load settlement and world publication. Delete duplicate validation of immutable data, unused failure events, repeated logging and exception translation with no recovery. Keep external data admission, generation and reader-lifetime checks, cancellation/settlement and the accepted-world failure policy.

Exercise an actual level change, a bad input and the affected cancellation or publication path. Confirm that a rejected or superseded load cannot publish.

Skip any policy-denied action. If evidence or a prerequisite is unavailable, defer only the affected removal and deliver the next independent cut. Run the focused checks through existing tools, record the net removal.

Acceptance criteria
- Reference shape. Study enkiTS C task scheduler API in Docs/References.md#integration-precedents and Epic module organization in Docs/References.md#code-style. Read cancellation, settlement and publication separately. Remove repeated admission checks and relogging while keeping a single owner for mutable state and lifetime, with no general failure/event forwarding layer.
- Low-complexity acceptance. Read the affected call path at the owning boundary. Intent names and explicit inputs and results show orchestration as ordered steps. Each function has one responsibility and each file groups one cohesive capability or lifetime. Split long mixed-level functions and god files by responsibility. Remove forwarding-only splits and duplicated state. Review existing Sparkle-owned templates across the module and replace avoidable ones with concrete types and named operations. Keep only the narrow generic boundary justified by its actual callers. Review ECS iteration, cooked asset readers and render handle templates. Prefer concrete operations where callers are fixed and preserve type separation, publication and data layout.

Once this stage's deliverables and required acceptance checks are complete, delete the entire stage section from the plan in the same change, including this prompt. Deletion marks completion. Remove its completed queue and closure entries, repair links and keep the remaining stage numbers. For partial delivery, keep only the unmet work and checks.
```

## Ownership handover

Before closing the last stage, read the surviving implementation with its callers and explain its data flow, invariants, threading, failures and destruction in plain source-oriented terms. Remove newly unused state/types/files/build membership, temporary validation code and duplicated comments/docs. Keep evidence outside active plans and current architecture guidance with its proper owner. The shared completion gate applies even to an all-retained module; do not invent deletions to satisfy a line quota.

Take the next ready implementation prompt. Prune verified actions and continue independent work while any checks stay open.
