# RHI: staged reduction plan

[Execution order and shared delivery rules](README.md) | [Closed scope record](../PortfolioScopeDecisions.md) | [Engineering](../../Engineering.md)

The owned RHI cuts have landed. Stage 3 removed the unused recording descriptor reservation and CPU-wait adapter and exercised the retained queue and readback path on both APIs. [Stage 3 receipt](../../../build/validation/portfolio-rhi-stage0-20261128/stage3/REPORT.md#current-code-acceptance) · [Stage protocol](README.md#stage-protocol)

Use the [code queue](README.md#suggested-execution-order) to choose work and the module qualification stage to record product evidence.

## Outcome and ownership

Verify the retained two-backend, multiqueue RHI and parallel recording.

**Retain:** D3D12 and Vulkan, standard BLAS/TLAS/refit, per-worker command pools/allocators and contexts, queue submission/synchronization/retirement, shader targets, RenderDoc/PIX, DRED/Aftermath/Vulkan breadcrumbs and marker lifetime.

**Target flow:** Immutable pass inputs -> per-worker native recording contexts -> queue-owned submission/dependencies -> fences -> resource/descriptor/allocator retirement. RHI does not depend on Renderer.

Dominant execution owner for: RH-01, RH-02, RH-03, RH-04, RH-05, RH-06, RH-07, RH-08, RH-09, TP-05. Cross-module deletion/refactoring is authorized for this owner's complete system; keep touched module dependency/lifetime rules.

## Adapt the surviving design

- Keep each retained SDK at its actual consumer. Keep per-worker recording contexts, queue-specific submission, explicit dependencies and fence retirement. Trim synchronization and state whose lifetime has ended. Preserve semantic breadcrumbs and native fault completion.

**Source design.** Follow changed TLAS, command and resource lifetimes through the affected backends. Inspect target/SDK closure and check a representative queue path. Preserve independent recording, cross-queue dependencies and Aftermath/Streamline consumers.

**References used in the stages.** [Native tools and APIs](../../References.md#tools-and-apis), [Integration precedents](../../References.md#integration-precedents). Each prompt identifies the counterpart and the local source shape to accept.

Use the [shared source design checks](README.md#reshape-the-surviving-design) in the affected stage.

## Footprint and reduction obligation

The RHI snapshot is **352 files / 35,329 lines**, down 2,485 lines from 37,814. See the [6 December source inventory](../PortfolioScopeDecisions.md#where-the-code-footprint-actually-is) for the counting basis.

## Retained neutral and native vocabulary

Neutral APIs use `RenderPipeline`, `GraphicsPipelineDesc/ComputePipelineDesc`, `Create*Pipeline`, `SetPipeline`, `renderTarget(s)` and `depthStencil`; PSO/RTV/DSV stay native. Use `GpuMesh/GpuMeshCache` and `commandContext`, not `GPU*/cmd`. `WorkspaceRoot` includes extracted products; `RepositoryRoot` refers to source/provenance.

## Product qualification stage

The Reference-free Clang/Ninja DLL candidate passed parallel recording, graphics/compute waits, capture marker readback, resize and shutdown on both APIs. Capture settlement, queue completion and native surface release preceded SDL window destruction. A separate control held graphics and compute in turn on each API. The graph and render frames stayed alive until the held queue completed. Healthy Aftermath reached `Ready` on both APIs. [Ownership trace](../../../build/validation/portfolio-rhi-stage0-20261128/stage3/REPORT.md) · [Native comparison](../../../build/validation/portfolio-rhi-stage0-20261128/rhi-closeout-20261206/REPORT.md) · [Delayed retirement](../../../build/validation/portfolio-rhi-stage0-20261128/rhi-retirement-20261206/REPORT.md) · [Platform native observations](../../../build/validation/portfolio-platform-stage0-20261128/closeout/REPORT.md)

- Match the comparison and retirement results to the adopted frame, host and build identities. The live checkout differs at the frame recorder, host and build staging inputs, so repeat affected checks. [Input comparison](../../../build/validation/portfolio-rhi-stage0-20261128/rhi-launcher-match-20261206/REPORT.md) · [Renderer Stage 4](01_Renderer.md#stage-4-simplify-the-surviving-real-time-frame-path) · [AP-11 host qualification](17_Application.md#ap-11-threaded-host-qualification) · [Build route adoption](09_BuildPackaging.md#stage-0-finish-the-native-build-timing-baseline)
- Match real D3D12 and Vulkan device loss, dump review and shader/source correlation to those identities. Launcher admitted healthy Aftermath sessions on both APIs with the rebuilt RHI candidate. The fault runs need an isolated GPU session. [Launcher Stage 2](03_Launcher.md#stage-2-qualify-retained-native-gpu-diagnostics)
