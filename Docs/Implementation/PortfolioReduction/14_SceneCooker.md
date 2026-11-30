# SceneCooker: staged reduction plan

[Execution order and shared delivery rules](README.md) | [Closed scope record](../PortfolioScopeDecisions.md) | [Engineering](../../Engineering.md)

Status: Stage 2 implementation is delivered and scoped native checks passed. Remaining qualification is listed under Stage 2. The [shared stage protocol](README.md#stage-protocol) applies.

**Execution order: 14 of 21 (first focused visit).** Start: Stages 0-2 in Wave 5, following SourceImporters stage 2. Resume / dependency: Stage 3 in Wave 5 after SourceImporters stage 3 and MeshCooker/MaterialCooker. Use the [stage queue](README.md#suggested-execution-order) for ready work. Dominant owners can change this module earlier as part of an owned change.

## Outcome and ownership

Prepare the exact runtime scene and animation products offline, eliminating runtime authoring/general composition without removing parallel loading or playback.

**Retain:** Distinct library boundary, checked scene metadata, source cameras/lights, selected skeleton/clip data, reusable resource identities and correct dependency records.

**Target flow:** Checked imported sources + fixed Showcase preparation -> one flattened checked scene/ready Ozz runtime records -> scene registry/manifest -> parallel runtime loading.

Dominant execution owner for: GF-13, GF-14, SC-01, SC-02, SC-03. Cross-module deletion/refactoring is authorized for this owner's complete system; keep touched module dependency/lifetime rules.

## Adapt the surviving design

- **Prepared runtime data:** own source-to-runtime Ozz construction and the flat assembly of project-declared inputs. Emit one scene with ready runtime skeleton/clip data. Update runtime loading, manifests and source dependency identity together. Showcase data owns asset identities and paths. Cooking needs only the declared inputs and product identity.
- **One checked scene contract:** narrow indices, resource references, metadata and writer/parser intermediates after morph/composition cuts. Keep reusable within-scene resources, authored cameras/lights and skeletal rebasing correct. Conditional curve/resampler removal follows native animation equivalence; retain the minimum required single working path if it fails.

**Structural acceptance:** reproduce Knight from admitted sources, check units/joints/material/camera/light rebasing and run Knight/Cesium animation through threaded loading and rendering. Confirm GameFramework no longer constructs offline Ozz data or interprets a source list. Flattening by duplication or hiding composition in runtime adapters fails.

**References used in the stages.** [Integration precedents](../../References.md#integration-precedents), [Code organization examples](../../References.md#code-style), [glTF and material references](../../References.md#path-transport-and-materials). Each prompt identifies the counterpart and the local source shape to accept.

Apply the [shared before/after design gate](README.md#reshape-the-surviving-design) within the existing owning stages; these requirements do not authorize additional feature cuts.

## Footprint and reduction obligation

Containing module baseline: **30 files / 1,430 physical code/script lines**. Assigned cross-module whole-file retirement candidates: **0 files / 0 lines**; assigned shared spans: **0 lines in 0 files**. These are unique allocations from the [ledger](README.md#footprint-and-size-targets), not a guaranteed net diff. Required replacements/callers, moved code and new retained behavior are accounted there. Data-only changes do not count as native code savings.

Measured containing scopes that need a smaller replacement (overlapping; **not deletable totals**):

| Decision | Existing shared/replacement scope |
| --- | --- |
| GF-13 | 6 files / 604 lines |
| GF-14 | 6 files / 536 lines |
| SC-03 | 2 files / 162 lines |

## Named retirement closure

These are source-audit seeds for the owning stages, including indirect code/build/data paths. Follow the shared last-consumer fixed-point procedure; names alone are not a blind delete list. Refresh actual callers before editing. Remove a closure row only when its owning stage is verified complete; split a partially delivered row rather than retain a completed diary. Full third-party runtime/build removals require their own last-consumer proof.

| Decision / owning stage | Direct system and secondary retirement to close | Protected surviving consumers / boundary |
| --- | --- | --- |
| GF-13; stage 1 | Runtime Ozz offline construction. Move needed preparation to SceneCooker; remove GameFramework runtime builder code, includes/adapters and ozz_animation_offline link in Engine/GameFramework/CMakeLists.txt. Trace runtime deployment/source-package attribution after linkage changes. | Ozz offline target stays for cooking; ozz runtime/base, parallel animation evaluation, skeleton/clip identity and correct Knight/Cesium motion remain. |
| SC-03; stage 1 | Over-general/duplicated cook curve resampling. Remove unused curve evaluation/baking adapters and intermediate records after IM-08/09 and cook-time Ozz preparation establish one path. Check skeleton/clip writer/readers and previous runtime builder links. | Minimal required TRS/quaternion sampling and correct bind pose/timing; Ozz prep remains in cooker and parallel evaluation remains. |
| GF-14; stage 2 | General runtime multi-asset scene composition. Retire plural level asset list/parser/writer fields, loader aggregation/fan-out, runtime add-on/composite identity and extra scene-store paths only after fixed offline Knight preparation migrates all producers/consumers. | Base/Curtains/Knight source assembly, one prepared product, parallel reads/decode, all rebased camera/light/material/joint references and saved object identity. |

## Stage 0: freeze the actual responsibility and smaller target

Read CookedSceneBuild, instance/metadata writers and animation bake/resample flow, plus GameFramework runtime Ozz construction. Before flattening Knight, list every rebased mesh/material/node/camera/light/skeleton/clip index, texture reference and coordinate/unit transform. Record the current separate base/Curtains/Knight products and their loaded result.

Start at these current sources (entry/retirement seeds, not a blind delete list):

- [Tools/Cooking/SceneCooker/Public/CookedSceneBuild.h](../../../Tools/Cooking/SceneCooker/Public/CookedSceneBuild.h)
- [Tools/Cooking/SceneCooker/Private/Instances/CookedSceneInstanceBuilder.cpp](../../../Tools/Cooking/SceneCooker/Private/Instances/CookedSceneInstanceBuilder.cpp)
- [Tools/Cooking/SceneCooker/Private/Metadata/CookedSceneMetadataBuilder.cpp](../../../Tools/Cooking/SceneCooker/Private/Metadata/CookedSceneMetadataBuilder.cpp)
- [Engine/GameFramework/Private/World](../../../Engine/GameFramework/Private/World)

**Implementation prompt:**

```text
Prepare Stage 0 of Docs/Implementation/PortfolioReduction/14_SceneCooker.md: freeze the actual responsibility and smaller target.
Use the Stage protocol in Docs/Implementation/PortfolioReduction/README.md. Read this module plan and its relevant guides and receipts, refresh actual callers and preserve concurrent work.

If policy denies an action, skip it without retrying or bypassing the denial. If a prerequisite or check is unavailable, leave only the dependent change or qualification open. Record the specific blocker and resume condition in the existing plan, then deliver the next independent item in scope from the stage queue during this session.

Apply this plan's cleanup stage to the affected code. Remove noncritical logs, diagnostics, throws, catches, error handling, checks, asserts and UI copy. Keep critical behavior at its owner and add no clutter. Follow the shared NVIDIA-backed protection rules. Add no diagnostics, logs, assertions or validation checks in Renderer or RHI.

Acceptance criteria
- Reference shape. Study Ozz offline builder and runtime sampling job in Docs/References.md#integration-precedents and Epic module organization in Docs/References.md#code-style. Sketch offline build and runtime sampling as separate owners, with scene admission, checked rebasing and publication behind a focused cook contract.
- Low-complexity acceptance. The proposed call path reads as intent-named steps with explicit inputs and results. Give each function one purpose and group mechanics by capability or lifetime. Reject long mixed-level functions, god files and forwarding-only splits in the proposed design. Plan concrete types and named operations under Docs/CodeStyle.md#templates. Trace existing templates to the callers that still need them and identify ones the change can remove.
- Trace the actual source, producer/consumer and lifetime chain. Identify the affected APIs, state, targets and outputs. List what is retired, who still consumes retained pieces and what remains unresolved.
- Specify the smaller survivor contract and footprint budget. Identify the existing owner checks and error reporting to reuse.
- Fix the relevant success, failure and lifetime checks and any comparison bounds needed to judge the candidate. Preserve the recorded concurrency and lifetime contracts.

Failure modes to reject
- Historical SceneCooker paths, footprint counts or old receipts are treated as current without tracing actual callers/build inputs.

Start the first ready production change in the same session once its callers, required inputs and invariants are understood. Keep only the plan details or evidence needed for decisions that still depend on them.

Once this stage's deliverables and required acceptance checks are complete, delete the entire stage section from the plan in the same change, including this prompt. Deletion marks completion. Remove its completed queue and closure entries, repair links and keep the remaining stage numbers. For partial delivery, keep only the unmet work and checks.
```

## Stage 1: Move Ozz preparation into cooking and narrow resampling

Decisions: GF-13, SC-03.

**Implementation prompt:**

```text
Implement Stage 1 of Docs/Implementation/PortfolioReduction/14_SceneCooker.md: Move Ozz preparation into cooking and narrow resampling.
Use the Stage protocol in Docs/Implementation/PortfolioReduction/README.md. Read this module plan and its relevant guides and receipts, refresh actual callers and preserve concurrent work.

If policy denies an action, skip it without retrying or bypassing the denial. If a prerequisite or check is unavailable, leave only the dependent change or qualification open. Record the specific blocker and resume condition in the existing plan, then deliver the next independent item in scope from the stage queue during this session.

Required delivery:
Own the cross-module change through imported/cooked contracts, Ozz dependency linkage and GameFramework playback. Cook ready runtime skeleton/animation data once; keep only sampling needed by retained curves/clips. Retire runtime offline builders, the GameFramework ozz_animation_offline link and duplicate conversion, preserving names/associations and parallel preparation/evaluation. Do not invent versioned compatibility readers: regenerate disposable cooked data.

Implementation rules
- Follow the surviving-design and retirement closure in this plan through real producers, consumers, build and active outputs. Preserve retained behavior, concurrency, lifetimes and external ABI. Retire replaced internal paths with their consumers.
- Apply this plan's cleanup stage to the affected code. Remove noncritical logs, diagnostics, throws, catches, error handling, checks, asserts and UI copy. Keep critical behavior at its owner and add no clutter. Follow the shared NVIDIA-backed protection rules. Add no diagnostics, logs, assertions or validation checks in Renderer or RHI.

Acceptance criteria
- Reference shape. Study Ozz offline builder and runtime sampling job in Docs/References.md#integration-precedents. The cooker calls the offline AnimationBuilder and hands cooked runtime data to the player. Runtime SamplingJob owns sampling inputs/context. Remove offline-builder linkage and runtime conversion without creating a shared animation manager.
- Low-complexity acceptance. Read the affected call path at the owning boundary. Intent names and explicit inputs and results show orchestration as ordered steps. Each function has one responsibility and each file groups one cohesive capability or lifetime. Split long mixed-level functions and god files by responsibility. Remove forwarding-only splits and duplicated state. Apply Docs/CodeStyle.md#templates. Avoid new Sparkle-owned templates and replace avoidable existing ones in the affected path with concrete types and named operations.
- Knight/Cesium import/cook/playback, duration, joint association, bind pose and animated RT geometry match defined controls. If IM-08/IM-09 equivalence fails, retain required sampling. Runtime no longer links/calls unused Ozz offline builders; cold load time and memory are measured. Cook-time additions are subtracted from runtime deletions.

Failure modes to reject
- Offline Ozz construction remains in runtime, or cook/runtime copies both become permanent supported paths.
- Required Knight/Cesium curves, joints/timing/rotation or motion/RT data change; source metadata alone is treated as playback proof.

Run focused checks through the changed owners and real retained callers using the shared protocol. Record the observed results, source and input identity, net footprint including added and moved code, and unmet acceptance.

Once this stage's deliverables and required acceptance checks are complete, delete the entire stage section from the plan in the same change, including this prompt. Deletion marks completion. Remove its completed queue and closure entries, repair links and keep the remaining stage numbers. For partial delivery, keep only the unmet work and checks.
```

## Stage 2: Deliver one prepared Knight scene and remove runtime multi-asset composition

GF-14 implementation is delivered across Showcase, AssetCooker, GameFramework, Editor, Launcher and package admission. A level's `SceneAsset` resolves to one prepared manifest. The source namespace in mesh and clip records preserves saved object keys. Independent resource ranges use the existing I/O and CPU schedulers and join before world commit. The [Stage 2 evidence](../../../build/validation/portfolio-reduction/showcase-stage-2/REPORT.md#current-sceneasset-candidate) records control parity, native recooks, invalid input, rollback, cancellation and worker settlement, Editor save, both API smoke runs and the scoped load comparison.

Remaining qualification:

- Verify the reviewed Shipping package inventory when the hash-bound release inputs and matching shader export exist. Check the installed prepared scene and exclude superseded registry and constituent outputs.
- Qualify full-resolution GPU output and equivalent-workload costs with the full native texture cook. The bounded smoke fixture verifies the prepared scene path on both APIs. It used reduced-resolution copies for the scene textures.
- For GPU retirement stress, delay the existing completion boundary during a scene change and observe resource retirement through final queue settlement on both APIs.

[Knight motion](04_Showcase.md#deferred-knight-motion-qualification), GF-13 and the conditional importer changes have separate qualification.

**Implementation prompt:**

```text
Continue only the open Stage 2 qualification in Docs/Implementation/PortfolioReduction/14_SceneCooker.md. Use the checks and matching evidence above through the actual owners.

Preserve the current diagnostic channels. Add no diagnostics, logs, assertions or validation checks in Renderer or RHI. Skip policy-denied actions and defer only the check that needs an unavailable prerequisite. Continue independent work.

Acceptance criteria
- Reference shape. Study Donut dependency composition and NVRHI build alongside enkiTS C task scheduler API in Docs/References.md#integration-precedents. Trace explicit source inputs to parallel constituent work, one prepared manifest and runtime range settlement before commit. Qualification checks the delivered boundary through actual installed/package and GPU consumers.
- Low-complexity acceptance. Trace the delivered call path through its real consumer. Confirm intent-named orchestration, one responsibility per function and cohesive capability or lifetime files. Flag mixed-level functions or god files in the owning stage and keep independent qualification moving. Apply Docs/CodeStyle.md#templates to any code changes. Review avoidable templates with the owning cleanup stage and continue independent verification.

Once this stage's deliverables and required acceptance checks are complete, delete the entire stage section from the plan in the same change, including this prompt. Deletion marks completion. Remove its completed queue and closure entries, repair links and keep the remaining stage numbers. For partial delivery, keep only the unmet work and checks.
```

## Stage 3: Close checked metadata/library ownership

Decisions: SC-01, SC-02.

**Implementation prompt:**

```text
Implement Stage 3 of Docs/Implementation/PortfolioReduction/14_SceneCooker.md: Close checked metadata/library ownership.
Use the Stage protocol in Docs/Implementation/PortfolioReduction/README.md. Read this module plan and its relevant guides and receipts, refresh actual callers and preserve concurrent work.

If policy denies an action, skip it without retrying or bypassing the denial. If a prerequisite or check is unavailable, leave only the dependent change or qualification open. Record the specific blocker and resume condition in the existing plan, then deliver the next independent item in scope from the stage queue during this session.

Required delivery:
Keep cohesive scene-writing and imported-camera/light metadata contracts. Remove builders/record copies whose only consumers were morph/old composition/runtime preparation. Coordinate with MeshCooker/MaterialCooker without merging their explicitly retained libraries or adding a general asset serialization layer.

Implementation rules
- Follow the surviving-design and retirement closure in this plan through real producers, consumers, build and active outputs. Preserve retained behavior, concurrency, lifetimes and external ABI. Retire replaced internal paths with their consumers.
- Apply this plan's cleanup stage to the affected code. Remove noncritical logs, diagnostics, throws, catches, error handling, checks, asserts and UI copy. Keep critical behavior at its owner and add no clutter. Follow the shared NVIDIA-backed protection rules. Add no diagnostics, logs, assertions or validation checks in Renderer or RHI.

Acceptance criteria
- Reference shape. Study glTF 2.0 specification in Docs/References.md#path-transport-and-materials and Epic module organization in Docs/References.md#code-style. Write one scene representation from the retained importer metadata. Keep camera/light translation, asset identity and serialization with their owners and use existing mesh/material libraries through narrow contracts.
- Low-complexity acceptance. Read the affected call path at the owning boundary. Intent names and explicit inputs and results show orchestration as ordered steps. Each function has one responsibility and each file groups one cohesive capability or lifetime. Split long mixed-level functions and god files by responsibility. Remove forwarding-only splits and duplicated state. Apply Docs/CodeStyle.md#templates. Avoid new Sparkle-owned templates and replace avoidable existing ones in the affected path with concrete types and named operations.
- Malformed/truncated/index-invalid data is rejected before accepted publication; runtime readers use exactly the cooked layout produced here. Reviewer can trace source object/joint identity to one scene record and the corresponding runtime resource.

Failure modes to reject
- Metadata pruning drops retained camera/light/material associations or invalidates runtime bounds.
- Moved builders introduce a second serialization model or duplicate records without net simplification.

Run focused checks through the changed owners and real retained callers using the shared protocol. Record the observed results, source and input identity, net footprint including added and moved code, and unmet acceptance.

Once this stage's deliverables and required acceptance checks are complete, delete the entire stage section from the plan in the same change, including this prompt. Deletion marks completion. Remove its completed queue and closure entries, repair links and keep the remaining stage numbers. For partial delivery, keep only the unmet work and checks.
```

## Cleanup stage

**Implementation prompt:**

```text
Implement the cleanup stage in Docs/Implementation/PortfolioReduction/14_SceneCooker.md. Review Tools/Cooking/SceneCooker across the whole owner and its real callers. Ship ready deletions in the current session.

Follow the shared cleanup rules in Docs/Implementation/PortfolioReduction/README.md. Remove noncritical diagnostics, logs, throws, catches, error handling, checks, asserts and unnecessary UI copy, including exclusive support code. Preserve critical failures and protected graphics evidence. Add no diagnostics, logs, assertions or validation checks in Renderer or RHI.

Start with scene assembly, index rebasing, skeleton/clip preparation and publication. Delete trace or count output, proven redundant inner checks and failure adapters that only repeat the error. Keep source admission, representability of cooked indices, joint and animation identity, shared publication guarantees and the minimum source context for actionable rejection.

Cook an affected retained scene and exercise the changed invalid-data or interrupted-publication path. Check output through its real runtime consumer when the representation or validation contract changes.

Skip any policy-denied action. If evidence or a prerequisite is unavailable, defer only the affected removal and deliver the next independent cut. Run the focused checks through existing tools, record the net removal.

Acceptance criteria
- Reference shape. Study Ozz offline builder and runtime sampling job in Docs/References.md#integration-precedents and glTF 2.0 specification in Docs/References.md#path-transport-and-materials. Delete report/adapter code around scene assembly, index admission and animation conversion while preserving each responsibility in a cohesive operation. Keep descriptive failures at the single admission or publication owner.
- Low-complexity acceptance. Read the affected call path at the owning boundary. Intent names and explicit inputs and results show orchestration as ordered steps. Each function has one responsibility and each file groups one cohesive capability or lifetime. Split long mixed-level functions and god files by responsibility. Remove forwarding-only splits and duplicated state. Review existing Sparkle-owned templates across the module and replace avoidable ones with concrete types and named operations. Keep only the narrow generic boundary justified by its actual callers.

Once this stage's deliverables and required acceptance checks are complete, delete the entire stage section from the plan in the same change, including this prompt. Deletion marks completion. Remove its completed queue and closure entries, repair links and keep the remaining stage numbers. For partial delivery, keep only the unmet work and checks.
```

## Ownership handover

Before closing the last stage, read the surviving implementation with its callers and explain its data flow, invariants, threading, failures and destruction in plain source-oriented terms. Remove newly unused state/types/files/build membership, temporary validation code and duplicated comments/docs. Keep evidence outside active plans and current architecture guidance with its proper owner. The shared completion gate applies even to an all-retained module; do not invent deletions to satisfy a line quota.

Take the next ready implementation prompt. Prune verified actions and continue independent work while any checks stay open.
