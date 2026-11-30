# Platform: staged reduction plan

[Execution order and shared delivery rules](README.md) | [Closed scope record](../PortfolioScopeDecisions.md) | [Engineering](../../Engineering.md)

Status: planned, source inspected on 25 November 2026 at `039d7b802` with the current documentation working tree. No stage is delivered by writing this plan. The [shared stage protocol](README.md#stage-protocol) applies without duplication here; remove each verified stage in the delivery change.

**Execution order: 19 of 21 (first focused visit).** Start: Stages 0-1 at the end of Wave 7. Resume / dependency: Reconcile final Editor/Game consumers, input affinity and native surfaces. Use the [stage queue](README.md#suggested-execution-order) for ready work. Dominant owners can change this module earlier as part of an owned change.

## Outcome and ownership

Keep the narrow Windows SDL3 input/window adapter and its selected delivery modes; avoid rebuilding a platform layer during engine reduction.

**Retain:** SDL3 backend, windowed/borderless modes, fixed input layers and immediate/deferred delivery, focus-release/cancellation semantics, native window/surface integration and custom Editor hit testing.

**Target flow:** Native event/window affinity -> fixed input routing -> UI/camera/game owner; native surface handles feed backend-specific RHI composition.

Dominant execution owner for: PL-01, PL-02, PL-03, PL-04. Cross-module deletion/refactoring is authorized for this owner's complete system; keep touched module dependency/lifetime rules.

## Adapt the surviving design

- **Adapt consumers, keep the adapter:** retire input/window callbacks, state or routing branches only when their removed host/panel has no retained user. Keep SDL3's native window/surface boundary and the selected fixed input layers; immediate and deferred delivery are both accepted behavior, not obsolete alternative modes.
- **Direct affinity and routing:** surviving hosts compose window/input facilities explicitly. Keep event pumping, focus release, custom hit testing and backend surface lifetime with their actual owners. Do not invent another window factory or expand platform support while simplifying callers.

**Structural acceptance:** exercise retained Editor/Game input and focus transitions, windowed/borderless/DPI behavior and both native surfaces after affected host/UI cuts. Identify the caller for surviving callbacks. A required release event lost with a panel, or a new generic backend interface, fails; an already small cohesive adapter may remain unchanged.

**References used in the stages.** [Integration precedents](../../References.md#integration-precedents), [Code organization examples](../../References.md#code-style). Each prompt identifies the counterpart and the local source shape to accept.

Apply the [shared before/after design gate](README.md#reshape-the-surviving-design) within the existing owning stages; these requirements do not authorize additional feature cuts.

## Footprint and reduction obligation

Containing module baseline: **25 files / 1,783 physical code/script lines**. Assigned cross-module whole-file retirement candidates: **0 files / 0 lines**; assigned shared spans: **0 lines in 0 files**. These are unique allocations from the [ledger](README.md#footprint-and-size-targets), not a guaranteed net diff. Required replacements/callers, moved code and new retained behavior are accounted there. Data-only changes do not count as native code savings.

## Retirement participation

No independent system retirement is approved in this owner. Follow the shared last-consumer procedure when a delegated system removes local fields/adapters: delete newly orphaned helpers, exports, source/deployment membership and derived state only after proving there is no retained consumer. Credit the system owner once; retain this module's selected functionality.

## Outstanding qualification from window and input delivery

Window/input product qualification retains the [frozen comparison limits](../../../build/validation/window-input/stage-1-20261122/PROTOCOL.md) and [bound observations](../../../build/validation/window-input/delivery-20261122/REPORT.md). Focused 100% single-monitor, input, native chrome, both API capture/GPU replay and delivery results do not certify 150/200% or mixed-DPI displays, physical slow/fast/edge-crossing response, layout/IME/clipboard, full profile/image/startup/frame/memory distributions, or relocated package/clean-machine delivery; these remain UNVERIFIED. Preserve the failed Vulkan device-loss run with a preceding RenderDoc replay active and the replay-GUI loading/cleanup issue separately from passing isolated captures and CLI replays. Broader product/tool qualification stays here and in the report, without a replacement implementation plan.

## Stage 0: freeze the actual responsibility and smaller target

Trace InputSystem/window ownership and actual Editor hit-test/surface callers. Distinguish selected input delivery from the removed operation-history or CPU execution mode selectors. Freeze focus/drag/resize and input-routing behavior.

Start at these current sources (entry/retirement seeds, not a blind delete list):

- [Engine/Platform](../../../Engine/Platform)
- [Engine/Editor/Private/Viewport](../../../Engine/Editor/Private/Viewport)

**Implementation prompt:**

```text
Prepare Stage 0 of Docs/Implementation/PortfolioReduction/19_Platform.md: freeze the actual responsibility and smaller target.
Use the Stage protocol in Docs/Implementation/PortfolioReduction/README.md. Read this module plan and its relevant guides and receipts, refresh actual callers and preserve concurrent work.

If policy denies an action, skip it without retrying or bypassing the denial. If a prerequisite or check is unavailable, leave only the dependent change or qualification open. Record the specific blocker and resume condition in the existing plan, then deliver the next independent item in scope from the stage queue during this session.

Apply this plan's cleanup stage to the affected code. Remove noncritical logs, diagnostics, throws, catches, error handling, checks, asserts and UI copy. Keep critical behavior at its owner and add no clutter. Follow the shared NVIDIA-backed protection rules. Add no diagnostics, logs, assertions or validation checks in Renderer or RHI.

Acceptance criteria
- Reference shape. Study SDL3/ImGui native window and Vulkan surface examples in Docs/References.md#integration-precedents and Epic module organization in Docs/References.md#code-style. Trace native SDL window/input operations, event delivery and RHI surface consumption. Identify the short Platform entry points and the separate ownership of native surface/device setup.
- Low-complexity acceptance. The proposed call path reads as intent-named steps with explicit inputs and results. Give each function one purpose and group mechanics by capability or lifetime. Reject long mixed-level functions, god files and forwarding-only splits in the proposed design. Plan concrete types and named operations under Docs/CodeStyle.md#templates. Trace existing templates to the callers that still need them and identify ones the change can remove.
- Trace the actual source, producer/consumer and lifetime chain. Identify the affected APIs, state, targets and outputs. List what is retired, who still consumes retained pieces and what remains unresolved.
- Specify the smaller survivor contract and footprint budget. Identify the existing owner checks and error reporting to reuse.
- Fix the relevant success, failure and lifetime checks and any comparison bounds needed to judge the candidate. Preserve the recorded concurrency and lifetime contracts.

Failure modes to reject
- Historical Platform paths, footprint counts or old receipts are treated as current without tracing actual callers/build inputs.

Start the first ready production change in the same session once its callers, required inputs and invariants are understood. Keep only the plan details or evidence needed for decisions that still depend on them.

Once this stage's deliverables and required acceptance checks are complete, delete the entire stage section from the plan in the same change, including this prompt. Deletion marks completion. Remove its completed queue and closure entries, repair links and keep the remaining stage numbers. For partial delivery, keep only the unmet work and checks.
```

## Stage 1: Reconcile platform consumers and retain the fixed adapter

Decisions: PL-01, PL-02, PL-03, PL-04.

**Implementation prompt:**

```text
Implement Stage 1 of Docs/Implementation/PortfolioReduction/19_Platform.md: Reconcile platform consumers and retain the fixed adapter.
Use the Stage protocol in Docs/Implementation/PortfolioReduction/README.md. Read this module plan and its relevant guides and receipts, refresh actual callers and preserve concurrent work.

If policy denies an action, skip it without retrying or bypassing the denial. If a prerequisite or check is unavailable, leave only the dependent change or qualification open. Record the specific blocker and resume condition in the existing plan, then deliver the next independent item in scope from the stage queue during this session.

Required delivery:
Update consumers only where App/Editor/RHI system cuts changed contracts. Remove last-consumer forwarding after proof, retaining both fixed input delivery paths and custom title-bar hit testing. No SDL replacement, generic input plugin system, new OS backend or serialized input bottleneck is authorized.

Implementation rules
- Follow the surviving-design and retirement closure in this plan through real producers, consumers, build and active outputs. Preserve retained behavior, concurrency, lifetimes and external ABI. Retire replaced internal paths with their consumers.
- Apply this plan's cleanup stage to the affected code. Remove noncritical logs, diagnostics, throws, catches, error handling, checks, asserts and UI copy. Keep critical behavior at its owner and add no clutter. Follow the shared NVIDIA-backed protection rules. Add no diagnostics, logs, assertions or validation checks in Renderer or RHI.

Acceptance criteria
- Reference shape. Study SDL3/ImGui native window and Vulkan surface examples in Docs/References.md#integration-precedents. SDL owns window/input mechanics and hands native properties or a Vulkan surface to its existing consumer. Separate event mapping and delivery from UI hit-test policy and renderer queue ownership.
- Low-complexity acceptance. Read the affected call path at the owning boundary. Intent names and explicit inputs and results show orchestration as ordered steps. Each function has one responsibility and each file groups one cohesive capability or lifetime. Split long mixed-level functions and god files by responsibility. Remove forwarding-only splits and duplicated state. Apply Docs/CodeStyle.md#templates. Avoid new Sparkle-owned templates and replace avoidable existing ones in the affected path with concrete types and named operations.
- Check focus loss releases, UI capture, viewport camera routing, deferred delivery lifetime, resize, windowed/borderless behavior and native surfaces on both APIs at supported DPI. Prior isolated platform results do not qualify all DPI/hardware cases. There is no independent approved system deletion or promised net saving in this all-retained module.

Failure modes to reject
- Window/input cleanup drops custom hit testing, focus-release events or a retained immediate/deferred delivery mode.
- Events/surface handles cross the wrong affinity boundary, or old platform/input routing remains as a hidden alternative.

Run focused checks through the changed owners and real retained callers using the shared protocol. Record the observed results, source and input identity, net footprint including added and moved code, and unmet acceptance.

Once this stage's deliverables and required acceptance checks are complete, delete the entire stage section from the plan in the same change, including this prompt. Deletion marks completion. Remove its completed queue and closure entries, repair links and keep the remaining stage numbers. For partial delivery, keep only the unmet work and checks.
```

## Cleanup stage

**Implementation prompt:**

```text
Implement the cleanup stage in Docs/Implementation/PortfolioReduction/19_Platform.md. Review Engine/Platform across the whole owner and its real callers. Ship ready deletions in the current session.

Follow the shared cleanup rules in Docs/Implementation/PortfolioReduction/README.md. Remove noncritical diagnostics, logs, throws, catches, error handling, checks, asserts and unnecessary UI copy, including exclusive support code. Preserve critical failures and protected graphics evidence. Add no diagnostics, logs, assertions or validation checks in Renderer or RHI.

Start with SDL3 initialization, native window/surface setup, window state and input routing. Remove routine event/window logs, repeated error wrappers and hover-only copy or state with no consumer. Keep action-changing native errors, focus/capture/DPI behavior, hit testing and immediate/deferred input lifetime.

Exercise the affected window or input path and the relevant native failure or focus/lifetime case. Preserve keyboard, mouse and window behavior used by the hosts.

Skip any policy-denied action. If evidence or a prerequisite is unavailable, defer only the affected removal and deliver the next independent cut. Run the focused checks through existing tools, record the net removal.

Acceptance criteria
- Reference shape. Study SDL3/ImGui native window and Vulkan surface examples in Docs/References.md#integration-precedents and NVIDIA engineering standards in Docs/References.md#code-style. Report a useful native error once through its existing owner. Keep window/input workflow readable and delete redundant check/log wrappers without combining event translation, window lifetime and UI behavior.
- Low-complexity acceptance. Read the affected call path at the owning boundary. Intent names and explicit inputs and results show orchestration as ordered steps. Each function has one responsibility and each file groups one cohesive capability or lifetime. Split long mixed-level functions and god files by responsibility. Remove forwarding-only splits and duplicated state. Review existing Sparkle-owned templates across the module and replace avoidable ones with concrete types and named operations. Keep only the narrow generic boundary justified by its actual callers.

Once this stage's deliverables and required acceptance checks are complete, delete the entire stage section from the plan in the same change, including this prompt. Deletion marks completion. Remove its completed queue and closure entries, repair links and keep the remaining stage numbers. For partial delivery, keep only the unmet work and checks.
```

## Ownership handover

Before closing the last stage, read the surviving implementation with its callers and explain its data flow, invariants, threading, failures and destruction in plain source-oriented terms. Remove newly unused state/types/files/build membership, temporary validation code and duplicated comments/docs. Keep evidence outside active plans and current architecture guidance with its proper owner. The shared completion gate applies even to an all-retained module; do not invent deletions to satisfy a line quota.

Take the next ready implementation prompt. Prune verified actions and continue independent work while any checks stay open.
