# Application hosts: staged reduction plan

[Execution order and shared delivery rules](README.md) | [Closed scope record](../PortfolioScopeDecisions.md) | [Engineering](../../Engineering.md)

Keep source composition and host cleanup executable on a local scene. Final threaded timing and fault evidence stay with qualification. [Stage protocol](README.md#stage-protocol)

Use the [code queue](README.md#suggested-execution-order) to choose work and the module qualification stage to record product evidence.

[Design and baseline record](../../../build/validation/portfolio-reduction/application-stage0-20261128/REPORT.md)

## Outcome and ownership

Keep thin Editor/Game composition, fixed threaded production rendering and native diagnostics; remove selectable execution modes without deleting execution capacity.

**Retain:** Editor/Game hosts, command-line CVars, settings/adapter preferences with explicit launch precedence, Editor restart, viewport BMP screenshots, accepted-output shader reload, native crash mode and required task/process lifetimes.

**Target flow:** Host composition supplies roots/execution resources -> game-thread world work -> bounded immutable frame handoff -> separate render-thread execution/recording -> queue-fence retirement.

Dominant execution owner for: AP-01, AP-02, AP-04, AP-05, AP-06, AP-08, AP-09, AP-10, AP-11.

The [Reference Path Tracer retirement plan](ReferencePathTracerRetirement.md) owns AP-03 under Renderer, and the [Launcher plan](03_Launcher.md) owns AP-07. Cross-module deletion/refactoring is authorized for this owner's complete system; keep touched module dependency/lifetime rules.

## Adapt the surviving design

- **Direct production composition:** Game and Editor use separate game and render threads and a two-slot CPU handoff. Renderer owns adoption of the isolated Reference retirement. [Reference adoption checks](ReferencePathTracerRetirement.md#stage-2--qualify-the-retained-real-time-path)
- **Explicit owned lifetimes:** composition supplies roots and the existing frame/background/I/O resources; domain owners perform world, rendering, process and shader-publication work. Startup, cancellation, worker settlement, accepted-output reload and native fault shutdown remain ordered operations, not a general host-service registry or one large run function.

**Source design.** Trace the affected launch, frame, compile or shutdown owner and its destruction path. Preserve separate game/render threads, ordinary capture and actionable errors. Exercise the relevant local host control.

**References used in the stages.** [Integration precedents](../../References.md#integration-precedents), [Code organization examples](../../References.md#code-style), [Native tools and APIs](../../References.md#tools-and-apis). Each prompt identifies the counterpart and the local source shape to accept.

Use the [shared source design checks](README.md#reshape-the-surviving-design) in the affected stage.

## Footprint and reduction obligation

The Application snapshot is **60 files / 5,237 lines**, down 136 lines from 5,373. See the [6 December source inventory](../PortfolioScopeDecisions.md#where-the-code-footprint-actually-is) for the counting basis.

Measured containing scopes that need a smaller replacement (overlapping; **not deletable totals**):

| Decision | Existing shared/replacement scope |
| --- | --- |
| AP-11 | 19 files / 2,041 lines |

## Existing task and shutdown integration constraints

Application owns separate enkiTS frame, background and I/O resources; callers borrow them through explicit composition. Use the selected native C interface directly for ranges, dependencies, pinned work and completion. Keep standard stop tokens, typed results, bounded admission, process supervision and publication with the domain owner. The dependency recipe identifies the maintained fork and validates its exact source/patch bytes.

The existing all-zero worker configuration uses direct caller-thread kernels before asynchronous initialization; this is a diagnostic/reference contract, not the selected production cleanup design. Threaded composition requires positive non-aliased resources, a global maximum of 256 native workers and the accounted external coordinator slot. Preserve logical partition caps and stable aggregation independently of native range grain. Register a foreign thread with only one pool at a time; release frame registration before cache joins that need sequential I/O/background registration.

Published results and cancellation are not physical completion. Keep task arguments, callbacks, mapped inputs and reservations alive until every native reader settles. Explicitly seal admission and join in the owning close path; invoke standard stop callbacks outside locks they can reenter. Launcher destruction belongs to its creator thread. RHI fences retain GPU resources independently of CPU task completion. After GPU drain, settle the incident writer's ten-second deadline before cache or Editor-operation joins can block on its I/O worker; a missed deadline retains live storage through fatal process exit.

## Cleanup stage

**Code acceptance.** Remove redundant host policy fields, result forwarding and change tracking. Preserve source/Shipping admission, user settings precedence and restart semantics, stale requests, visibility of actionable failures, and physical process/GPU settlement. Exercise changes with the associated small launch, compile or capture control. [Cleanup record](../../../build/validation/portfolio-reduction/application-stage0-20261128/CLEANUP.md)

## Product qualification stage

### AP-11 threaded host qualification

- Repeat the retained-scene switch, resize and retirement sequence for both hosts and APIs. Verify GPU fence and delayed reader settlement, and trace game/render overlap and independent worker execution.
- Measure the frozen threaded baseline and candidate with matched scene, shader, profile and driver inputs. Record frame-time distributions, submit-to-present latency and peak memory against the frozen limits. PresentMon was denied ETW session creation. [Host follow-up](../../../build/validation/portfolio-reduction/application-stage0-20261128/follow-up-20261206/REPORT.md) · [Frozen limits](../../../build/validation/portfolio-reduction/application-stage0-20261128/REPORT.md#6-planned-success-and-falsification-checks)

### Source-enabled and Shipping hosts

Match the final products to the live Editor-to-Launcher compile and settlement checks. Qualify Shipping shader admission, BMP capture, preferences and restart. Reuse the matching native Launcher fault runs. [Editor compile checks](../../../build/validation/portfolio-reduction/editor-closeout-20261206/REPORT.md#cleanup-product-qualification) · [Host product checks](../../../build/validation/portfolio-reduction/application-stage0-20261128/CLOSEOUT.md) · [Launcher fault runs](03_Launcher.md#stage-2-qualify-retained-native-gpu-diagnostics)

### Outstanding qualification from task-runtime delivery

Task-runtime code delivery closes with actual owner/capacity/lifetime checks and retirement of the local runtime. The [final record](../../../build/validation/task-runtime/close-20261122/REPORT.md) and [frozen comparison limits](../../../build/validation/task-runtime/close-20261122/QUALIFICATION-LIMITS.md) retain unrun timing, frame distributions, memory, cancellation latency, full build/package growth and relocated/clean-machine delivery. New ShaderMake/Slang debug exports need GPU-diagnostics qualification at their actual source/tool/SDK identity; rejecting old receipts remains required. Static/shared and focused D3D12/Vulkan owner checks do not certify broader release behavior. Cost targets missed for added code, API, state and cleanup; the net retirement result is separate. These are existing product/integration qualification responsibilities, without a replacement implementation plan or a new first-release prerequisite.
