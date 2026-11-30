# RHI: staged reduction plan

[Execution order and shared delivery rules](README.md) | [Closed scope record](../PortfolioScopeDecisions.md) | [Engineering](../../Engineering.md)

Status: planned, source inspected on 25 November 2026 at `039d7b802` with the current documentation working tree. No stage is delivered by writing this plan. The [shared stage protocol](README.md#stage-protocol) applies without duplication here; remove each verified stage in the delivery change.

**Execution order: 06 of 21 (first focused visit).** Start: Stages 0-2 in Wave 2. Resume / dependency: Stage 3 in Wave 7 after final renderer and selected build changes. Use the [stage queue](README.md#suggested-execution-order) for ready work. Dominant owners can change this module earlier as part of an owned change.

## Outcome and ownership

Remove PTLAS and its exclusive vendor surface completely, retaining an explicit two-backend, multiqueue, parallel-recording RHI.

**Retain:** D3D12 and Vulkan, standard BLAS/TLAS/refit, per-worker command pools/allocators and contexts, queue submission/synchronization/retirement, shader targets, RenderDoc/PIX, DRED/Aftermath/Vulkan breadcrumbs and marker lifetime.

**Target flow:** Immutable pass inputs -> per-worker native recording contexts -> queue-owned submission/dependencies -> fences -> resource/descriptor/allocator retirement. RHI does not depend on Renderer.

Dominant execution owner for: RH-01, RH-02, RH-03, RH-04, RH-05, RH-06, RH-07, RH-08, RH-09, TP-05. Cross-module deletion/refactoring is authorized for this owner's complete system; keep touched module dependency/lifetime rules.

## Adapt the surviving design

- **Standard acceleration structures:** after PTLAS retirement, reshape public descriptors, capability records, update/build requests and both backend translations around retained BLAS/TLAS/refit. Remove provider tags, partition data and fallback dispatch used only by PTLAS; update Renderer callers directly. Shader-target enumeration and both graphics APIs are intentional surviving alternatives.
- **Native ownership stays visible:** after the exclusive NVAPI route is gone, connect each retained SDK at its actual consumer. Keep per-worker recording contexts, queue-specific submission, explicit dependencies and fence retirement. Trim only synchronization/state with no retained lifetime; semantic breadcrumbs and native fault completion are retained consumers.

**Structural acceptance:** follow static and skinned TLAS build/refit through each API, including concurrent recording, cross-queue use and delayed retirement; show the reduced neutral/backend API and SDK closure. Reject an empty generic provider layer, a global recording lock or removal of shared Aftermath/Streamline inputs.

**References used in the stages.** [Native tools and APIs](../../References.md#tools-and-apis), [Integration precedents](../../References.md#integration-precedents). Each prompt identifies the counterpart and the local source shape to accept.

Apply the [shared before/after design gate](README.md#reshape-the-surviving-design) within the existing owning stages; these requirements do not authorize additional feature cuts.

## Footprint and reduction obligation

Containing module baseline: **372 files / 37,814 physical code/script lines**. Assigned cross-module whole-file retirement candidates: **26 files / 2,332 lines**; assigned shared spans: **0 lines in 0 files**. These are unique allocations from the [ledger](README.md#footprint-and-size-targets), not a guaranteed net diff. Required replacements/callers, moved code and new retained behavior are accounted there. Data-only changes do not count as native code savings.

Measured containing scopes that need a smaller replacement (overlapping; **not deletable totals**):

| Decision | Existing shared/replacement scope |
| --- | --- |
| RH-03 | 2 files / 264 lines |

## Named retirement closure

These are source-audit seeds for the owning stages, including indirect code/build/data paths. Follow the shared last-consumer fixed-point procedure; names alone are not a blind delete list. Refresh actual callers before editing. Remove a closure row only when its owning stage is verified complete; split a partially delivered row rather than retain a completed diary. Full third-party runtime/build removals require their own last-consumer proof.

| Decision / owning stage | Direct system and secondary retirement to close | Protected surviving consumers / boundary |
| --- | --- | --- |
| RH-03; stage 1 | PTLAS services/contracts/packing and renderer strategies. Close RHI descriptors/limits/feature capability, D3D12/Vulkan calls/extension negotiation/function pointers, Renderer partition state/build strategies, Editor/settings/CVar persistence and shader/cook/build providers. Delete exclusive helpers after this chain is gone. | Standard BLAS/TLAS/refit and their shared geometry/scratch/sync rules; retained Vulkan/D3D12 functions, multiple queues and per-worker contexts. |
| TP-05; stage 2 | PTLAS-exclusive native NVAPI integration. Trace ThirdParty/nvidia-nvapi/Dependency.cmake, SparkleNVAPI imported target, SPARKLE_RHI_D3D12_NVAPI_* options, FetchDependencies, SourceDependencyFacts/SourceDependencyState, identity headers/libs, deployment/source-package metadata/notices and provider initialization/shutdown. | Aftermath, Streamline/DLSS, PIX/RenderDoc and standard DXR remain; retire SDK only when all real consumers are gone. |

## Retained neutral and native vocabulary

Neutral APIs use `RenderPipeline`, `GraphicsPipelineDesc/ComputePipelineDesc`, `Create*Pipeline`, `SetPipeline`, `renderTarget(s)` and `depthStencil`; PSO/RTV/DSV stay native. Use `GpuMesh/GpuMeshCache` and `commandContext`, not `GPU*/cmd`. `WorkspaceRoot` includes extracted products; `RepositoryRoot` refers to source/provenance.

## Stage 0: freeze the actual responsibility and smaller target

Trace every Ptlas descriptor/service/packer/provider through Renderer strategy, Editor settings and shader/build capabilities. Prove whether D3D12NvapiRayTracingProvider and acquired headers have any non-PTLAS consumer. List shared TLAS/BLAS descriptor/update helpers and native marker/context owners that must survive. Capture standard AS counts and skinned refit behavior.

Start at these current sources (entry/retirement seeds, not a blind delete list):

- [Engine/RHI/Public/RayTracing/RhiPtlasService.h](../../../Engine/RHI/Public/RayTracing/RhiPtlasService.h)
- [Engine/RHI/Private/D3D12/RayTracing/D3D12NvapiRayTracingProvider.cpp](../../../Engine/RHI/Private/D3D12/RayTracing/D3D12NvapiRayTracingProvider.cpp)
- [Engine/Renderer/Private/RayTracing/Acceleration](../../../Engine/Renderer/Private/RayTracing/Acceleration)
- [Engine/Editor/Private/Settings/Rendering/RenderingPtlasSettingsSection.cpp](../../../Engine/Editor/Private/Settings/Rendering/RenderingPtlasSettingsSection.cpp)

**Implementation prompt:**

```text
Prepare Stage 0 of Docs/Implementation/PortfolioReduction/06_RHI.md: freeze the actual responsibility and smaller target.
Use the Stage protocol in Docs/Implementation/PortfolioReduction/README.md. Read this module plan and its relevant guides and receipts, refresh actual callers and preserve concurrent work.

If policy denies an action, skip it without retrying or bypassing the denial. If a prerequisite or check is unavailable, leave only the dependent change or qualification open. Record the specific blocker and resume condition in the existing plan, then deliver the next independent item in scope from the stage queue during this session.

Apply this plan's cleanup stage to the affected code. Remove noncritical logs, diagnostics, throws, catches, error handling, checks, asserts and UI copy. Keep critical behavior at its owner and add no clutter. Follow the shared NVIDIA-backed protection rules. Add no diagnostics, logs, assertions or validation checks in Renderer or RHI.

Acceptance criteria
- Reference shape. Study NVRHI Programming Guide in Docs/References.md#tools-and-apis and Donut dependency composition and NVRHI build in Docs/References.md#integration-precedents. Sketch backend device, queue/command recording and retirement ownership plus SDK linkage. Identify where native failures and captures emerge while keeping setup and execution at separate abstraction levels.
- Low-complexity acceptance. The proposed call path reads as intent-named steps with explicit inputs and results. Give each function one purpose and group mechanics by capability or lifetime. Reject long mixed-level functions, god files and forwarding-only splits in the proposed design. Plan concrete types and named operations under Docs/CodeStyle.md#templates. Trace existing templates to the callers that still need them and identify ones the change can remove.
- Trace the actual source, producer/consumer and lifetime chain. Identify the affected APIs, state, targets and outputs. List what is retired, who still consumes retained pieces and what remains unresolved.
- Specify the smaller survivor contract and footprint budget. Identify the existing owner checks and error reporting to reuse.
- Fix the relevant success, failure and lifetime checks and any comparison bounds needed to judge the candidate. Preserve the recorded concurrency and lifetime contracts.

Failure modes to reject
- Historical RHI paths, footprint counts or old receipts are treated as current without tracing actual callers/build inputs.

Start the first ready production change in the same session once its callers, required inputs and invariants are understood. Keep only the plan details or evidence needed for decisions that still depend on them.

Once this stage's deliverables and required acceptance checks are complete, delete the entire stage section from the plan in the same change, including this prompt. Deletion marks completion. Remove its completed queue and closure entries, repair links and keep the remaining stage numbers. For partial delivery, keep only the unmet work and checks.
```

## Stage 1: Remove PTLAS vertical integration and its settings

Decisions: RH-03.

**Implementation prompt:**

```text
Implement Stage 1 of Docs/Implementation/PortfolioReduction/06_RHI.md: Remove PTLAS vertical integration and its settings.
Use the Stage protocol in Docs/Implementation/PortfolioReduction/README.md. Read this module plan and its relevant guides and receipts, refresh actual callers and preserve concurrent work.

If policy denies an action, skip it without retrying or bypassing the denial. If a prerequisite or check is unavailable, leave only the dependent change or qualification open. Record the specific blocker and resume condition in the existing plan, then deliver the next independent item in scope from the stage queue during this session.

Required delivery:
Delete PTLAS contracts, operation layout/packing, D3D12/Vulkan services, renderer partition/strategy/build state, capability/settings/UI controls and shader-side exclusive flags. Make standard AS behavior direct; remove alternate provider selection instead of keeping disabled stubs. Retain BLAS/TLAS builds/refits, barriers, multiqueue scheduling and concurrent native recording.

Implementation rules
- Follow the surviving-design and retirement closure in this plan through real producers, consumers, build and active outputs. Preserve retained behavior, concurrency, lifetimes and external ABI. Retire replaced internal paths with their consumers.
- Apply this plan's cleanup stage to the affected code. Remove noncritical logs, diagnostics, throws, catches, error handling, checks, asserts and UI copy. Keep critical behavior at its owner and add no clutter. Follow the shared NVIDIA-backed protection rules. Add no diagnostics, logs, assertions or validation checks in Renderer or RHI.

Acceptance criteria
- Reference shape. Study DXR specification and Vulkan synchronization alongside NVRHI Programming Guide in Docs/References.md#tools-and-apis. Trace standard BLAS/TLAS build/refit through the existing native backend. Keep the queue/barrier and scratch lifetime owners narrow. The remaining call has neither PTLAS selection nor a replacement provider wrapper.
- Low-complexity acceptance. Read the affected call path at the owning boundary. Intent names and explicit inputs and results show orchestration as ordered steps. Each function has one responsibility and each file groups one cohesive capability or lifetime. Split long mixed-level functions and god files by responsibility. Remove forwarding-only splits and duplicated state. Apply Docs/CodeStyle.md#templates. Avoid new Sparkle-owned templates and replace avoidable existing ones in the affected path with concrete types and named operations.
- No PTLAS admission/settings/commands/build membership remains. Standard static and skinned scenes load/render with both APIs and validation; parallel command contexts remain independent. Delayed GPU completion cannot reuse AS scratch/resources early. No backend-wide serialization or unconditional queue idle is introduced.

Failure modes to reject
- PTLAS calls/settings/provider selection survive as disabled branches or an old cooked/shader capability.
- Standard BLAS/TLAS/refit, per-worker command contexts, queue synchronization or scratch retirement is damaged.

Run focused checks through the changed owners and real retained callers using the shared protocol. Record the observed results, source and input identity, net footprint including added and moved code, and unmet acceptance.

Once this stage's deliverables and required acceptance checks are complete, delete the entire stage section from the plan in the same change, including this prompt. Deletion marks completion. Remove its completed queue and closure entries, repair links and keep the remaining stage numbers. For partial delivery, keep only the unmet work and checks.
```

## Stage 2: Close the native NVAPI dependency chain

Decisions: TP-05.

**Implementation prompt:**

```text
Implement Stage 2 of Docs/Implementation/PortfolioReduction/06_RHI.md: Close the native NVAPI dependency chain.
Use the Stage protocol in Docs/Implementation/PortfolioReduction/README.md. Read this module plan and its relevant guides and receipts, refresh actual callers and preserve concurrent work.

If policy denies an action, skip it without retrying or bypassing the denial. If a prerequisite or check is unavailable, leave only the dependent change or qualification open. Record the specific blocker and resume condition in the existing plan, then deliver the next independent item in scope from the stage queue during this session.

Required delivery:
When the last-consumer trace from stage 1 closes, remove the PTLAS-only native provider, SparkleNVAPI target, SPARKLE_RHI_D3D12_NVAPI_* options, dependency-fact/generated-header/catalog entries and NVAPI recipe/acquisition/cache identity/build inputs/notices that are no longer consumed. ThirdParty owns retained-library patch qualification, not this provider retirement. Keep Streamline/DLSS, Aftermath/DRED and generic NVIDIA debugger launch separate.

Implementation rules
- Follow the surviving-design and retirement closure in this plan through real producers, consumers, build and active outputs. Preserve retained behavior, concurrency, lifetimes and external ABI. Retire replaced internal paths with their consumers.
- Apply this plan's cleanup stage to the affected code. Remove noncritical logs, diagnostics, throws, catches, error handling, checks, asserts and UI copy. Keep critical behavior at its owner and add no clutter. Follow the shared NVIDIA-backed protection rules. Add no diagnostics, logs, assertions or validation checks in Renderer or RHI.

Acceptance criteria
- Reference shape. Study Donut dependency composition and NVRHI build in Docs/References.md#integration-precedents. Follow the PTLAS-only dependency from actual link and SDK consumers through acquisition and staging. The backend target declares its remaining SDKs directly and the retained provider/crash composition needs no renamed NVAPI layer.
- Low-complexity acceptance. Read the affected call path at the owning boundary. Intent names and explicit inputs and results show orchestration as ordered steps. Each function has one responsibility and each file groups one cohesive capability or lifetime. Split long mixed-level functions and god files by responsibility. Remove forwarding-only splits and duplicated state. Apply Docs/CodeStyle.md#templates. Avoid new Sparkle-owned templates and replace avoidable existing ones in the affected path with concrete types and named operations.
- Clean configure and both API targets do not require removed NVAPI/PTLAS inputs; final runtime dependency inventory excludes the retired provider. Existing source caches are not recursively purged as part of this source cut. Native GPU-crash symbols/markers remain usable with the new binary identity.

Failure modes to reject
- NVAPI is removed before its actual last consumer, or acquisition/build/notices still expect it.
- The cut accidentally removes Aftermath, Streamline/DLSS, standard DXR or generic NVIDIA tool launch.

Run focused checks through the changed owners and real retained callers using the shared protocol. Record the observed results, source and input identity, net footprint including added and moved code, and unmet acceptance.

Once this stage's deliverables and required acceptance checks are complete, delete the entire stage section from the plan in the same change, including this prompt. Deletion marks completion. Remove its completed queue and closure entries, repair links and keep the remaining stage numbers. For partial delivery, keep only the unmet work and checks.
```

## Stage 3: Review the retained thread and queue boundary after cuts

Decisions: RH-01, RH-02, RH-04, RH-05, RH-06, RH-07, RH-08, RH-09.

**Implementation prompt:**

```text
Implement Stage 3 of Docs/Implementation/PortfolioReduction/06_RHI.md: Review the retained thread and queue boundary after cuts.
Use the Stage protocol in Docs/Implementation/PortfolioReduction/README.md. Read this module plan and its relevant guides and receipts, refresh actual callers and preserve concurrent work.

If policy denies an action, skip it without retrying or bypassing the denial. If a prerequisite or check is unavailable, leave only the dependent change or qualification open. Record the specific blocker and resume condition in the existing plan, then deliver the next independent item in scope from the stage queue during this session.

Required delivery:
Remove only adapters/derived state left without a consumer by the completed cuts. Explain native allocator/list ownership, descriptor lifetime, target mappings and each cross-queue dependency. Keep backend-specific conversions/workarounds with their backend and neutral invariants with RHI contracts. This stage has no authority to replace the owned RHI with a library or remove a native queue.

Implementation rules
- Follow the surviving-design and retirement closure in this plan through real producers, consumers, build and active outputs. Preserve retained behavior, concurrency, lifetimes and external ABI. Retire replaced internal paths with their consumers.
- Apply this plan's cleanup stage to the affected code. Remove noncritical logs, diagnostics, throws, catches, error handling, checks, asserts and UI copy. Keep critical behavior at its owner and add no clutter. Follow the shared NVIDIA-backed protection rules. Add no diagnostics, logs, assertions or validation checks in Renderer or RHI.

Acceptance criteria
- Reference shape. Study NVRHI Programming Guide in Docs/References.md#tools-and-apis. Trace native recording contexts to their owning allocator and then fences and retirement through their queue. Keep backend conversion with its backend and keep neutral orchestrators free of API mechanics.
- Low-complexity acceptance. Read the affected call path at the owning boundary. Intent names and explicit inputs and results show orchestration as ordered steps. Each function has one responsibility and each file groups one cohesive capability or lifetime. Split long mixed-level functions and god files by responsibility. Remove forwarding-only splits and duplicated state. Apply Docs/CodeStyle.md#templates. Avoid new Sparkle-owned templates and replace avoidable existing ones in the affected path with concrete types and named operations.
- Exercise parallel recording, more than one queue where the retained frame uses it, resize/reload/shutdown, captures and a controlled native fault. Record unexercised hardware/provider modes honestly. Reviewer can follow one resource from allocation through multiple submissions to deferred destruction on either API.

Failure modes to reject
- A helper consolidation serializes command recording/submission or reuses descriptors/allocators before every queue completes.
- Markers, target mappings or native diagnostics become unusable although compilation still passes.

Run focused checks through the changed owners and real retained callers using the shared protocol. Record the observed results, source and input identity, net footprint including added and moved code, and unmet acceptance.

Once this stage's deliverables and required acceptance checks are complete, delete the entire stage section from the plan in the same change, including this prompt. Deletion marks completion. Remove its completed queue and closure entries, repair links and keep the remaining stage numbers. For partial delivery, keep only the unmet work and checks.
```

## Cleanup stage

**Implementation prompt:**

```text
Implement the cleanup stage in Docs/Implementation/PortfolioReduction/06_RHI.md. Review Engine/RHI and its existing cross-module capture and crash consumers across the whole owner and its real callers. Ship ready deletions in the current session.

Follow the shared cleanup rules in Docs/Implementation/PortfolioReduction/README.md. Remove noncritical diagnostics, logs, throws, catches, error handling, checks, asserts and unnecessary UI copy, including exclusive support code. Preserve critical failures and protected graphics evidence. Add no diagnostics, logs, assertions or validation checks in Renderer or RHI.

Start with demonstrably duplicate or dead reporting and checks already guaranteed by the actual owner. Match discretionary reviewer evidence to its live consumer and the shared NVIDIA precedents. Protect native device and API failures, validation callbacks, DRED, Aftermath, Vulkan checkpoints, semantic marker lifetime, shader/debug identity, dump completion, captures, timestamps and memory evidence. Remove an unsupported optional channel only after showing that the retained evidence still reaches its consumers.

Use the actual D3D12 and Vulkan paths and existing capture/diagnostic tooling for the channels changed. Keep any removal that needs unavailable hardware or external-tool evidence open and take the next independent cut.

Skip any policy-denied action. If evidence or a prerequisite is unavailable, defer only the affected removal and deliver the next independent cut. Run the focused checks through existing tools, record the net removal.

Acceptance criteria
- Reference shape. Study Nsight Aftermath sample trackers and NVRHI Programming Guide in Docs/References.md#tools-and-apis. Keep native capture, validation callbacks and fence/dump completion with their established owners. Cut only proven duplicate reporting or checks, with each affected capture/failure still usable through its real downstream tool.
- Low-complexity acceptance. Read the affected call path at the owning boundary. Intent names and explicit inputs and results show orchestration as ordered steps. Each function has one responsibility and each file groups one cohesive capability or lifetime. Split long mixed-level functions and god files by responsibility. Remove forwarding-only splits and duplicated state. Review existing Sparkle-owned templates across the module and replace avoidable ones with concrete types and named operations. Keep only the narrow generic boundary justified by its actual callers. Review backend helper templates and generic dispatch at the native boundary. Preserve shader parameter layout, distinct handle domains and the existing diagnostic path.

Once this stage's deliverables and required acceptance checks are complete, delete the entire stage section from the plan in the same change, including this prompt. Deletion marks completion. Remove its completed queue and closure entries, repair links and keep the remaining stage numbers. For partial delivery, keep only the unmet work and checks.
```

## Ownership handover

Before closing the last stage, read the surviving implementation with its callers and explain its data flow, invariants, threading, failures and destruction in plain source-oriented terms. Remove newly unused state/types/files/build membership, temporary validation code and duplicated comments/docs. Keep evidence outside active plans and current architecture guidance with its proper owner. The shared completion gate applies even to an all-retained module; do not invent deletions to satisfy a line quota.

Take the next ready implementation prompt. Prune verified actions and continue independent work while any checks stay open.
