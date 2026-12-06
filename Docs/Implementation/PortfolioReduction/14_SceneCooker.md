# SceneCooker: staged reduction plan

[Execution order and shared delivery rules](README.md) | [Closed scope record](../PortfolioScopeDecisions.md) | [Engineering](../../Engineering.md)

Status: Stages 1 and 2 have delivered their production paths. Remaining animation, GPU and package qualification is listed below. The [shared stage protocol](README.md#stage-protocol) applies.

**Execution order: 14 of 21 (first focused visit).** Continue Stage 1 jointly with SourceImporters Stage 2 when qualified Knight motion inputs are available. Continue Stage 2 qualification as its inputs become available. Stage 3 is in Wave 5. Use the [stage queue](README.md#suggested-execution-order) for ready work. Dominant owners can change this module earlier as part of an owned change.

[Design and baseline record](../../../build/validation/portfolio-scenecooker-stage0-20261128/README.md)

## Outcome and ownership

Prepare the exact runtime scene and animation products offline, eliminating runtime authoring/general composition without removing parallel loading or playback.

**Retain:** Distinct library boundary, checked scene metadata, source cameras/lights, selected skeleton/clip data, reusable resource identities and correct dependency records.

**Target flow:** Checked imported sources + fixed Showcase preparation -> one flattened checked scene/ready Ozz runtime records -> scene registry/manifest -> parallel runtime loading.

Dominant execution owner for: GF-13, GF-14, SC-01, SC-02, SC-03. Cross-module deletion/refactoring is authorized for this owner's complete system; keep touched module dependency/lifetime rules.

## Adapt the surviving design

- **Prepared runtime data:** own source-to-runtime Ozz construction and the flat assembly of project-declared inputs. Emit one scene with ready runtime skeleton/clip data. Update runtime loading and manifests together using the declared source dependencies. Showcase data owns asset identities and paths. Cooking needs only the declared inputs and product identity.
- **One checked scene contract:** narrow indices, resource references, metadata and writer/parser intermediates after composition cuts. Keep reusable within-scene resources, authored cameras/lights and skeletal rebasing correct. Conditional curve/resampler removal follows native animation equivalence; retain the minimum required single working path if it fails.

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
| GF-13; stage 1 | Qualify prepared animation through the final game and editor playback, animated RT geometry and runtime package inventories. | Parallel animation evaluation, skeleton/clip identity, Ozz runtime and source attribution. |
| SC-03; stage 1 | Narrow curve sampling and clip selection only after IM-08/IM-09 equivalence. | Current TRS/quaternion sampling, bind pose and timing, including retained Step and CubicSpline support. |
| GF-14; stage 2 | Qualify the accepted prepared scene with the final Shipping package, full-resolution workload and delayed GPU retirement. | One prepared product, preserved source-qualified identity and bounded parallel reads and decode. |

## Stage 1: Move Ozz preparation into cooking and narrow resampling

Decisions: GF-13, SC-03.

SceneCooker prepares the Ozz skeleton and clip archives directly from imported skin bindings and curves. GameFramework admits the archives and samples them with per-playback contexts. See the [local cutover receipt](../../../build/validation/portfolio-reduction/scenecooker-stage-1/REPORT.md).

Remaining qualification:

- Compare animated RT geometry and playback against native controls in the current Game and Editor on D3D12 and Vulkan. Exercise the [Knight motion gate](#deferred-knight-motion-qualification) with complete deformation-joint inputs.
- Verify Ozz runtime and source attribution in the final package inventory.
- Revisit Step, CubicSpline and clip selection with [SourceImporters Stage 2](07_SourceImporters.md#stage-2-narrow-animation-curves-and-clip-selection-conditionally). IM-08/IM-09 still require the authored CesiumMan error bounds and a qualified Knight take.

### Deferred Knight motion qualification

PR-08 retains the animated Knight requirement. The acquired skin and bind recovery produced skinned meshes with zero clips. The animation-only FBX matched 37 of 67 weighted drivers and the retarget missed the rotation bound by 1.12 degrees. The reconstruction from the geometry references missed the position bound by 1.146 mm. The matched Maya skin clusters use dual-quaternion skinning. The [Knight source and motion evidence](../../../build/validation/portfolio-reduction/showcase-stage-2/REPORT.md) records the inputs and bounds.

Resume with an offline method or source that provides complete deformation-joint tracks and binding for the selected take. Verify input hashes, bind pose, duration, sampled positions and rotations, prop motion, skinning and animated RT geometry on both APIs against the acquired references. Use the existing bounds and the single prepared-scene path. Keep Knight out of public release payloads and retain the current importer, clip and skinning support pending equivalence. Use the [Intel source records](../../References.md#scene-sources) and [Ozz preparation and sampling references](../../References.md#integration-precedents) at the offline and runtime boundaries.

## Stage 2: Qualify the prepared scene for Shipping and both APIs

Reuse the observed recook, save, rollback, cancellation and reduced-resolution GPU results from the [prepared-scene receipt](../../../build/validation/portfolio-reduction/showcase-stage-2/REPORT.md#current-sceneasset-candidate).

The [Stage 2 follow-up receipt](../../../build/validation/portfolio-reduction/scenecooker-stage-2/REPORT.md) records native CesiumMan retirement and full-resolution Knight readbacks in the reference Game and Editor on both APIs. The authored shared-mesh control covers indexed geometry, tangent handedness, material binding and two distinct instances of one cooked mesh.

Remaining qualification:

- Obtain the reviewed release inventory and matching shader export from [BuildPackaging](09_BuildPackaging.md), then verify the installed Shipping products and check the archive for superseded registry and constituent outputs. The previous inventory failed the source identity check.
- Complete the combined full-resolution production cook and compare costs on a matched Knight and CesiumMan workload. The local encoder variant furnished the full-resolution reference workload for GPU checks.
- Resolve the full-resolution Knight to Empty device loss. The reference Editor reproduced it on D3D12 and Vulkan with normal retirement. Then verify full-resolution playback and delayed retirement on matching current Game and Editor binaries.

[Knight motion](#deferred-knight-motion-qualification), GF-13 and the conditional importer changes have separate qualification.

**Implementation prompt:**

```text
Continue only the open Stage 2 qualification in Docs/Implementation/PortfolioReduction/14_SceneCooker.md. Use the checks and matching evidence above through the actual owners.

Apply the shared Stage protocol in Docs/Implementation/PortfolioReduction/README.md#stage-protocol.

Preserve the current diagnostic channels.

Acceptance criteria
- Reference shape. Study Donut dependency composition and NVRHI build alongside enkiTS C task scheduler API in Docs/References.md#integration-precedents. Trace explicit source inputs to parallel constituent work, one prepared manifest and runtime range settlement before commit. Qualification checks the delivered boundary through actual installed/package and GPU consumers.
```

## Stage 3: Close checked metadata/library ownership

Decisions: SC-01, SC-02.

**Implementation prompt:**

```text
Implement Stage 3 of Docs/Implementation/PortfolioReduction/14_SceneCooker.md: Close checked metadata/library ownership.

Apply the shared Stage protocol in Docs/Implementation/PortfolioReduction/README.md#stage-protocol.

Required delivery:
Keep cohesive scene-writing and imported-camera/light metadata contracts. Remove builders/record copies whose only consumers were old composition or runtime preparation. Coordinate with MeshCooker/MaterialCooker without merging their explicitly retained libraries or adding a general asset serialization layer.

Acceptance criteria
- Reference shape. Study glTF 2.0 specification in Docs/References.md#path-transport-and-materials and Epic module organization in Docs/References.md#code-style. Write one scene representation from the retained importer metadata. Keep camera/light translation, asset identity and serialization with their owners and use existing mesh/material libraries through narrow contracts.
- Use local cooker fixtures to verify that malformed records, truncated data and invalid indices are rejected before publication. Runtime readers use the cooked layout produced by this cooker. Trace source-qualified object identity and joint identity from metadata through the existing scene record to their runtime consumers. Keep external data checks at the admission boundary.

Failure modes to reject
- Metadata pruning drops retained camera/light/material associations or invalidates runtime bounds.
- Moved builders introduce a second serialization model or duplicate records without net simplification.
```

## Cleanup stage

**Implementation prompt:**

```text
Implement the cleanup stage in Docs/Implementation/PortfolioReduction/14_SceneCooker.md. Review Tools/Cooking/SceneCooker across the whole owner and its real callers. Ship ready deletions in the current session.

Apply the shared Stage protocol in Docs/Implementation/PortfolioReduction/README.md#stage-protocol.

Start with scene assembly, index rebasing, skeleton/clip preparation and publication. Delete trace or count output, proven redundant inner checks and failure adapters that only repeat the error. Keep source admission, representability of cooked indices, joint and animation identity, shared publication guarantees and the minimum source context for actionable rejection.

Cook an affected retained scene and exercise the changed invalid-data or interrupted-publication path. Check output through its real runtime consumer when the representation or validation contract changes.

Acceptance criteria
- Reference shape. Study Ozz offline builder and runtime sampling job in Docs/References.md#integration-precedents and glTF 2.0 specification in Docs/References.md#path-transport-and-materials. Delete report/adapter code around scene assembly, index admission and animation conversion while preserving each responsibility in a cohesive operation. Keep descriptive failures at the single admission or publication owner.
```

## Ownership handover

Before closing the last stage, read the surviving implementation with its callers and explain its data flow, invariants, threading, failures and destruction in plain source-oriented terms. Remove newly unused state/types/files/build membership, temporary validation code and duplicated comments/docs. Keep evidence outside active plans and current architecture guidance with its proper owner. The shared completion gate applies even to an all-retained module; do not invent deletions to satisfy a line quota.

Take the next ready implementation prompt. Prune verified actions and continue independent work while any checks stay open.
