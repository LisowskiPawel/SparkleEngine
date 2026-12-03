# SourceImporters: staged reduction plan

[Execution order and shared delivery rules](README.md) | [Closed scope record](../PortfolioScopeDecisions.md) | [Engineering](../../Engineering.md)

Status: active. Follow the [shared stage protocol](README.md#stage-protocol).

**Execution order: 07 of 21 (first focused visit).** Stage 2 precedes SceneCooker stage 1. Stage 3 follows prepared-scene implementation in Wave 5. Use the [stage queue](README.md#suggested-execution-order) for ready work. Dominant owners can change this module earlier as part of an owned change.

[Design and baseline record](../../../build/validation/portfolio-reduction/sourceimporters-stage-0/REPORT.md)

## Outcome and ownership

Admit only the retained scene inputs and animation subset, preserving exact geometry/material/camera/light semantics needed by the portfolio.

**Retain:** cgltf glTF/GLB, FBX/Assimp for Bistro/Knight, source-authored cameras/lights, tangent generation/remapping and basic skeletal input. Shared geometry/material/bone conversion remains.

**Target flow:** Explicit source path -> format reader -> one checked imported scene representation -> cookers. Imported arrays/indices and owned bytes remain valid through parallel consumers.

Dominant execution owner for: IM-01, IM-02, IM-03, IM-04, IM-05, IM-06, IM-07, IM-08, IM-09, RV-04, RV-05. Cross-module deletion/refactoring is authorized for this owner's complete system; keep touched module dependency/lifetime rules.

## Adapt the surviving design

- **Retained conversion:** preserve glTF/GLB and external-texture FBX admission as Stage 3 narrows conversion and cooker handoffs. Keep source units, shared geometry conversion and external texture identities.
- **Animation by actual need:** conditionally narrow curve/clip conversion only after Knight/Cesium equivalence. Update imported records and cook consumers to the single qualified selection path; remove unneeded resampling/selection plumbing rather than leaving a disabled general importer. Preserve source cameras/lights, units, skeleton identity, tangents and owned bytes for parallel consumers.

**Structural acceptance:** native-import retained Bistro/Knight/Cesium sources, audit external texture identities and verify cooked moving output. Show removal of obsolete imported fields and callbacks through consumers. Silent curve approximation, static-pose substitution, dangling source spans or loss of FBX support fails; a failed conditional cut stays open.

**References used in the stages.** [Integration precedents](../../References.md#integration-precedents), [glTF and material references](../../References.md#path-transport-and-materials). Each prompt identifies the counterpart and the local source shape to accept.

Apply the [shared before/after design gate](README.md#reshape-the-surviving-design) within the existing owning stages; these requirements do not authorize additional feature cuts.

## Footprint and reduction obligation

Stage 0 measured **89 files / 5,900 physical code/script lines** in SourceImporters. The [ledger](README.md#footprint-and-size-targets) records the original retirement allocations and how to count net reductions.

Measured containing scopes that need a smaller replacement (overlapping; **not deletable totals**):

| Decision | Existing shared/replacement scope |
| --- | --- |
| IM-08 | 4 files / 439 lines |
| IM-09 | 6 files / 547 lines |

## Named retirement closure

These are source-audit seeds for the owning stages, including indirect code/build/data paths. Follow the shared last-consumer fixed-point procedure; names alone are not a blind delete list. Refresh actual callers before editing. Remove a closure row only when its owning stage is verified complete; split a partially delivered row rather than retain a completed diary. Full third-party runtime/build removals require their own last-consumer proof.

| Decision / owning stage | Direct system and secondary retirement to close | Protected surviving consumers / boundary |
| --- | --- | --- |
| IM-08; stage 2 | Unused Step/Cubic curve semantics. Retire only unused sampler enum/validation/tangent coefficients/interpolation branches and cook resampling paths after all retained animation producers use the proven subset. Regenerate cooked data for the current reader. | Required linear TRS/quaternion sampling, timing/rotations and any Step/Cubic semantics actually needed by Knight/Cesium until equivalence passes. |
| IM-09; stage 2 | Unbounded every-source-animation-clip obligation. Close generic clip selectors/catalog/state/metadata/load paths superseded by explicit required clips, while checking multiple skeleton associations and downstream Ozz/cooker/runtime consumers. | Every channel/clip necessary for the selected Knight/Cesium motion; no static-pose fallback or forced serial prep. |

## Stage 2: Narrow animation curves and clip selection conditionally

Decisions: IM-08, IM-09.

The selection and curve cuts remain conditional. The intended sources are CesiumMan's unnamed clip at index 0 and the equivalent prepared take for Knight's `Take 001` at index 0. The current Knight cook and the recovered-skin fixture both emit zero clips. CesiumMan's cooked clip preserves its duration and all 57 channels, but the current Ozz playback exceeds the frozen local translation and rotation bounds. Resume once Knight has a qualified moving take and both prepared clips pass the pose, skinning, previous-frame and RT checks on D3D12 and Vulkan. [Knight motion gate](14_SceneCooker.md#deferred-knight-motion-qualification) · [Native cook and sampling evidence](../../../build/validation/portfolio-reduction/sourceimporters-stage-2/REPORT.md)

**Implementation prompt:**

```text
Implement Stage 2 of Docs/Implementation/PortfolioReduction/07_SourceImporters.md: Narrow animation curves and clip selection conditionally.

Apply the shared Stage protocol in Docs/Implementation/PortfolioReduction/README.md#stage-protocol.

Required delivery:
Select required Knight/Cesium clips explicitly; drop Step/Cubic/all-source-clips obligations only after prepared equivalent data passes. Preserve linear TRS/quaternion interpolation, timing, bind transforms, joint association and all required channels. Integrate with SceneCooker Ozz preparation; do not add a second runtime conversion path or force one worker.

Acceptance criteria
- Reference shape. Study glTF 2.0 specification in Docs/References.md#path-transport-and-materials and Ozz offline builder and runtime sampling job in Docs/References.md#integration-precedents. Identify source interpolation and selected clips at import. Cook compatible tracks offline and leave runtime sampling with Ozz. Split clip selection from interpolation mechanics and use the existing equivalence gate.
- Import/cook and threaded runtime playback of Knight and CesiumMan on both APIs preserve motion, skinning, previous-frame and RT geometry behavior. If either needs a supposedly removed curve/clip route, retain that minimum support and leave the cut conditional. Source declarations or a static pose do not pass.

Failure modes to reject
- Required Knight/Cesium clips/curves/channels are lost or alter bind pose, timing, skinning or RT motion.
- A forced linear/static fallback hides missing semantics, or both old/new animation admission routes are kept.
```

## Stage 3: Narrow retained conversion flow and external references

Decisions: IM-01, IM-02, IM-04, IM-05, IM-07, RV-04.

**Implementation prompt:**

```text
Implement Stage 3 of Docs/Implementation/PortfolioReduction/07_SourceImporters.md: Narrow retained conversion flow and external references.

Apply the shared Stage protocol in Docs/Implementation/PortfolioReduction/README.md#stage-protocol.

Required delivery:
After fixed Knight preparation, remove unused importer-to-cooker adapters and duplicated coordinate/unit/material conversion. Keep source cameras/lights and MikkTSpace-backed missing tangents: DamagedHelmet plus ABeautifulGame need them. Retain current FBX source pipeline, not an external-only conversion replacement.

Acceptance criteria
- Reference shape. Study cgltf parsing and accessors in Docs/References.md#integration-precedents and glTF 2.0 specification in Docs/References.md#path-transport-and-materials. Native parsing/buffer reads feed a single translation for units, tangents and materials. Keep camera/light extraction and material conversion in cohesive capability owners with no repeated coordinate or reference policy.
- Check geometry/index bounds, normals/tangents/handedness, units, camera/light transforms and texture paths. Compare imported/cooked outputs and bounded rendered examples; retained inputs render correctly, and narrowed admissions have no permissive fallback.

Failure modes to reject
- Unit/coordinate/tangent/camera/light/material conversion is duplicated or applied twice.
- DamagedHelmet/ABeautifulGame normal mapping or retained FBX behavior regresses while a metadata-only check passes.
```

## Cleanup stage

**Implementation prompt:**

```text
Implement the cleanup stage in Docs/Implementation/PortfolioReduction/07_SourceImporters.md. Review Tools/Import/SourceImporters across the whole owner and its real callers. Ship ready deletions in the current session.

Apply the shared Stage protocol in Docs/Implementation/PortfolioReduction/README.md#stage-protocol.

Start with retained glTF/GLB and Assimp FBX admission and conversion. Remove per-file or per-item success chatter, redundant internal guards and catches that reissue the same parser failure. Keep rejection of malformed inputs and bad bounds, checked index and binding conversion, and the source context needed to fix a failed import.

Compare an affected retained import through its cooker and verify rejection of a representative invalid local asset fixture. Keep authored geometry, material, animation or camera/light semantics that the change touches.

Acceptance criteria
- Reference shape. Study cgltf parsing and accessors in Docs/References.md#integration-precedents. Leave one parser/admission failure and checked translation at its owner. Remove repeated adapter checks or success messages without moving native parsing or vertex/material conversion into workflow code.
```

## Ownership handover

Before closing the last stage, read the surviving implementation with its callers and explain its data flow, invariants, threading, failures and destruction in plain source-oriented terms. Remove newly unused state/types/files/build membership, temporary validation code and duplicated comments/docs. Keep evidence outside active plans and current architecture guidance with its proper owner. The shared completion gate applies even to an all-retained module; do not invent deletions to satisfy a line quota.

Take the next ready implementation prompt. Prune verified actions and continue independent work while any checks stay open.
