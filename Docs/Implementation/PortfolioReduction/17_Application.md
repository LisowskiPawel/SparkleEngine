# Application hosts: staged reduction plan

[Execution order and shared delivery rules](README.md) | [Closed scope record](../PortfolioScopeDecisions.md) | [Engineering](../../Engineering.md)

Status: active. Follow the [shared stage protocol](README.md#stage-protocol).

**Execution order: 17 of 21 (first focused visit).** Stage 1 has remaining qualification. Stage 2 has remaining Reference-dependent cleanup and qualification. Use the [stage queue](README.md#suggested-execution-order) for ready work. Dominant owners can change this module earlier as part of an owned change.

[Design and baseline record](../../../build/validation/portfolio-reduction/application-stage0-20261128/REPORT.md)

## Outcome and ownership

Keep thin Editor/Game composition, fixed threaded production rendering and native diagnostics; remove selectable execution modes without deleting execution capacity.

**Retain:** Editor/Game hosts, command-line CVars, settings/adapter preferences with explicit launch precedence, Editor restart, viewport BMP screenshots, accepted-output shader reload, native crash mode and required task/process lifetimes.

**Target flow:** Host composition supplies roots/execution resources -> game-thread world work -> bounded immutable frame handoff -> separate render-thread execution/recording -> queue-fence retirement.

Dominant execution owner for: AP-01, AP-02, AP-04, AP-05, AP-06, AP-08, AP-09, AP-10, AP-11.

Delegated complete systems: AP-03 -> [Renderer](01_Renderer.md); AP-07 -> [Launcher](03_Launcher.md). Cross-module deletion/refactoring is authorized for this owner's complete system; keep touched module dependency/lifetime rules.

## Adapt the surviving design

- **Direct production composition:** once CPU render-thread diagnostic selectors and the Reference renderer disappear, connect the retained game/render execution policy directly. Remove branch-specific launch/settings fields and mode/factory plumbing that no retained path needs. Do not collapse the distinct Editor/Game hosts or the separate game/render threads.
- **Explicit owned lifetimes:** composition supplies roots and the existing frame/background/I/O resources; domain owners perform world, rendering, process and shader-publication work. Startup, cancellation, worker settlement, accepted-output reload and native fault shutdown remain ordered operations, not a general host-service registry or one large run function.

**Structural acceptance:** trace startup, frame handoff, reload, failed launch and shutdown for both hosts; identify each mutable owner and destruction boundary. Show removed policy branches without increasing hidden global state. Replacing two thread owners with synchronous calls or leaving a sole-renderer selector fails.

**References used in the stages.** [Integration precedents](../../References.md#integration-precedents), [Code organization examples](../../References.md#code-style), [Native tools and APIs](../../References.md#tools-and-apis). Each prompt identifies the counterpart and the local source shape to accept.

Apply the [shared before/after design gate](README.md#reshape-the-surviving-design) within the existing owning stages; these requirements do not authorize additional feature cuts.

## Footprint and reduction obligation

Containing module baseline: **60 files / 5,373 physical code/script lines**. Assigned cross-module whole-file retirement candidates: **0 files / 0 lines**; assigned shared spans: **0 lines in 0 files**. These are unique allocations from the [ledger](README.md#footprint-and-size-targets), not a guaranteed net diff. Required replacements/callers, moved code and new retained behavior are accounted there. Data-only changes do not count as native code savings.

Measured containing scopes that need a smaller replacement (overlapping; **not deletable totals**):

| Decision | Existing shared/replacement scope |
| --- | --- |
| AP-11 | 19 files / 2,041 lines |

## Named retirement closure

These are source-audit seeds for the owning stages, including indirect code/build/data paths. Follow the shared last-consumer fixed-point procedure; names alone are not a blind delete list. Refresh actual callers before editing. Remove a closure row only when its owning stage is verified complete; split a partially delivered row rather than retain a completed diary. Full third-party runtime/build removals require their own last-consumer proof.

| Decision / owning stage | Direct system and secondary retirement to close | Protected surviving consumers / boundary |
| --- | --- | --- |
| AP-11; stage 1 | Qualify the fixed execution policy through the retained hosts and confirm selector rejection on current build outputs. | Separate game and render owners, two CPU handoff slots, native frame jobs and recording, and GPU queue synchronization. |

## Existing task and shutdown integration constraints

Application owns separate enkiTS frame, background and I/O resources; callers borrow them through explicit composition. Use the selected native C interface directly for ranges, dependencies, pinned work and completion. Keep standard stop tokens, typed results, bounded admission, process supervision and publication with the domain owner. The dependency recipe identifies the maintained fork and validates its exact source/patch bytes.

The existing all-zero worker configuration uses direct caller-thread kernels before asynchronous initialization; this is a diagnostic/reference contract, not the selected production cleanup design. Threaded composition requires positive non-aliased resources, a global maximum of 256 native workers and the accounted external coordinator slot. Preserve logical partition caps and stable aggregation independently of native range grain. Register a foreign thread with only one pool at a time; release frame registration before cache joins that need sequential I/O/background registration.

Published results and cancellation are not physical completion. Keep task arguments, callbacks, mapped inputs and reservations alive until every native reader settles. Explicitly seal admission and join in the owning close path; invoke standard stop callbacks outside locks they can reenter. Launcher destruction belongs to its creator thread. RHI fences retain GPU resources independently of CPU task completion. After GPU drain, settle the incident writer's ten-second deadline before cache or Editor-operation joins can block on its I/O worker; a missed deadline retains live storage through fatal process exit.

## Outstanding qualification from task-runtime delivery

Task-runtime code delivery closes with actual owner/capacity/lifetime checks and retirement of the local runtime. The [final record](../../../build/validation/task-runtime/close-20261122/REPORT.md) and [frozen comparison limits](../../../build/validation/task-runtime/close-20261122/QUALIFICATION-LIMITS.md) retain unrun timing, frame distributions, memory, cancellation latency, full build/package growth and relocated/clean-machine delivery. New ShaderMake/Slang debug exports need GPU-diagnostics qualification at their actual source/tool/SDK identity; rejecting old receipts remains required. Static/shared and focused D3D12/Vulkan owner checks do not certify broader release behavior. Cost targets missed for added code, API, state and cleanup; the net retirement result is separate. These are existing product/integration qualification responsibilities, without a replacement implementation plan or a new first-release prerequisite.

## Stage 1: Fix production execution policy and remove diagnostic selectors

AP-11 source delivery uses separate game and render threads and a two-slot CPU handoff. The Game build reached Empty on both APIs and passed the D3D12 resize and close smoke. Editor needs a coherent rebuild after the concurrent source and cache activity settles. Performance comparison needs an executed baseline and a trace-capable environment. [Source and qualification record](../../../build/validation/portfolio-reduction/application-stage0-20261128/STAGE-1.md)

- Qualify retained scenes and Editor on D3D12 and Vulkan. Verify console selector absence and Editor CLI behavior, trace game/render and worker overlap, and exercise queue/fence retirement through repeated startup, switch, resize, failure and shutdown. Investigate the CornellBox startup and close timeouts with matching inputs and a threaded baseline.
- Exercise windowed and borderless transitions, focus release and resize through the final Game and Editor hosts. Trace the Editor viewport request through the retained render queue on that build. [Platform native observations](../../../build/validation/portfolio-platform-stage0-20261128/closeout/REPORT.md)
- Build and measure the frozen threaded baseline and the candidate with matching scene, shader, profile and driver inputs. Record frame-time distributions, submit-to-present latency and peak memory against the stage limits.

## Stage 2: Narrow composition after cross-module removals

AP-01, AP-02, AP-04, AP-05, AP-08, AP-09 and AP-10. [Source delivery and focused checks](../../../build/validation/portfolio-reduction/application-stage0-20261128/STAGE-2.md)

- After [Renderer Stage 1](01_Renderer.md#stage-1-delete-the-independent-reference-renderer-as-one-system) is adopted, close any remaining Reference-only dispatch, capture encoding and build membership through their last consumers. Keep the ordinary BMP writer and readback path.
- The isolated DevelopmentEditor build reached Empty on both APIs with matching cooked shaders. Vulkan closed in the minimized-window control. Investigate the D3D12 close timeout and exercise compile failure against accepted runtime shaders, GPU viewport BMP capture, restart after a preference edit, and source-action availability through the packaged UI.
- Reuse [Launcher Stage 2](03_Launcher.md#stage-2-qualify-retained-native-gpu-diagnostics) evidence when it identifies the same executable, shader bundle and native SDK. Fault output, marker sidecars and deadline settlement still need the matching native runs.

## Cleanup stage

**Implementation prompt:**

```text
Implement the cleanup stage in Docs/Implementation/PortfolioReduction/17_Application.md. Review Engine/Application Editor and Game hosts across the whole owner and its real callers. Ship ready deletions in the current session.

Apply the shared Stage protocol in Docs/Implementation/PortfolioReduction/README.md#stage-protocol.

Start with launch, host composition, settings, shader reload and shutdown. Remove startup chatter, repeated exception/report paths, redundant launch checks and decorative status text. Protect ready signaling, settlement and the native graphics failure and capture contracts. Apply the Renderer and RHI evidence rules to the native crash frontends and published outputs that they rely on.

Exercise the affected host startup, operation or shutdown and its failure path. Check that readiness or native diagnostic delivery still reaches the existing consumer.

Acceptance criteria
- Reference shape. Study Epic module organization in Docs/References.md#code-style and Nsight Aftermath sample trackers in Docs/References.md#tools-and-apis. Delete duplicate startup/settings/operation diagnostics from host composition. Keep existing capture and fault output through the native owner, and leave worker settlement and accepted output outside UI/report handlers.
```

## Ownership handover

Before closing the last stage, read the surviving implementation with its callers and explain its data flow, invariants, threading, failures and destruction in plain source-oriented terms. Remove newly unused state/types/files/build membership, temporary validation code and duplicated comments/docs. Keep evidence outside active plans and current architecture guidance with its proper owner. The shared completion gate applies even to an all-retained module; do not invent deletions to satisfy a line quota.

Take the next ready implementation prompt. Prune verified actions and continue independent work while any checks stay open.
