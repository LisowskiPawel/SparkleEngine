# RHI: staged reduction plan

[Execution order and shared delivery rules](README.md) | [Closed scope record](../PortfolioScopeDecisions.md) | [Engineering](../../Engineering.md)

The [standard acceleration-structure baseline](../../../build/validation/portfolio-rhi-stage0-20261128/standard-as-baseline-20261203.md) is frozen for D3D12 and Vulkan. The [PTLAS removal receipt](../../../build/validation/portfolio-rhi-stage0-20261128/stage1-source-report.md) records the source cut and verification. The [NVAPI dependency receipt](../../../build/validation/portfolio-rhi-stage0-20261128/stage2/REPORT.md) records the SDK retirement. Apply the [shared stage protocol](README.md#stage-protocol) to the remaining work.

**Execution order 06 of 21.** Resume with Stage 3 in Wave 7 after the final Renderer and selected build changes. Follow the [stage queue](README.md#suggested-execution-order).

## Outcome and ownership

Verify the retained two-backend, multiqueue RHI and parallel recording.

**Retain:** D3D12 and Vulkan, standard BLAS/TLAS/refit, per-worker command pools/allocators and contexts, queue submission/synchronization/retirement, shader targets, RenderDoc/PIX, DRED/Aftermath/Vulkan breadcrumbs and marker lifetime.

**Target flow:** Immutable pass inputs -> per-worker native recording contexts -> queue-owned submission/dependencies -> fences -> resource/descriptor/allocator retirement. RHI does not depend on Renderer.

Dominant execution owner for: RH-01, RH-02, RH-03, RH-04, RH-05, RH-06, RH-07, RH-08, RH-09, TP-05. Cross-module deletion/refactoring is authorized for this owner's complete system; keep touched module dependency/lifetime rules.

## Adapt the surviving design

- Keep each retained SDK at its actual consumer. Keep per-worker recording contexts, queue-specific submission, explicit dependencies and fence retirement. Trim synchronization and state whose lifetime has ended. Preserve semantic breadcrumbs and native fault completion.

**Structural acceptance:** follow static and skinned TLAS build/refit through each API, including concurrent recording, cross-queue use and delayed retirement; show the reduced neutral/backend API and SDK closure. Reject an empty generic provider layer, a global recording lock or removal of shared Aftermath/Streamline inputs.

**References used in the stages.** [Native tools and APIs](../../References.md#tools-and-apis), [Integration precedents](../../References.md#integration-precedents). Each prompt identifies the counterpart and the local source shape to accept.

Apply the [shared before/after design gate](README.md#reshape-the-surviving-design) within the existing owning stages; these requirements do not authorize additional feature cuts.

## Footprint and reduction obligation

Containing module baseline: **372 files / 37,814 physical code/script lines**. Assigned cross-module whole-file retirement candidates: **26 files / 2,332 lines**; assigned shared spans: **0 lines in 0 files**. These are unique allocations from the [ledger](README.md#footprint-and-size-targets), not a guaranteed net diff. Required replacements/callers, moved code and new retained behavior are accounted there. Data-only changes do not count as native code savings.

## Retained neutral and native vocabulary

Neutral APIs use `RenderPipeline`, `GraphicsPipelineDesc/ComputePipelineDesc`, `Create*Pipeline`, `SetPipeline`, `renderTarget(s)` and `depthStencil`; PSO/RTV/DSV stay native. Use `GpuMesh/GpuMeshCache` and `commandContext`, not `GPU*/cmd`. `WorkspaceRoot` includes extracted products; `RepositoryRoot` refers to source/provenance.

## Stage 3: Review the retained thread and queue boundary after cuts

Decisions: RH-01, RH-02, RH-04, RH-05, RH-06, RH-07, RH-08, RH-09.

The [Stage 3 receipt](../../../build/validation/portfolio-rhi-stage0-20261128/stage3/REPORT.md) records the ownership trace. The [selected-route follow-up](../../../build/validation/portfolio-rhi-stage0-20261128/final-candidate/REPORT.md) records D3D12/PIX and Vulkan/RenderDoc results on one Clang/Ninja DLL build and fresh shader cook. Both APIs passed the parallel native lease probe, graphics/compute waits and delayed retirement, marker readback, and resize and shutdown. Capture settlement, queue completion and native surface release preceded SDL window destruction. Healthy Aftermath reached `Ready` in separate runs on both APIs.

- Repeat the recorded two-API comparison, including Win32 teardown, at the adopted Renderer, host and selected BuildPackaging binary and shader identities. The tested freeze still compiled Reference and used local ShaderCompiler runtime staging. [Platform native observations](../../../build/validation/portfolio-platform-stage0-20261128/closeout/REPORT.md)
- Bind real D3D12 and Vulkan device-loss, dump review and source correlation from [Launcher Stage 2](03_Launcher.md#stage-2-qualify-retained-native-gpu-diagnostics) to those identities. The matching fault cases still need an isolated GPU session.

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
