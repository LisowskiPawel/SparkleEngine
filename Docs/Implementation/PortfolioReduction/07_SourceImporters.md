# SourceImporters: staged reduction plan

[Execution order and shared delivery rules](README.md) | [Closed scope record](../PortfolioScopeDecisions.md) | [Engineering](../../Engineering.md)

Status: planned, source inspected on 25 November 2026 at `039d7b802` with the current documentation working tree. No stage is delivered by writing this plan. The [shared stage protocol](README.md#stage-protocol) applies without duplication here; remove each verified stage in the delivery change.

**Execution order: 07 of 21 (first focused visit).** Start: Stages 0-1 in Wave 2. Resume / dependency: Stage 2 before SceneCooker stage 1; stage 3 after SceneCooker stage 2, in Wave 5. Use the [stage queue](README.md#suggested-execution-order) for ready work. Dominant owners can change this module earlier as part of an owned change.

## Outcome and ownership

Admit only the retained scene inputs and animation subset, preserving exact geometry/material/camera/light semantics needed by the portfolio.

**Retain:** cgltf glTF/GLB, FBX/Assimp for Bistro/Knight, source-authored cameras/lights, tangent generation/remapping and basic skeletal input. Shared geometry/material/bone conversion remains.

**Target flow:** Explicit source path -> format reader -> one checked imported scene representation -> cookers. Imported arrays/indices and owned bytes remain valid through parallel consumers.

Dominant execution owner for: IM-01, IM-02, IM-03, IM-04, IM-05, IM-06, IM-07, IM-08, IM-09, RV-04, RV-05. Cross-module deletion/refactoring is authorized for this owner's complete system; keep touched module dependency/lifetime rules.

## Adapt the surviving design

- **Explicit admitted inputs:** after PLY and embedded FBX extraction retirement, narrow source admission, imported material/texture references and error paths to the retained glTF/GLB and external-texture FBX routes. Remove extraction/cache options and intermediates through cooker callers; keep the Assimp FBX recipe and shared geometry conversion.
- **Animation by actual need:** conditionally narrow curve/clip conversion only after Knight/Cesium equivalence. Update imported records and cook consumers to the single qualified selection path; remove unneeded resampling/selection plumbing rather than leaving a disabled general importer. Preserve source cameras/lights, units, skeleton identity, tangents and owned bytes for parallel consumers.

**Structural acceptance:** native-import retained Bistro/Knight/Cesium sources, audit external texture identities and verify cooked moving output. Show removal of obsolete imported fields and callbacks through consumers. Silent curve approximation, static-pose substitution, dangling source spans or loss of FBX support fails; a failed conditional cut stays open.

**References used in the stages.** [Integration precedents](../../References.md#integration-precedents), [glTF and material references](../../References.md#path-transport-and-materials). Each prompt identifies the counterpart and the local source shape to accept.

Apply the [shared before/after design gate](README.md#reshape-the-surviving-design) within the existing owning stages; these requirements do not authorize additional feature cuts.

## Footprint and reduction obligation

Containing module baseline: **89 files / 5,900 physical code/script lines**. Assigned cross-module whole-file retirement candidates: **4 files / 269 lines**; assigned shared spans: **0 lines in 0 files**. These are unique allocations from the [ledger](README.md#footprint-and-size-targets), not a guaranteed net diff. Required replacements/callers, moved code and new retained behavior are accounted there. Data-only changes do not count as native code savings.

Measured containing scopes that need a smaller replacement (overlapping; **not deletable totals**):

| Decision | Existing shared/replacement scope |
| --- | --- |
| IM-08 | 4 files / 439 lines |
| IM-09 | 6 files / 547 lines |

## Named retirement closure

These are source-audit seeds for the owning stages, including indirect code/build/data paths. Follow the shared last-consumer fixed-point procedure; names alone are not a blind delete list. Refresh actual callers before editing. Remove a closure row only when its owning stage is verified complete; split a partially delivered row rather than retain a completed diary. Full third-party runtime/build removals require their own last-consumer proof.

| Decision / owning stage | Direct system and secondary retirement to close | Protected surviving consumers / boundary |
| --- | --- | --- |
| IM-03, RV-05; stage 1 | PLY-only importer/dispatch. Remove SourceSceneImporter format admission, PLY adapter/options/build selection and ASSIMP_BUILD_PLY_IMPORTER ON in ThirdParty/assimp/Dependency.cmake. Recompute upstream compiled objects/deployment/notices actually affected; no whole Assimp deletion. | FBX importer/material bounds patch and shared Assimp conversion/zlib/runtime; cached upstream source and historical evidence are not authored source savings. |
| IM-06; stage 1 | FBX embedded texture extraction/cache/TGA encoder. Retire FbxEmbeddedTextureImporter, extraction vector/material handoff, imported-cache root helper and cache-path/encoding APIs only if their last users vanish. Check Core/ToolSupport and texture request source-root logic. | External Bistro DDS and Knight FBX; shared PNG/TGA/stb, JPEG/WIC, zlib/TinyEXR and any non-embedded input users. |
| IM-08; stage 2 | Unused Step/Cubic curve semantics. Retire only unused sampler enum/validation/tangent coefficients/interpolation branches and cook resampling paths after all retained animation producers use the proven subset. Regenerate cooked data; no reader compatibility version. | Required linear TRS/quaternion sampling, timing/rotations and any Step/Cubic semantics actually needed by Knight/Cesium until equivalence passes. |
| IM-09; stage 2 | Unbounded every-source-animation-clip obligation. Close generic clip selectors/catalog/state/metadata/load paths superseded by explicit required clips, while checking multiple skeleton associations and downstream Ozz/cooker/runtime consumers. | Every channel/clip necessary for the selected Knight/Cesium motion; no static-pose fallback or forced serial prep. |

## Stage 0: freeze the actual responsibility and smaller target

Read the retained nine-at-audit glTF/GLB and three FBX metadata, then actually import native Knight/Bistro before extraction deletion. Refresh the current ten-map target after Candles removal. CesiumMan declares one clip/57 LINEAR samplers; FBX samplers default linear. This is evidence for a candidate subset, not runtime animation qualification.

Start at these current sources (entry/retirement seeds, not a blind delete list):

- [Tools/Import/SourceImporters/Private/Fbx/FbxImporter.cpp](../../../Tools/Import/SourceImporters/Private/Fbx/FbxImporter.cpp)
- [Tools/Import/SourceImporters/Private/Fbx/FbxEmbeddedTextureImporter.cpp](../../../Tools/Import/SourceImporters/Private/Fbx/FbxEmbeddedTextureImporter.cpp)
- [Tools/Import/SourceImporters/Private/Gltf/Geometry/GltfMeshGeometryExtractor.cpp](../../../Tools/Import/SourceImporters/Private/Gltf/Geometry/GltfMeshGeometryExtractor.cpp)
- [Tools/Import/SourceImporters/Private/Fbx/FbxAnimationImporter.cpp](../../../Tools/Import/SourceImporters/Private/Fbx/FbxAnimationImporter.cpp)

**Implementation prompt:**

```text
Prepare Stage 0 of Docs/Implementation/PortfolioReduction/07_SourceImporters.md: freeze the actual responsibility and smaller target.
Use the Stage protocol in Docs/Implementation/PortfolioReduction/README.md. Read this module plan and its relevant guides and receipts, refresh actual callers and preserve concurrent work.

If policy denies an action, skip it without retrying or bypassing the denial. If a prerequisite or check is unavailable, leave only the dependent change or qualification open. Record the specific blocker and resume condition in the existing plan, then deliver the next independent item in scope from the stage queue during this session.

Apply this plan's cleanup stage to the affected code. Remove noncritical logs, diagnostics, throws, catches, error handling, checks, asserts and UI copy. Keep critical behavior at its owner and add no clutter. Follow the shared NVIDIA-backed protection rules. Add no diagnostics, logs, assertions or validation checks in Renderer or RHI.

Acceptance criteria
- Reference shape. Study cgltf parsing and accessors alongside Assimp build options in Docs/References.md#integration-precedents. Sketch native parse/admission, checked translation and cooked input as separate ownership steps. Link only formats the retained callers exercise and keep vendor-specific records inside the adapter.
- Low-complexity acceptance. The proposed call path reads as intent-named steps with explicit inputs and results. Give each function one purpose and group mechanics by capability or lifetime. Reject long mixed-level functions, god files and forwarding-only splits in the proposed design. Plan concrete types and named operations under Docs/CodeStyle.md#templates. Trace existing templates to the callers that still need them and identify ones the change can remove.
- Trace the actual source, producer/consumer and lifetime chain. Identify the affected APIs, state, targets and outputs. List what is retired, who still consumes retained pieces and what remains unresolved.
- Specify the smaller survivor contract and footprint budget. Identify the existing owner checks and error reporting to reuse.
- Fix the relevant success, failure and lifetime checks and any comparison bounds needed to judge the candidate. Preserve the recorded concurrency and lifetime contracts.

Failure modes to reject
- Historical SourceImporters paths, footprint counts or old receipts are treated as current without tracing actual callers/build inputs.

Start the first ready production change in the same session once its callers, required inputs and invariants are understood. Keep only the plan details or evidence needed for decisions that still depend on them.

Once this stage's deliverables and required acceptance checks are complete, delete the entire stage section from the plan in the same change, including this prompt. Deletion marks completion. Remove its completed queue and closure entries, repair links and keep the remaining stage numbers. For partial delivery, keep only the unmet work and checks.
```

## Stage 1: Remove PLY and embedded FBX texture extraction

Decisions: IM-03, IM-06, RV-05.

**Implementation prompt:**

```text
Implement Stage 1 of Docs/Implementation/PortfolioReduction/07_SourceImporters.md: Remove PLY and embedded FBX texture extraction.
Use the Stage protocol in Docs/Implementation/PortfolioReduction/README.md. Read this module plan and its relevant guides and receipts, refresh actual callers and preserve concurrent work.

If policy denies an action, skip it without retrying or bypassing the denial. If a prerequisite or check is unavailable, leave only the dependent change or qualification open. Record the specific blocker and resume condition in the existing plan, then deliver the next independent item in scope from the stage queue during this session.

Required delivery:
Delete PLY-only reader/dispatch/build options and stop compiling Assimp's PLY importer (ASSIMP_BUILD_PLY_IMPORTER) and FBX embedded-image extraction/cache/TGA encoding plus exclusive callers and cache writes. Retain Assimp FBX and externally resolved Bistro DDS, PNG/JPEG/default EXR routes. Remove unsupported admission explicitly; do not delete shared Assimp or TGA decoding used elsewhere. GameFramework owns morph removal through this importer.

Implementation rules
- Follow the surviving-design and retirement closure in this plan through real producers, consumers, build and active outputs. Preserve retained behavior, concurrency, lifetimes and external ABI. Retire replaced internal paths with their consumers.
- Apply this plan's cleanup stage to the affected code. Remove noncritical logs, diagnostics, throws, catches, error handling, checks, asserts and UI copy. Keep critical behavior at its owner and add no clutter. Follow the shared NVIDIA-backed protection rules. Add no diagnostics, logs, assertions or validation checks in Renderer or RHI.

Acceptance criteria
- Reference shape. Study Assimp build options alongside cgltf parsing and accessors in Docs/References.md#integration-precedents. Disable PLY at the vendor target and retire its Sparkle dispatch. Keep FBX geometry ingest and external texture resolution distinct so deleting embedded-image extraction leaves no report/cache adapter.
- Low-complexity acceptance. Read the affected call path at the owning boundary. Intent names and explicit inputs and results show orchestration as ordered steps. Each function has one responsibility and each file groups one cohesive capability or lifetime. Split long mixed-level functions and god files by responsibility. Remove forwarding-only splits and duplicated state. Apply Docs/CodeStyle.md#templates. Avoid new Sparkle-owned templates and replace avoidable existing ones in the affected path with concrete types and named operations.
- Native retained FBX imports confirm no embedded payload is required; missing external texture errors stay actionable. PLY/embedded unsupported inputs fail cleanly and cannot partially replace accepted outputs. Knight skeleton/geometry and Bistro material/camera/light conversion remain intact.

Failure modes to reject
- PLY/embedded extraction survives through another dispatch/cache route or a permissive fallback.
- Shared FBX/Assimp/external DDS conversion is deleted, or native import reveals a retained embedded-texture need.

Run focused checks through the changed owners and real retained callers using the shared protocol. Record the observed results, source and input identity, net footprint including added and moved code, and unmet acceptance.

Once this stage's deliverables and required acceptance checks are complete, delete the entire stage section from the plan in the same change, including this prompt. Deletion marks completion. Remove its completed queue and closure entries, repair links and keep the remaining stage numbers. For partial delivery, keep only the unmet work and checks.
```

## Stage 2: Narrow animation curves and clip selection conditionally

Decisions: IM-08, IM-09.

**Implementation prompt:**

```text
Implement Stage 2 of Docs/Implementation/PortfolioReduction/07_SourceImporters.md: Narrow animation curves and clip selection conditionally.
Use the Stage protocol in Docs/Implementation/PortfolioReduction/README.md. Read this module plan and its relevant guides and receipts, refresh actual callers and preserve concurrent work.

If policy denies an action, skip it without retrying or bypassing the denial. If a prerequisite or check is unavailable, leave only the dependent change or qualification open. Record the specific blocker and resume condition in the existing plan, then deliver the next independent item in scope from the stage queue during this session.

Required delivery:
Select required Knight/Cesium clips explicitly; drop Step/Cubic/all-source-clips obligations only after prepared equivalent data passes. Preserve linear TRS/quaternion interpolation, timing, bind transforms, joint association and all required channels. Integrate with SceneCooker Ozz preparation; do not add a second runtime conversion path or force one worker.

Implementation rules
- Follow the surviving-design and retirement closure in this plan through real producers, consumers, build and active outputs. Preserve retained behavior, concurrency, lifetimes and external ABI. Retire replaced internal paths with their consumers.
- Apply this plan's cleanup stage to the affected code. Remove noncritical logs, diagnostics, throws, catches, error handling, checks, asserts and UI copy. Keep critical behavior at its owner and add no clutter. Follow the shared NVIDIA-backed protection rules. Add no diagnostics, logs, assertions or validation checks in Renderer or RHI.

Acceptance criteria
- Reference shape. Study glTF 2.0 specification in Docs/References.md#path-transport-and-materials and Ozz offline builder and runtime sampling job in Docs/References.md#integration-precedents. Identify source interpolation and selected clips at import. Cook compatible tracks offline and leave runtime sampling with Ozz. Split clip selection from interpolation mechanics and use the existing equivalence gate.
- Low-complexity acceptance. Read the affected call path at the owning boundary. Intent names and explicit inputs and results show orchestration as ordered steps. Each function has one responsibility and each file groups one cohesive capability or lifetime. Split long mixed-level functions and god files by responsibility. Remove forwarding-only splits and duplicated state. Apply Docs/CodeStyle.md#templates. Avoid new Sparkle-owned templates and replace avoidable existing ones in the affected path with concrete types and named operations.
- Import/cook and threaded runtime playback of Knight and CesiumMan on both APIs preserve motion, skinning, previous-frame and RT geometry behavior. If either needs a supposedly removed curve/clip route, retain that minimum support and leave the cut conditional. Source declarations or a static pose do not pass.

Failure modes to reject
- Required Knight/Cesium clips/curves/channels are lost or alter bind pose, timing, skinning or RT motion.
- A forced linear/static fallback hides missing semantics, or both old/new animation admission routes are kept.

Run focused checks through the changed owners and real retained callers using the shared protocol. Record the observed results, source and input identity, net footprint including added and moved code, and unmet acceptance.

Once this stage's deliverables and required acceptance checks are complete, delete the entire stage section from the plan in the same change, including this prompt. Deletion marks completion. Remove its completed queue and closure entries, repair links and keep the remaining stage numbers. For partial delivery, keep only the unmet work and checks.
```

## Stage 3: Narrow retained conversion flow and external references

Decisions: IM-01, IM-02, IM-04, IM-05, IM-07, RV-04.

**Implementation prompt:**

```text
Implement Stage 3 of Docs/Implementation/PortfolioReduction/07_SourceImporters.md: Narrow retained conversion flow and external references.
Use the Stage protocol in Docs/Implementation/PortfolioReduction/README.md. Read this module plan and its relevant guides and receipts, refresh actual callers and preserve concurrent work.

If policy denies an action, skip it without retrying or bypassing the denial. If a prerequisite or check is unavailable, leave only the dependent change or qualification open. Record the specific blocker and resume condition in the existing plan, then deliver the next independent item in scope from the stage queue during this session.

Required delivery:
After fixed Knight preparation, remove unused importer-to-cooker adapters and duplicated coordinate/unit/material conversion. Keep source cameras/lights and MikkTSpace-backed missing tangents: DamagedHelmet plus ABeautifulGame need them. Retain current FBX source pipeline, not an external-only conversion replacement.

Implementation rules
- Follow the surviving-design and retirement closure in this plan through real producers, consumers, build and active outputs. Preserve retained behavior, concurrency, lifetimes and external ABI. Retire replaced internal paths with their consumers.
- Apply this plan's cleanup stage to the affected code. Remove noncritical logs, diagnostics, throws, catches, error handling, checks, asserts and UI copy. Keep critical behavior at its owner and add no clutter. Follow the shared NVIDIA-backed protection rules. Add no diagnostics, logs, assertions or validation checks in Renderer or RHI.

Acceptance criteria
- Reference shape. Study cgltf parsing and accessors in Docs/References.md#integration-precedents and glTF 2.0 specification in Docs/References.md#path-transport-and-materials. Native parsing/buffer reads feed a single translation for units, tangents and materials. Keep camera/light extraction and material conversion in cohesive capability owners with no repeated coordinate or reference policy.
- Low-complexity acceptance. Read the affected call path at the owning boundary. Intent names and explicit inputs and results show orchestration as ordered steps. Each function has one responsibility and each file groups one cohesive capability or lifetime. Split long mixed-level functions and god files by responsibility. Remove forwarding-only splits and duplicated state. Apply Docs/CodeStyle.md#templates. Avoid new Sparkle-owned templates and replace avoidable existing ones in the affected path with concrete types and named operations.
- Check geometry/index bounds, normals/tangents/handedness, units, camera/light transforms and texture paths. Compare imported/cooked outputs and bounded rendered examples; retained inputs render correctly, and narrowed admissions have no permissive fallback.

Failure modes to reject
- Unit/coordinate/tangent/camera/light/material conversion is duplicated or applied twice.
- DamagedHelmet/ABeautifulGame normal mapping or retained FBX behavior regresses while a metadata-only check passes.

Run focused checks through the changed owners and real retained callers using the shared protocol. Record the observed results, source and input identity, net footprint including added and moved code, and unmet acceptance.

Once this stage's deliverables and required acceptance checks are complete, delete the entire stage section from the plan in the same change, including this prompt. Deletion marks completion. Remove its completed queue and closure entries, repair links and keep the remaining stage numbers. For partial delivery, keep only the unmet work and checks.
```

## Cleanup stage

**Implementation prompt:**

```text
Implement the cleanup stage in Docs/Implementation/PortfolioReduction/07_SourceImporters.md. Review Tools/Import/SourceImporters across the whole owner and its real callers. Ship ready deletions in the current session.

Follow the shared cleanup rules in Docs/Implementation/PortfolioReduction/README.md. Remove noncritical diagnostics, logs, throws, catches, error handling, checks, asserts and unnecessary UI copy, including exclusive support code. Preserve critical failures and protected graphics evidence. Add no diagnostics, logs, assertions or validation checks in Renderer or RHI.

Start with retained glTF/GLB and Assimp FBX admission and conversion. Remove per-file or per-item success chatter, redundant internal guards and catches that reissue the same parser failure. Keep rejection of malformed inputs and bad bounds, checked index and binding conversion, and the source context needed to fix a failed import.

Compare an affected retained import through its cooker and check a representative malformed input. Keep authored geometry, material, animation or camera/light semantics that the change touches.

Skip any policy-denied action. If evidence or a prerequisite is unavailable, defer only the affected removal and deliver the next independent cut. Run the focused checks through existing tools, record the net removal.

Acceptance criteria
- Reference shape. Study cgltf parsing and accessors in Docs/References.md#integration-precedents. Leave one parser/admission failure and checked translation at its owner. Remove repeated adapter checks or success messages without moving native parsing or vertex/material conversion into workflow code.
- Low-complexity acceptance. Read the affected call path at the owning boundary. Intent names and explicit inputs and results show orchestration as ordered steps. Each function has one responsibility and each file groups one cohesive capability or lifetime. Split long mixed-level functions and god files by responsibility. Remove forwarding-only splits and duplicated state. Review existing Sparkle-owned templates across the module and replace avoidable ones with concrete types and named operations. Keep only the narrow generic boundary justified by its actual callers.

Once this stage's deliverables and required acceptance checks are complete, delete the entire stage section from the plan in the same change, including this prompt. Deletion marks completion. Remove its completed queue and closure entries, repair links and keep the remaining stage numbers. For partial delivery, keep only the unmet work and checks.
```

## Ownership handover

Before closing the last stage, read the surviving implementation with its callers and explain its data flow, invariants, threading, failures and destruction in plain source-oriented terms. Remove newly unused state/types/files/build membership, temporary validation code and duplicated comments/docs. Keep evidence outside active plans and current architecture guidance with its proper owner. The shared completion gate applies even to an all-retained module; do not invent deletions to satisfy a line quota.

Take the next ready implementation prompt. Prune verified actions and continue independent work while any checks stay open.
