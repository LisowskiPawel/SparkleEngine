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

## Stage 0: Freeze standard acceleration-structure controls

Reuse the [design and checks record](../../../build/validation/portfolio-rhi-stage0-20261128/README.md).

**Implementation prompt:**

```text
Finish Stage 0 of Docs/Implementation/PortfolioReduction/06_RHI.md. Use the existing design record.

Apply the shared Stage protocol in Docs/Implementation/PortfolioReduction/README.md#stage-protocol.

Capture scene-specific standard BLAS and TLAS counts and skinned refit behavior on the current D3D12 and Vulkan paths. Record the scene, source commit and build identity for the same workload so Stage 1 can compare equivalent results. Keep native marker and failure channels available.

Acceptance criteria
- Reference shape. Study NVRHI Programming Guide in Docs/References.md#tools-and-apis and Donut dependency composition and NVRHI build in Docs/References.md#integration-precedents. Sketch backend device, queue/command recording and retirement ownership plus SDK linkage. Identify where native failures and captures emerge while keeping setup and execution at separate abstraction levels.
```

## Stage 1: Remove PTLAS vertical integration and its settings

Decisions: RH-03.

**Implementation prompt:**

```text
Implement Stage 1 of Docs/Implementation/PortfolioReduction/06_RHI.md: Remove PTLAS vertical integration and its settings.

Apply the shared Stage protocol in Docs/Implementation/PortfolioReduction/README.md#stage-protocol.

Required delivery:
Delete PTLAS contracts, operation layout/packing, D3D12/Vulkan services, renderer partition/strategy/build state, capability/settings/UI controls and shader-side exclusive flags. Make standard AS behavior direct; remove alternate provider selection instead of keeping disabled stubs. Retain BLAS/TLAS builds/refits, barriers, multiqueue scheduling and concurrent native recording.

Acceptance criteria
- Reference shape. Study DXR specification and Vulkan synchronization alongside NVRHI Programming Guide in Docs/References.md#tools-and-apis. Trace standard BLAS/TLAS build/refit through the existing native backend. Keep the queue/barrier and scratch lifetime owners narrow. The remaining call has neither PTLAS selection nor a replacement provider wrapper.
- No PTLAS admission/settings/commands/build membership remains. Standard static and skinned scenes load/render with both APIs and validation; parallel command contexts remain independent. Delayed GPU completion cannot reuse AS scratch/resources early. No backend-wide serialization or unconditional queue idle is introduced.

Failure modes to reject
- PTLAS calls/settings/provider selection survive as disabled branches or an old cooked/shader capability.
- Standard BLAS/TLAS/refit, per-worker command contexts, queue synchronization or scratch retirement is damaged.
```

## Stage 2: Close the native NVAPI dependency chain

Decisions: TP-05.

**Implementation prompt:**

```text
Implement Stage 2 of Docs/Implementation/PortfolioReduction/06_RHI.md: Close the native NVAPI dependency chain.

Apply the shared Stage protocol in Docs/Implementation/PortfolioReduction/README.md#stage-protocol.

Required delivery:
When the last-consumer trace from stage 1 closes, remove the PTLAS-only native provider, SparkleNVAPI target, SPARKLE_RHI_D3D12_NVAPI_* options, dependency-fact/generated-header/catalog entries and NVAPI recipe/acquisition/cache identity/build inputs/notices that are no longer consumed. ThirdParty owns retained-library patch qualification, not this provider retirement. Keep Streamline/DLSS, Aftermath/DRED and generic NVIDIA debugger launch separate.

Acceptance criteria
- Reference shape. Study Donut dependency composition and NVRHI build in Docs/References.md#integration-precedents. Follow the PTLAS-only dependency from actual link and SDK consumers through acquisition and staging. The backend target declares its remaining SDKs directly and the retained provider/crash composition needs no renamed NVAPI layer.
- Clean configure and both API targets do not require removed NVAPI/PTLAS inputs; final runtime dependency inventory excludes the retired provider. Existing source caches are not recursively purged as part of this source cut. Native GPU-crash symbols/markers remain usable with the new binary identity.

Failure modes to reject
- NVAPI is removed before its actual last consumer, or acquisition/build/notices still expect it.
- The cut accidentally removes Aftermath, Streamline/DLSS, standard DXR or generic NVIDIA tool launch.
```

## Stage 3: Review the retained thread and queue boundary after cuts

Decisions: RH-01, RH-02, RH-04, RH-05, RH-06, RH-07, RH-08, RH-09.

**Implementation prompt:**

```text
Implement Stage 3 of Docs/Implementation/PortfolioReduction/06_RHI.md: Review the retained thread and queue boundary after cuts.

Apply the shared Stage protocol in Docs/Implementation/PortfolioReduction/README.md#stage-protocol.

Required delivery:
Remove only adapters/derived state left without a consumer by the completed cuts. Explain native allocator/list ownership, descriptor lifetime, target mappings and each cross-queue dependency. Keep backend-specific conversions/workarounds with their backend and neutral invariants with RHI contracts. This stage has no authority to replace the owned RHI with a library or remove a native queue.

Acceptance criteria
- Reference shape. Study NVRHI Programming Guide in Docs/References.md#tools-and-apis. Trace native recording contexts to their owning allocator and then fences and retirement through their queue. Keep backend conversion with its backend and keep neutral orchestrators free of API mechanics.
- Exercise parallel recording, more than one queue where the retained frame uses it, resize/reload/shutdown and GPU captures in a local SparkleEngine test build. Review the matching Launcher Stage 2 report for device-loss diagnostics and keep that qualification open when results are missing. Record unexercised hardware/provider modes honestly. Reviewer can follow one resource from allocation through multiple submissions to deferred destruction on either API.

Failure modes to reject
- A helper consolidation serializes command recording/submission or reuses descriptors/allocators before every queue completes.
- Markers, target mappings or native diagnostics become unusable although compilation still passes.
```

## Cleanup stage

**Implementation prompt:**

```text
Implement the cleanup stage in Docs/Implementation/PortfolioReduction/06_RHI.md. Review Engine/RHI and its existing cross-module capture and crash consumers across the whole owner and its real callers. Ship ready deletions in the current session.

Apply the shared Stage protocol in Docs/Implementation/PortfolioReduction/README.md#stage-protocol.

Start with demonstrably duplicate or dead reporting and checks already guaranteed by the actual owner. Match discretionary reviewer evidence to its live consumer and the shared NVIDIA precedents. Protect native device and API failures, validation callbacks, DRED, Aftermath, Vulkan checkpoints, semantic marker lifetime, shader/debug identity, dump completion, captures, timestamps and memory evidence. Remove an unsupported optional channel only after showing that the retained evidence still reaches its consumers.

Use the actual D3D12 and Vulkan paths and existing capture/diagnostic tooling for the channels changed. Keep any removal that needs unavailable hardware or external-tool evidence open and take the next independent cut.

Acceptance criteria
- Reference shape. Study Nsight Aftermath sample trackers and NVRHI Programming Guide in Docs/References.md#tools-and-apis. Keep native capture, validation callbacks and fence/dump completion with their established owners. Cut only proven duplicate reporting or checks, with each affected capture/failure still usable through its real downstream tool.
- Review backend helper templates and generic dispatch at the native boundary. Preserve shader parameter layout, distinct handle domains and the existing diagnostic path.
```

## Ownership handover

Before closing the last stage, read the surviving implementation with its callers and explain its data flow, invariants, threading, failures and destruction in plain source-oriented terms. Remove newly unused state/types/files/build membership, temporary validation code and duplicated comments/docs. Keep evidence outside active plans and current architecture guidance with its proper owner. The shared completion gate applies even to an all-retained module; do not invent deletions to satisfy a line quota.

Take the next ready implementation prompt. Prune verified actions and continue independent work while any checks stay open.
