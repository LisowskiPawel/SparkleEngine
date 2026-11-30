# SceneCooker: staged reduction plan

[Execution order and shared delivery rules](README.md) | [Closed scope record](../PortfolioScopeDecisions.md) | [Engineering](../../Engineering.md)

Status: Stage 2 implementation is delivered and scoped native checks passed. Remaining qualification is listed under Stage 2. The [shared stage protocol](README.md#stage-protocol) applies.

**Execution order: 14 of 21 (first focused visit).** In Wave 5, run Stage 1 after SourceImporters stage 2 and continue Stage 2 qualification as its inputs become available. Resume / dependency: Stage 3 in Wave 5 after SourceImporters stage 3 and MeshCooker/MaterialCooker. Use the [stage queue](README.md#suggested-execution-order) for ready work. Dominant owners can change this module earlier as part of an owned change.

[Design and baseline record](../../../build/validation/portfolio-scenecooker-stage0-20261128/README.md)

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
| GF-14; stage 2 | Qualify the accepted prepared scene with the final Shipping package, full-resolution workload and delayed GPU retirement. | One prepared product, preserved source-qualified identity and bounded parallel reads and decode. |

## Stage 1: Move Ozz preparation into cooking and narrow resampling

Decisions: GF-13, SC-03.

**Implementation prompt:**

```text
Implement Stage 1 of Docs/Implementation/PortfolioReduction/14_SceneCooker.md: Move Ozz preparation into cooking and narrow resampling.
Use the Stage protocol in Docs/Implementation/PortfolioReduction/README.md. Read this module plan and its relevant guides and receipts, refresh actual callers and preserve concurrent work.

Work in the local SparkleEngine checkout. Use existing project checks for the assigned work and matching reports for separate qualification. Record any unmet prerequisite and continue independent work in scope.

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

### Deferred Knight motion qualification

PR-08 retains the animated Knight requirement. The acquired skin and bind recovery produced skinned meshes with zero clips. The animation-only FBX matched 37 of 67 weighted drivers and the retarget missed the rotation bound by 1.12 degrees. The reconstruction from the geometry references missed the position bound by 1.146 mm. The matched Maya skin clusters use dual-quaternion skinning. The [Knight source and motion evidence](../../../build/validation/portfolio-reduction/showcase-stage-2/REPORT.md) records the inputs and bounds.

Resume with an offline method or source that provides complete deformation-joint tracks and binding for the selected take. Verify input hashes, bind pose, duration, sampled positions and rotations, prop motion, skinning and animated RT geometry on both APIs against the acquired references. Use the existing bounds and the single prepared-scene path. Keep Knight's release eligibility false and retain the current importer, clip and skinning support pending equivalence. Use the [Intel source records](../../References.md#scene-sources) and [Ozz preparation and sampling references](../../References.md#integration-precedents) at the offline and runtime boundaries.

## Stage 2: Qualify the prepared scene for Shipping and both APIs

Reuse the observed recook, save, rollback, cancellation and reduced-resolution GPU results from the [prepared-scene receipt](../../../build/validation/portfolio-reduction/showcase-stage-2/REPORT.md#current-sceneasset-candidate).

Remaining qualification:

- Verify the reviewed Shipping package inventory when the hash-bound release inputs and matching shader export exist. Check the installed prepared scene and exclude superseded registry and constituent outputs.
- Qualify full-resolution GPU output and equivalent-workload costs with the full native texture cook. The bounded smoke fixture verifies the prepared scene path on both APIs. It used reduced-resolution copies for the scene textures.
- For GPU retirement stress, delay the existing completion boundary during a scene change and observe resource retirement through final queue settlement on both APIs.

[Knight motion](#deferred-knight-motion-qualification), GF-13 and the conditional importer changes have separate qualification.

**Implementation prompt:**

```text
Continue only the open Stage 2 qualification in Docs/Implementation/PortfolioReduction/14_SceneCooker.md. Use the checks and matching evidence above through the actual owners.

Work in the local SparkleEngine checkout. Use existing project checks for the assigned work and matching reports for separate qualification. Record any unmet prerequisite and continue independent work in scope.

Preserve the current diagnostic channels. Add no diagnostics, logs, assertions or validation checks in Renderer or RHI.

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

Work in the local SparkleEngine checkout. Use existing project checks for the assigned work and matching reports for separate qualification. Record any unmet prerequisite and continue independent work in scope.

Required delivery:
Keep cohesive scene-writing and imported-camera/light metadata contracts. Remove builders/record copies whose only consumers were morph/old composition/runtime preparation. Coordinate with MeshCooker/MaterialCooker without merging their explicitly retained libraries or adding a general asset serialization layer.

Implementation rules
- Follow the surviving-design and retirement closure in this plan through real producers, consumers, build and active outputs. Preserve retained behavior, concurrency, lifetimes and external ABI. Retire replaced internal paths with their consumers.
- Apply this plan's cleanup stage to the affected code. Remove noncritical logs, diagnostics, throws, catches, error handling, checks, asserts and UI copy. Keep critical behavior at its owner and add no clutter. Follow the shared NVIDIA-backed protection rules. Add no diagnostics, logs, assertions or validation checks in Renderer or RHI.

Acceptance criteria
- Reference shape. Study glTF 2.0 specification in Docs/References.md#path-transport-and-materials and Epic module organization in Docs/References.md#code-style. Write one scene representation from the retained importer metadata. Keep camera/light translation, asset identity and serialization with their owners and use existing mesh/material libraries through narrow contracts.
- Low-complexity acceptance. Read the affected call path at the owning boundary. Intent names and explicit inputs and results show orchestration as ordered steps. Each function has one responsibility and each file groups one cohesive capability or lifetime. Split long mixed-level functions and god files by responsibility. Remove forwarding-only splits and duplicated state. Apply Docs/CodeStyle.md#templates. Avoid new Sparkle-owned templates and replace avoidable existing ones in the affected path with concrete types and named operations.
- Use local cooker fixtures to verify that malformed records, truncated data and invalid indices are rejected before publication. Runtime readers use the cooked layout produced by this cooker. Reviewer can trace source object/joint identity to one scene record and the corresponding runtime resource.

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

Work in the local SparkleEngine checkout. Use existing regression checks for the affected code, review matching qualification reports and record the net removal. Record any unmet prerequisite and continue independent cleanup.

Follow the shared cleanup rules in Docs/Implementation/PortfolioReduction/README.md. Remove noncritical diagnostics, logs, throws, catches, error handling, checks, asserts and unnecessary UI copy, including exclusive support code. Preserve critical failures and protected graphics evidence. Add no diagnostics, logs, assertions or validation checks in Renderer or RHI.

Start with scene assembly, index rebasing, skeleton/clip preparation and publication. Delete trace or count output, proven redundant inner checks and failure adapters that only repeat the error. Keep source admission, representability of cooked indices, joint and animation identity, shared publication guarantees and the minimum source context for actionable rejection.

Cook an affected retained scene and exercise the changed invalid-data or interrupted-publication path. Check output through its real runtime consumer when the representation or validation contract changes.

Acceptance criteria
- Reference shape. Study Ozz offline builder and runtime sampling job in Docs/References.md#integration-precedents and glTF 2.0 specification in Docs/References.md#path-transport-and-materials. Delete report/adapter code around scene assembly, index admission and animation conversion while preserving each responsibility in a cohesive operation. Keep descriptive failures at the single admission or publication owner.
- Low-complexity acceptance. Read the affected call path at the owning boundary. Intent names and explicit inputs and results show orchestration as ordered steps. Each function has one responsibility and each file groups one cohesive capability or lifetime. Split long mixed-level functions and god files by responsibility. Remove forwarding-only splits and duplicated state. Review existing Sparkle-owned templates across the module and replace avoidable ones with concrete types and named operations. Keep only the narrow generic boundary justified by its actual callers.

Once this stage's deliverables and required acceptance checks are complete, delete the entire stage section from the plan in the same change, including this prompt. Deletion marks completion. Remove its completed queue and closure entries, repair links and keep the remaining stage numbers. For partial delivery, keep only the unmet work and checks.
```

## Ownership handover

Before closing the last stage, read the surviving implementation with its callers and explain its data flow, invariants, threading, failures and destruction in plain source-oriented terms. Remove newly unused state/types/files/build membership, temporary validation code and duplicated comments/docs. Keep evidence outside active plans and current architecture guidance with its proper owner. The shared completion gate applies even to an all-retained module; do not invent deletions to satisfy a line quota.

Take the next ready implementation prompt. Prune verified actions and continue independent work while any checks stay open.
