# Application hosts: staged reduction plan

[Execution order and shared delivery rules](README.md) | [Closed scope record](../PortfolioScopeDecisions.md) | [Engineering](../../Engineering.md)

Status: planned, source inspected on 25 November 2026 at `039d7b802` with the current documentation working tree. No stage is delivered by writing this plan. The [shared stage protocol](README.md#stage-protocol) applies without duplication here; remove each verified stage in the delivery change.

**Execution order: 17 of 21 (first focused visit).** Start: Stages 0-2 at the start of Wave 7. Resume / dependency: Both stages follow Reference/incident removal and the narrowed root/world contracts. Use the [stage queue](README.md#suggested-execution-order) for ready work. Dominant owners can change this module earlier as part of an owned change.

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
| AP-11; stage 1 | Selectable CPU render-thread/frame-lead diagnostic modes. Retire r.ThreadedRenderer/r.RenderPipelineDepth registration, command/UI/persistence/default fields, settings mirrors and otherwise unused alternate execution branches through Renderer configuration/frame queue. | Threaded production game/render owners, bounded frames, parallel jobs/recording, queue synchronization and necessary diagnostic build support. |

## Existing task and shutdown integration constraints

Application owns separate enkiTS frame, background and I/O resources; callers borrow them through explicit composition. Use the selected native C interface directly for ranges, dependencies, pinned work and completion. Keep standard stop tokens, typed results, bounded admission, process supervision and publication with the domain owner. The dependency recipe identifies the maintained fork and validates its exact source/patch bytes.

The existing all-zero worker configuration uses direct caller-thread kernels before asynchronous initialization; this is a diagnostic/reference contract, not the selected production cleanup design. Threaded composition requires positive non-aliased resources, a global maximum of 256 native workers and the accounted external coordinator slot. Preserve logical partition caps and stable aggregation independently of native range grain. Register a foreign thread with only one pool at a time; release frame registration before cache joins that need sequential I/O/background registration.

Published results and cancellation are not physical completion. Keep task arguments, callbacks, mapped inputs and reservations alive until every native reader settles. Explicitly seal admission and join in the owning close path; invoke standard stop callbacks outside locks they can reenter. Launcher destruction belongs to its creator thread. RHI fences retain GPU resources independently of CPU task completion. After GPU drain, settle the incident writer's ten-second deadline before cache or Editor-operation joins can block on its I/O worker; a missed deadline retains live storage through fatal process exit.

## Outstanding qualification from task-runtime delivery

Task-runtime code delivery closes with actual owner/capacity/lifetime checks and retirement of the local runtime. The [final record](../../../build/validation/task-runtime/close-20261122/REPORT.md) and [frozen comparison limits](../../../build/validation/task-runtime/close-20261122/QUALIFICATION-LIMITS.md) retain unrun timing, frame distributions, memory, cancellation latency, full build/package growth and relocated/clean-machine delivery. New ShaderMake/Slang debug exports need GPU-diagnostics qualification at their actual source/tool/SDK identity; rejecting old receipts remains required. Static/shared and focused D3D12/Vulkan owner checks do not certify broader release behavior. Cost targets missed for added code, API, state and cleanup; the net retirement result is separate. These are existing product/integration qualification responsibilities, without a replacement implementation plan or a new first-release prerequisite.

## Stage 0: freeze the actual responsibility and smaller target

Trace GameApplicationExecution and RendererExecutionConfig, frame queue and startup preferences. Record fixed production threading/frame-lead policy before removing r.ThreadedRenderer/r.RenderPipelineDepth. Identify ordinary screenshot encoding versus Renderer-owned Reference encoding. Launcher owns extra incident-management retirement, not native collectors.

Start at these current sources (entry/retirement seeds, not a blind delete list):

- [Engine/Application/Private/Game/GameApplicationExecution.cpp](../../../Engine/Application/Private/Game/GameApplicationExecution.cpp)
- [Engine/Renderer/Private/Concurrency/RendererExecutionConfig.cpp](../../../Engine/Renderer/Private/Concurrency/RendererExecutionConfig.cpp)
- [Engine/Application/Private/Editor/Capture/ImageEncoding.cpp](../../../Engine/Application/Private/Editor/Capture/ImageEncoding.cpp)

**Implementation prompt:**

```text
Prepare Stage 0 of Docs/Implementation/PortfolioReduction/17_Application.md: freeze the actual responsibility and smaller target.
Use the Stage protocol in Docs/Implementation/PortfolioReduction/README.md. Read this module plan and its relevant guides and receipts, refresh actual callers and preserve concurrent work.

If policy denies an action, skip it without retrying or bypassing the denial. If a prerequisite or check is unavailable, leave only the dependent change or qualification open. Record the specific blocker and resume condition in the existing plan, then deliver the next independent item in scope from the stage queue during this session.

Apply this plan's cleanup stage to the affected code. Remove noncritical logs, diagnostics, throws, catches, error handling, checks, asserts and UI copy. Keep critical behavior at its owner and add no clutter. Follow the shared NVIDIA-backed protection rules. Add no diagnostics, logs, assertions or validation checks in Renderer or RHI.

Acceptance criteria
- Reference shape. Study enkiTS C task scheduler API in Docs/References.md#integration-precedents and Epic module organization in Docs/References.md#code-style. Sketch host start, explicit resource composition, immutable frame handoff and worker settlement. Scope each lifetime to its actual owner so the top-level host reads as a workflow.
- Low-complexity acceptance. The proposed call path reads as intent-named steps with explicit inputs and results. Give each function one purpose and group mechanics by capability or lifetime. Reject long mixed-level functions, god files and forwarding-only splits in the proposed design. Plan concrete types and named operations under Docs/CodeStyle.md#templates. Trace existing templates to the callers that still need them and identify ones the change can remove.
- Trace the actual source, producer/consumer and lifetime chain. Identify the affected APIs, state, targets and outputs. List what is retired, who still consumes retained pieces and what remains unresolved.
- Specify the smaller survivor contract and footprint budget. Identify the existing owner checks and error reporting to reuse.
- Fix the relevant success, failure and lifetime checks and any comparison bounds needed to judge the candidate. Preserve the recorded concurrency and lifetime contracts.

Failure modes to reject
- Historical Application paths, footprint counts or old receipts are treated as current without tracing actual callers/build inputs.

Start the first ready production change in the same session once its callers, required inputs and invariants are understood. Keep only the plan details or evidence needed for decisions that still depend on them.

Once this stage's deliverables and required acceptance checks are complete, delete the entire stage section from the plan in the same change, including this prompt. Deletion marks completion. Remove its completed queue and closure entries, repair links and keep the remaining stage numbers. For partial delivery, keep only the unmet work and checks.
```

## Stage 1: Fix production execution policy and remove diagnostic selectors

Decisions: AP-11.

**Implementation prompt:**

```text
Implement Stage 1 of Docs/Implementation/PortfolioReduction/17_Application.md: Fix production execution policy and remove diagnostic selectors.
Use the Stage protocol in Docs/Implementation/PortfolioReduction/README.md. Read this module plan and its relevant guides and receipts, refresh actual callers and preserve concurrent work.

If policy denies an action, skip it without retrying or bypassing the denial. If a prerequisite or check is unavailable, leave only the dependent change or qualification open. Record the specific blocker and resume condition in the existing plan, then deliver the next independent item in scope from the stage queue during this session.

Required delivery:
Remove runtime/UI/CLI/CVar selection of CPU render-thread mode and frame lead, then delete unused alternate-mode branches. Preserve separate game/render owners, bounded frame handoff, parallel frame preparation and recording, actual worker execution and orderly shutdown. Pick the already intended threaded production policy; do not force single-thread or one-frame global drains to reduce branches.

Implementation rules
- Follow the surviving-design and retirement closure in this plan through real producers, consumers, build and active outputs. Preserve retained behavior, concurrency, lifetimes and external ABI. Retire replaced internal paths with their consumers.
- Apply this plan's cleanup stage to the affected code. Remove noncritical logs, diagnostics, throws, catches, error handling, checks, asserts and UI copy. Keep critical behavior at its owner and add no clutter. Follow the shared NVIDIA-backed protection rules. Add no diagnostics, logs, assertions or validation checks in Renderer or RHI.

Acceptance criteria
- Reference shape. Study enkiTS C task scheduler API in Docs/References.md#integration-precedents and Epic Render Dependency Graph in Docs/References.md#code-style. Select the single production execution policy in host composition. Leave task ranges and dependency-correct parallel recording to existing native owners. Keep switches and global waits out of the frame workflow.
- Low-complexity acceptance. Read the affected call path at the owning boundary. Intent names and explicit inputs and results show orchestration as ordered steps. Each function has one responsibility and each file groups one cohesive capability or lifetime. Split long mixed-level functions and god files by responsibility. Remove forwarding-only splits and duplicated state. Apply Docs/CodeStyle.md#templates. Avoid new Sparkle-owned templates and replace avoidable existing ones in the affected path with concrete types and named operations.
- Trace game/render overlap and independent worker jobs on retained scenes. Repeated startup, switch, resize and shutdown do not leak/stall or race. Frame time, latency and peak memory are recorded against the frozen threaded baseline. Both APIs retain multiple queue/fence behavior.

Failure modes to reject
- Removing a diagnostic selector also disables the render thread or serializes frame jobs.
- A fixed lead introduces unbounded queued frames, latency spikes, or shutdown/resize deadlock.

Run focused checks through the changed owners and real retained callers using the shared protocol. Record the observed results, source and input identity, net footprint including added and moved code, and unmet acceptance.

Once this stage's deliverables and required acceptance checks are complete, delete the entire stage section from the plan in the same change, including this prompt. Deletion marks completion. Remove its completed queue and closure entries, repair links and keep the remaining stage numbers. For partial delivery, keep only the unmet work and checks.
```

## Stage 2: Narrow composition after cross-module removals

Decisions: AP-01, AP-02, AP-04, AP-05, AP-08, AP-09, AP-10.

**Implementation prompt:**

```text
Implement Stage 2 of Docs/Implementation/PortfolioReduction/17_Application.md: Narrow composition after cross-module removals.
Use the Stage protocol in Docs/Implementation/PortfolioReduction/README.md. Read this module plan and its relevant guides and receipts, refresh actual callers and preserve concurrent work.

If policy denies an action, skip it without retrying or bypassing the denial. If a prerequisite or check is unavailable, leave only the dependent change or qualification open. Record the specific blocker and resume condition in the existing plan, then deliver the next independent item in scope from the stage queue during this session.

Required delivery:
After Renderer Reference and Launcher incident cuts, remove unused host forwarding/settings/encoding fields and redundant bootstrap state. Feed Core/ToolSupport roots from explicit product composition. Preserve normal BMP capture, native restart, shader accepted-output reload and adapter preference validation. Native fault collection/marker sidecars stay alive until completion even if UI is gone.

Implementation rules
- Follow the surviving-design and retirement closure in this plan through real producers, consumers, build and active outputs. Preserve retained behavior, concurrency, lifetimes and external ABI. Retire replaced internal paths with their consumers.
- Apply this plan's cleanup stage to the affected code. Remove noncritical logs, diagnostics, throws, catches, error handling, checks, asserts and UI copy. Keep critical behavior at its owner and add no clutter. Follow the shared NVIDIA-backed protection rules. Add no diagnostics, logs, assertions or validation checks in Renderer or RHI.

Acceptance criteria
- Reference shape. Study Epic module organization in Docs/References.md#code-style and Nsight Aftermath sample trackers in Docs/References.md#tools-and-apis. The host reads as compose roots/resources, launch the selected workflow and settle it. Native restart, output reload and crash collection keep their mechanics/lifetime owners after UI and forwarding state are removed.
- Low-complexity acceptance. Read the affected call path at the owning boundary. Intent names and explicit inputs and results show orchestration as ordered steps. Each function has one responsibility and each file groups one cohesive capability or lifetime. Split long mixed-level functions and god files by responsibility. Remove forwarding-only splits and duplicated state. Apply Docs/CodeStyle.md#templates. Avoid new Sparkle-owned templates and replace avoidable existing ones in the affected path with concrete types and named operations.
- Editor compile failure leaves accepted shaders usable; ordinary capture/restart/preferences remain correct. Source-only actions are unavailable cleanly in reviewer products. Triggered native fault data remains correlated with this exact native/shader build; no source/build success is substituted for that qualification.

Failure modes to reject
- Pruning host glue removes native dump completion, marker storage or accepted shader reload.
- Persisted adapter state defeats explicit launch selection, or screenshots/restart require retired Reference helpers.

Run focused checks through the changed owners and real retained callers using the shared protocol. Record the observed results, source and input identity, net footprint including added and moved code, and unmet acceptance.

Once this stage's deliverables and required acceptance checks are complete, delete the entire stage section from the plan in the same change, including this prompt. Deletion marks completion. Remove its completed queue and closure entries, repair links and keep the remaining stage numbers. For partial delivery, keep only the unmet work and checks.
```

## Cleanup stage

**Implementation prompt:**

```text
Implement the cleanup stage in Docs/Implementation/PortfolioReduction/17_Application.md. Review Engine/Application Editor and Game hosts across the whole owner and its real callers. Ship ready deletions in the current session.

Follow the shared cleanup rules in Docs/Implementation/PortfolioReduction/README.md. Remove noncritical diagnostics, logs, throws, catches, error handling, checks, asserts and unnecessary UI copy, including exclusive support code. Preserve critical failures and protected graphics evidence. Add no diagnostics, logs, assertions or validation checks in Renderer or RHI.

Start with launch, host composition, settings, shader reload and shutdown. Remove startup chatter, repeated exception/report paths, redundant launch checks and decorative status text. Protect ready signaling, settlement and the native graphics failure and capture contracts. Apply the Renderer and RHI evidence rules to the native crash frontends and published outputs that they rely on.

Exercise the affected host startup, operation or shutdown and its failure path. Check that readiness or native diagnostic delivery still reaches the existing consumer.

Skip any policy-denied action. If evidence or a prerequisite is unavailable, defer only the affected removal and deliver the next independent cut. Run the focused checks through existing tools, record the net removal.

Acceptance criteria
- Reference shape. Study Epic module organization in Docs/References.md#code-style and Nsight Aftermath sample trackers in Docs/References.md#tools-and-apis. Delete duplicate startup/settings/operation diagnostics from host composition. Keep existing capture and fault output through the native owner, and leave worker settlement and accepted output outside UI/report handlers.
- Low-complexity acceptance. Read the affected call path at the owning boundary. Intent names and explicit inputs and results show orchestration as ordered steps. Each function has one responsibility and each file groups one cohesive capability or lifetime. Split long mixed-level functions and god files by responsibility. Remove forwarding-only splits and duplicated state. Review existing Sparkle-owned templates across the module and replace avoidable ones with concrete types and named operations. Keep only the narrow generic boundary justified by its actual callers.

Once this stage's deliverables and required acceptance checks are complete, delete the entire stage section from the plan in the same change, including this prompt. Deletion marks completion. Remove its completed queue and closure entries, repair links and keep the remaining stage numbers. For partial delivery, keep only the unmet work and checks.
```

## Ownership handover

Before closing the last stage, read the surviving implementation with its callers and explain its data flow, invariants, threading, failures and destruction in plain source-oriented terms. Remove newly unused state/types/files/build membership, temporary validation code and duplicated comments/docs. Keep evidence outside active plans and current architecture guidance with its proper owner. The shared completion gate applies even to an all-retained module; do not invent deletions to satisfy a line quota.

Take the next ready implementation prompt. Prune verified actions and continue independent work while any checks stay open.
