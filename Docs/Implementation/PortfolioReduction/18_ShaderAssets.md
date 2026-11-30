# Shader assets and rendering data: staged reduction plan

[Execution order and shared delivery rules](README.md) | [Closed scope record](../PortfolioScopeDecisions.md) | [Engineering](../../Engineering.md)

Status: planned, source inspected on 25 November 2026 at `039d7b802` with the current documentation working tree. No stage is delivered by writing this plan. The [shared stage protocol](README.md#stage-protocol) applies without duplication here; remove each verified stage in the delivery change.

**Execution order: 18 of 21 (first focused visit).** Start: Stages 0-1 in Wave 7 after Renderer, ShaderCompiler and RHI. Resume / dependency: Participate in earlier shader ABI cuts; this is the final retained-contract closure. Use the [stage queue](README.md#suggested-execution-order) for ready work. Dominant owners can change this module earlier as part of an owned change.

## Outcome and ownership

Retain the selected shader/math/data capabilities with clear consumer ownership; consume system removals without creating duplicate shader routes.

**Retain:** Inline queries and RT pipelines used by the frame, shader parameter/layout contracts, wireframe/instance views, retained material/subsurface math and built-in environment images selected by SH-03. No independent shader-asset purge is approved.

**Target flow:** Owned shader registrations and shared typed layouts -> compiler contracts -> cooked code/reflection -> matching Renderer/RHI consumers.

Dominant execution owner for: SH-01, SH-02, SH-03. Cross-module deletion/refactoring is authorized for this owner's complete system; keep touched module dependency/lifetime rules.

## Adapt the surviving design

- **Reflect the surviving pass set:** when a dominant owner removes Reference, PTLAS, morph or display/lens code, update matching registrations, typed layouts, includes and binding/reflection consumers together. Delete fields and permutations proven exclusive to the removed system; do not keep padding/aliases for an obsolete internal contract.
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

## Stage 0: freeze the actual responsibility and smaller target

Trace source files to registrations, parameter layouts, generated/cooked outputs and retained runtime consumers. Note only one sky EXR is in the current default cook; preserve the agreed capability without claiming all four images are wired. Reference and morph deletions are owned by Renderer/GameFramework, not a second local task.

Start at these current sources (entry/retirement seeds, not a blind delete list):

- [Engine/Assets/Shaders](../../../Engine/Assets/Shaders)
- [Engine/Assets/Textures/Sky](../../../Engine/Assets/Textures/Sky)
- [Engine/Renderer/Private/Passes/GBuffer/RayTracing/RayTracingGBufferShaderRegistrations.cpp](../../../Engine/Renderer/Private/Passes/GBuffer/RayTracing/RayTracingGBufferShaderRegistrations.cpp)

**Implementation prompt:**

```text
Prepare Stage 0 of Docs/Implementation/PortfolioReduction/18_ShaderAssets.md: freeze the actual responsibility and smaller target.
Use the Stage protocol in Docs/Implementation/PortfolioReduction/README.md. Read this module plan and its relevant guides and receipts, refresh actual callers and preserve concurrent work.

If policy denies an action, skip it without retrying or bypassing the denial. If a prerequisite or check is unavailable, leave only the dependent change or qualification open. Record the specific blocker and resume condition in the existing plan, then deliver the next independent item in scope from the stage queue during this session.

Apply this plan's cleanup stage to the affected code. Remove noncritical logs, diagnostics, throws, catches, error handling, checks, asserts and UI copy. Keep critical behavior at its owner and add no clutter. Follow the shared NVIDIA-backed protection rules. Add no diagnostics, logs, assertions or validation checks in Renderer or RHI.

Acceptance criteria
- Reference shape. Study Epic Render Dependency Graph in Docs/References.md#code-style and Slang session and reflection APIs in Docs/References.md#integration-precedents. Map typed parameter blocks and native target outputs to the specific retained pass and compiler reflection owner. Identify which exclusive variant/include/field can disappear together.
- Low-complexity acceptance. The proposed call path reads as intent-named steps with explicit inputs and results. Give each function one purpose and group mechanics by capability or lifetime. Reject long mixed-level functions, god files and forwarding-only splits in the proposed design. Plan concrete types and named operations under Docs/CodeStyle.md#templates. Trace existing templates to the callers that still need them and identify ones the change can remove.
- Trace the actual source, producer/consumer and lifetime chain. Identify the affected APIs, state, targets and outputs. List what is retired, who still consumes retained pieces and what remains unresolved.
- Specify the smaller survivor contract and footprint budget. Identify the existing owner checks and error reporting to reuse.
- Fix the relevant success, failure and lifetime checks and any comparison bounds needed to judge the candidate. Preserve the recorded concurrency and lifetime contracts.

Failure modes to reject
- Historical ShaderAssets paths, footprint counts or old receipts are treated as current without tracing actual callers/build inputs.

Start the first ready production change in the same session once its callers, required inputs and invariants are understood. Keep only the plan details or evidence needed for decisions that still depend on them.

Once this stage's deliverables and required acceptance checks are complete, delete the entire stage section from the plan in the same change, including this prompt. Deletion marks completion. Remove its completed queue and closure entries, repair links and keep the remaining stage numbers. For partial delivery, keep only the unmet work and checks.
```

## Stage 1: Reconcile retained shader/data contracts after owned system cuts

Decisions: SH-01, SH-02, SH-03.

**Implementation prompt:**

```text
Implement Stage 1 of Docs/Implementation/PortfolioReduction/18_ShaderAssets.md: Reconcile retained shader/data contracts after owned system cuts.
Use the Stage protocol in Docs/Implementation/PortfolioReduction/README.md. Read this module plan and its relevant guides and receipts, refresh actual callers and preserve concurrent work.

If policy denies an action, skip it without retrying or bypassing the denial. If a prerequisite or check is unavailable, leave only the dependent change or qualification open. Record the specific blocker and resume condition in the existing plan, then deliver the next independent item in scope from the stage queue during this session.

Required delivery:
Consume Renderer Reference/PTLAS/presentation and GameFramework morph removals; eliminate only their exclusive includes/fields/registrations and regenerate code/layout products. Keep HLSL/Slang/DXIL/SPIR-V paths and useful shared functions with one authority. Remove orphan forwarding math only after actual last-consumer proof, not because a scene was removed.

Implementation rules
- Follow the surviving-design and retirement closure in this plan through real producers, consumers, build and active outputs. Preserve retained behavior, concurrency, lifetimes and external ABI. Retire replaced internal paths with their consumers.
- Apply this plan's cleanup stage to the affected code. Remove noncritical logs, diagnostics, throws, catches, error handling, checks, asserts and UI copy. Keep critical behavior at its owner and add no clutter. Follow the shared NVIDIA-backed protection rules. Add no diagnostics, logs, assertions or validation checks in Renderer or RHI.

Acceptance criteria
- Reference shape. Study Epic Render Dependency Graph in Docs/References.md#code-style and Slang session and reflection APIs in Docs/References.md#integration-precedents. One typed pass contract matches its reflected shader layout on both targets. Remove unused fields/permutations at that boundary, keep shared math with its owning algorithm and keep compilation outside shader-authored code.
- Low-complexity acceptance. Read the affected call path at the owning boundary. Intent names and explicit inputs and results show orchestration as ordered steps. Each function has one responsibility and each file groups one cohesive capability or lifetime. Split long mixed-level functions and god files by responsibility. Remove forwarding-only splits and duplicated state. Apply Docs/CodeStyle.md#templates. Avoid new Sparkle-owned templates and replace avoidable existing ones in the affected path with concrete types and named operations.
- Both shader targets compile with ABI/reflection checks and retained debug correlation. Raster/ray GBuffer and material/instance/debug views render correctly. Report zero independent deletion allowance here; cross-module shader savings belong to their system owners.

Failure modes to reject
- A source file is removed by its name rather than its surviving registrations/consumers.
- Shared layout/math or a retained tracing/debug/material/sky capability is lost, or stale cooked shaders mask a missing registration.

Run focused checks through the changed owners and real retained callers using the shared protocol. Record the observed results, source and input identity, net footprint including added and moved code, and unmet acceptance.

Once this stage's deliverables and required acceptance checks are complete, delete the entire stage section from the plan in the same change, including this prompt. Deletion marks completion. Remove its completed queue and closure entries, repair links and keep the remaining stage numbers. For partial delivery, keep only the unmet work and checks.
```

## Cleanup stage

**Implementation prompt:**

```text
Implement the cleanup stage in Docs/Implementation/PortfolioReduction/18_ShaderAssets.md. Review Engine/Assets shaders and retained built-in rendering data across the whole owner and its real callers. Ship ready deletions in the current session.

Follow the shared cleanup rules in Docs/Implementation/PortfolioReduction/README.md. Remove noncritical diagnostics, logs, throws, catches, error handling, checks, asserts and unnecessary UI copy, including exclusive support code. Preserve critical failures and protected graphics evidence. Add no diagnostics, logs, assertions or validation checks in Renderer or RHI.

Start with retired shader debug output, debug-only permutations with no live consumer and plumbing for unused report data. Apply the Renderer and RHI evidence rules to any output they consume. Keep mathematical guards, binding/layout checks, supported signal views and existing debug/source identity used by both native targets.

Build the affected DXIL and SPIR-V targets. Use their real rendering or capture consumers to check a changed signal, layout or diagnostic output.

Skip any policy-denied action. If evidence or a prerequisite is unavailable, defer only the affected removal and deliver the next independent cut. Run the focused checks through existing tools, record the net removal.

Acceptance criteria
- Reference shape. Study Epic Render Dependency Graph in Docs/References.md#code-style and Falcor pass profiling in Docs/References.md#tools-and-apis. Keep signal/debug data tied to a real pass consumer. Delete unused debug-only format/variant forwarding while preserving typed binding and numeric invariants. Each shader function performs one named mathematical or data operation.
- Low-complexity acceptance. Read the affected call path at the owning boundary. Intent names and explicit inputs and results show orchestration as ordered steps. Each function has one responsibility and each file groups one cohesive capability or lifetime. Split long mixed-level functions and god files by responsibility. Remove forwarding-only splits and duplicated state. Review existing Sparkle-owned templates across the module and replace avoidable ones with concrete types and named operations. Keep only the narrow generic boundary justified by its actual callers.

Once this stage's deliverables and required acceptance checks are complete, delete the entire stage section from the plan in the same change, including this prompt. Deletion marks completion. Remove its completed queue and closure entries, repair links and keep the remaining stage numbers. For partial delivery, keep only the unmet work and checks.
```

## Ownership handover

Before closing the last stage, read the surviving implementation with its callers and explain its data flow, invariants, threading, failures and destruction in plain source-oriented terms. Remove newly unused state/types/files/build membership, temporary validation code and duplicated comments/docs. Keep evidence outside active plans and current architecture guidance with its proper owner. The shared completion gate applies even to an all-retained module; do not invent deletions to satisfy a line quota.

Take the next ready implementation prompt. Prune verified actions and continue independent work while any checks stay open.
