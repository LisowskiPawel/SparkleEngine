# Shader assets and rendering data: staged reduction plan

[Execution order and shared delivery rules](README.md) | [Closed scope record](../PortfolioScopeDecisions.md) | [Engineering](../../Engineering.md)

Status: active. Follow the [shared stage protocol](README.md#stage-protocol).

**Execution order: 18 of 21 (first focused visit).** Start: Stage 1 in Wave 7 after Renderer, ShaderCompiler and RHI. Resume / dependency: Participate in earlier shader ABI cuts; this is the final retained-contract closure. Use the [stage queue](README.md#suggested-execution-order) for ready work. Dominant owners can change this module earlier as part of an owned change.

[Design and baseline record](../../../build/validation/shader-assets-stage0-20261128/REPORT.md)

## Outcome and ownership

Retain the selected shader/math/data capabilities with clear consumer ownership; consume system removals without creating duplicate shader routes.

**Retain:** Inline queries and RT pipelines used by the frame, shader parameter/layout contracts, wireframe/instance views, retained material/subsurface math and built-in environment images selected by SH-03. No independent shader-asset purge is approved.

**Target flow:** Owned shader registrations and shared typed layouts -> compiler contracts -> cooked code/reflection -> matching Renderer/RHI consumers.

Dominant execution owner for: SH-01, SH-02, SH-03. Cross-module deletion/refactoring is authorized for this owner's complete system; keep touched module dependency/lifetime rules.

## Adapt the surviving design

- **Reflect the surviving pass set:** when a dominant owner removes Reference, PTLAS or display/lens code, update matching registrations, typed layouts, includes and binding/reflection consumers together. Delete fields and permutations proven exclusive to the removed system; do not keep padding/aliases for an obsolete internal contract.
- **Retain shader ownership:** keep each remaining pass and its algorithm/math recognizable, shared material/subsurface semantics coherent and both query/pipeline paths available. No independent shader-asset purge is authorized; shared data with retained users stays. Do not combine unrelated shaders or registration/binding groups merely to reduce file count.

**Structural acceptance:** reconcile the retained registration -> compiled ABI -> Renderer/RHI consumer inventory for both targets, with actual layout and native output checks where affected. A dead binding kept for old code, or lost retained debug/instance/material views, fails.

**References used in the stages.** [Code organization examples](../../References.md#code-style), [Integration precedents](../../References.md#integration-precedents), [Native tools and APIs](../../References.md#tools-and-apis). Each prompt identifies the counterpart and the local source shape to accept.

Apply the [shared before/after design gate](README.md#reshape-the-surviving-design) within the existing owning stages; these requirements do not authorize additional feature cuts.

## Footprint and reduction obligation

Containing module baseline: **no independent authored-code baseline in this selection; shader/data/docs are separate**. Assigned cross-module whole-file retirement candidates: **0 files / 0 lines**; assigned shared spans: **0 lines in 0 files**. These are unique allocations from the [ledger](README.md#footprint-and-size-targets), not a guaranteed net diff. Required replacements/callers, moved code and new retained behavior are accounted there. Data-only changes do not count as native code savings.

## Retirement participation

No independent system retirement is approved in this owner. Follow the shared last-consumer procedure when a delegated system removes local fields/adapters: delete newly orphaned helpers, exports, source/deployment membership and derived state only after proving there is no retained consumer. Credit the system owner once; retain this module's selected functionality.

## Retained shared shader naming contracts

Keep physical units and CPU/shader names explicit: illuminance/intensity/luminance, radians, `DeltaTimeSeconds`, `FovY/NearZ/FarZ`, `WorldMatrix/PreviousWorldMatrix/WorldInverseTranspose`, directional temporal matrices, `CurrentJitterNdc/PreviousJitterNdc`, `ViewportSizeInv`, `JointMatrix/Skinning/SkinInfluence`, `GpuSceneSlot`. A GPU slot is not identity. Rename mirrors together and check layout and target compilation.

## Stage 1: Reconcile retained shader/data contracts after owned system cuts

Decisions: SH-01, SH-02, SH-03.

Finish after [Renderer Stage 1](01_Renderer.md#stage-1-delete-the-independent-reference-renderer-as-one-system) adopts the qualified cut. Its live Reference registrations still consume the exclusive shader sources, bindings and sampling helpers. Rerun the last-consumer walk when those registrations retire, including shared layout fields and writes. Keep any shared math with a surviving caller.

The isolated retirement candidate has verified shader products and native smoke coverage. Renderer image and cost qualification still gate adoption. Displayed-frame timing requires a Windows session that can start a PresentMon trace. [Candidate and checks](../../../build/validation/portfolio-reduction/shaderassets-closeout/REPORT.md)

Regenerate both target products from the adopted runtime and cook registration set. Verify typed layout, native reflection and debug correlation, and reject requests for the retired shader IDs. Exercise raster and ray GBuffer, retained material, instance and debug views, and sky on D3D12 and Vulkan with those products. Apply the typed parameter and target reflection precedents in [References](../../References.md). Charge shader savings to the owning cuts.

## Ownership handover

Before closing the last stage, read the surviving implementation with its callers and explain its data flow, invariants, threading, failures and destruction in plain source-oriented terms. Remove newly unused state/types/files/build membership, temporary validation code and duplicated comments/docs. Keep evidence outside active plans and current architecture guidance with its proper owner. The shared completion gate applies even to an all-retained module; do not invent deletions to satisfy a line quota.

Take the next ready implementation prompt. Prune verified actions and continue independent work while any checks stay open.
