# Launcher: staged reduction plan

[Execution order and shared delivery rules](README.md) | [Closed scope record](../PortfolioScopeDecisions.md) | [Engineering](../../Engineering.md)

Status: active. [Shared stage protocol](README.md#stage-protocol) | [Design checkpoint](../../../build/validation/portfolio-reduction/launcher-stage0/REPORT.md) | [Stage 1 closeout](../../../build/validation/portfolio-reduction/launcher-stage1/CLOSEOUT.md) | [Stage 2 evidence](../../../build/validation/portfolio-reduction/launcher-stage2/REPORT.md)

**Execution order: 03 of 21.** Resume Stage 2 in Wave 3 after BuildPackaging Stage 1. Stages 3–4 follow in Wave 6. See the [stage queue](README.md#suggested-execution-order).

## Outcome and ownership

Keep the developer control surface and reviewer Quick Start; remove the machinery that turns ordinary operations into an environment-management product.

**Retain:** Scene browsing/previews, build/cook/sync/clean, CLI automation, configured debugger launch, launch readiness, explicit path overrides, independent concurrent operations and the current visual character. Preserve the four ordered Clean scopes: All; Content; Native compilation artifacts; Third-party compilation artifacts.

**Target flow:** GUI/CLI request -> one typed operation owner -> CMake/tool process or bounded worker work -> actual artifact observation -> UI result. History is not readiness authority.

Dominant execution owner for: LA-01, LA-02, LA-03, LA-05, LA-06, LA-07, LA-08, LA-09, LA-10, LA-11, LA-12, LA-13, LA-14, LA-15, LA-16, LA-19, LA-20, LA-21, LA-22, LA-23, LA-24, LA-25, LA-26, LA-27, LA-28, AP-07, RV-01.

Delegated complete systems: LA-04 -> [BuildPackaging](09_BuildPackaging.md); LA-17 -> [BuildPackaging](09_BuildPackaging.md); LA-18 -> [BuildPackaging](09_BuildPackaging.md). Cross-module deletion/refactoring is authorized for this owner's complete system; keep touched module dependency/lifetime rules.

## Adapt the surviving design

- **Fixed product and build policy:** GUI and CLI create the same typed requests for the selected suite, Showcase, clang-cl and Ninja Multi-Config. Remove obsolete project/compiler/generator choices from request/state models and callers when BuildPackaging delivers that policy; retain six profiles, both APIs and explicit paths. Build/cook orchestration should read as preparation, execution, observation and result, with process/filesystem mechanics owned below it.
- **Artifact facts and Qt:** compute readiness from actual accepted outputs/dependencies, not remembered operations or a replacement history database. Use standard Qt ownership, controls, layouts and models for the retained pages. Model only real operation conflicts; independent jobs remain concurrent. Debug-tool launch hands off without managed incident polling, while native fault collection remains owned by the engine.

**Structural acceptance:** trace one GUI and one CLI build/cook/launch request through the same owner; restart with externally prepared outputs; show the reduced request/state/control-flow inventory and visual parity. A one-option selector, mirrored readiness store or wrapper chain retained only to preserve old call sites fails.

**References used in the stages.** [Native tools and APIs](../../References.md#tools-and-apis), [Integration precedents](../../References.md#integration-precedents), [Windows and Rider build references](../../References.md#windows-build-and-rider-selection), [Code organization examples](../../References.md#code-style). Each prompt identifies the counterpart and the local source shape to accept.

Apply the [shared before/after design gate](README.md#reshape-the-surviving-design) within the existing owning stages; these requirements do not authorize additional feature cuts.

## Footprint and reduction obligation

Current containing scope: **188 files / 17,004 physical code/build-script lines**. Refresh the remaining replacement scopes before implementation. Include replacements, callers and moved code in the net count. [Original allocation](README.md#footprint-and-size-targets) | [Stage 3 activity receipt](../../../build/validation/portfolio-reduction/launcher-stage3/activity/REPORT.md) | [Stage 3 execution receipt](../../../build/validation/portfolio-reduction/launcher-stage3/execution/REPORT.md)

Historical overlapping replacement baselines from 25 November (refresh before each remaining stage; **not deletable totals**):

| Decision | Existing shared/replacement scope |
| --- | --- |
| LA-03 | 35 files / 3,924 lines |
| LA-19 | 5 files / 494 lines |
| LA-24 | 6 files / 778 lines |
| LA-25 | 18 files / 1,773 lines |

## Named retirement closure

These are source-audit seeds for the owning stages, including indirect code/build/data paths. Follow the shared last-consumer fixed-point procedure; names alone are not a blind delete list. Refresh actual callers before editing. Remove a closure row only when its owning stage is verified complete; split a partially delivered row rather than retain a completed diary. Full third-party runtime/build removals require their own last-consumer proof.

| Decision / owning stage | Direct system and secondary retirement to close | Protected surviving consumers / boundary |
| --- | --- | --- |
| LA-15, AP-07; stage 2 | Qualify the retained native fault path on both APIs at the final selected build/shader/SDK/source identity. [Stage 2 receipt](../../../build/validation/portfolio-reduction/launcher-stage2/REPORT.md) | Native input/readiness checks, callbacks, dump/marker sidecars, matched native/shader symbols, bounded collection settlement and explicit debugger launch remain protected. |
| LA-19; stage 3 | Build/State duplicate source-list freshness/signature authority. Trace BuildFilesFreshness, BuildFreshnessSignature, BuildWorkspaceStateFiles and their planner/readiness/cache users. Remove only bookkeeping replaced by native CMake/Ninja dependency/regeneration and minimal incompatible-cache identity. | Actual artifact availability, source/recipe/SDK invalidation and cache incompatibility errors; no history-based readiness. |
| LA-20; stage 3 | Bind incompatible-cache recovery to the selected build identity and explicit Native compilation artifacts Clean scope. | Prerequisite rejection preserves existing outputs and source/download caches. |
| LA-21; stage 3 | Qualify artifact readiness across restart and externally built or cooked outputs. Check selected product, profile, API and level identities with the actual artifact readers. | Active operation presentation, cancellation/settlement and the latest result with its log. |
| LA-24; stage 3 | Per-dependency code-sync selection UI/commands. Remove selection widgets/state, public operation variants and CLI/help aliases; make one enabled pinned-set request. Audit SPARKLE_SYNC_SOURCE_DEPENDENCY and per-recipe/cache helpers by internal consumers before removing any. | Internal bounded parallel per-dependency execution, admitted-source identity/locks, incremental cache reuse and dependency-specific failures. |
| LA-25; stage 4 | Custom Qt wrappers/manual layout and duplicated style/state mechanisms. Follow wrapper types to object ownership, signal wiring, models/delegates, duplicated roles, artwork/font/icon helpers and CMake/deployment components. Remove a helper or Qt component only after the replacement has no remaining use. | Current retained appearance/previews/theme, focus/DPI/accessibility and Qt6::Widgets; this is not wholesale Qt/icon removal. |
| LA-09 / LA-10; stage 3 | Replace the old CleanScope variants and every name/UI/CLI/planner/executor/preview/path mapping with exactly All; Content; Native compilation artifacts; Third-party compilation artifacts, in that order. Audit MaintenanceOperations, MaintenanceOperationPlanner, MaintenanceCleanSteps/CleanExecution/ActionCleanPaths and their state. All is the union of the three selected generated-output scopes; obsolete independent log/workspace-state/source-cache/pristine choices and aliases are not retained. | Preserve containment, exact target reporting, accepted source/settings, required readiness state and concurrent-operation conflict handling. Do not wipe source/download caches or historical evidence as compilation artifacts. |

## Outstanding qualification from earlier UI delivery

Launcher scene-view qualification still requires physical fractional/mixed-DPI, assistive-technology and broader GUI/GPU/profile/capture/package checks. [Bound delivery record](../../../build/validation/launcher-item-views/candidate-20261122/REPORT.md)

## Stage 2: Qualify retained native GPU diagnostics

Decisions: LA-15, AP-07. [Stage 2 qualification status](../../../build/validation/portfolio-reduction/launcher-stage2/CLOSEOUT.md)

- After BuildPackaging Stage 1, identify the final native exe/DLL/PDB, shader export/library, SDK/driver/source and both API candidates. Choose the dedicated opt-in fault reproduction, then demonstrate usable externally readable dump, breadcrumb/marker/native diagnostics and matched shader/debug/symbol data on D3D12 and Vulkan independently. Exercise marker lifetime across command-list reuse/frames in flight and bounded callback/writer completion during loss/shutdown, including the declared failure controls. Record Application/RHI runtime signoff in the same revision-bound receipt.
Prune this stage and its queue and closure entries after native qualification passes. Preserve native callbacks, dump and marker writing, exact launch readiness, bounded collection and explicit configured debugger launch.

**Implementation prompt:**

```text
Continue Launcher Stage 2 native qualification in Docs/Implementation/PortfolioReduction/03_Launcher.md. Use the linked status and the existing Application and RHI diagnostic paths on the selected build. Record the observed checks above, tied to source, binary, shader and environment identity.

If policy denies an action, skip it without retrying or bypassing the denial. If a prerequisite or check is unavailable, leave only the dependent change or qualification open. Record the specific blocker and resume condition in the existing plan, then deliver the next independent item in scope from the stage queue during this session.

Apply this plan's cleanup stage to the affected code. Remove noncritical logs, diagnostics, throws, catches, error handling, checks, asserts and UI copy. Keep critical behavior at its owner and add no clutter. Follow the shared NVIDIA-backed protection rules. Add no diagnostics, logs, assertions or validation checks in Renderer or RHI.

Acceptance criteria
- Reference shape. Study Nsight Aftermath sample trackers in Docs/References.md#tools-and-apis. Trace the explicit diagnostic launch to native collection, then the saved dump and shader sidecar to the external debugger. Launcher owns launch only and never acquires collection, settlement or duplicate incident state.
- Low-complexity acceptance. Trace the delivered call path through its real consumer. Confirm intent-named orchestration, one responsibility per function and cohesive capability or lifetime files. Flag mixed-level functions or god files in the owning stage and keep independent qualification moving. Apply Docs/CodeStyle.md#templates to any code changes. Review avoidable templates with the owning cleanup stage and continue independent verification.

Once this stage's deliverables and required acceptance checks are complete, delete the entire stage section from the plan in the same change, including this prompt. Deletion marks completion. Remove its completed queue and closure entries, repair links and keep the remaining stage numbers. For partial delivery, keep only the unmet work and checks.
```

## Stage 3: Replace build/status bookkeeping with a small execution flow

Decisions: LA-03, LA-09, LA-10, LA-19, LA-20, LA-21, LA-23, LA-24.

**Implementation prompt:**

```text
Implement Stage 3 of Docs/Implementation/PortfolioReduction/03_Launcher.md: Replace build/status bookkeeping with a small execution flow.
Use the Stage protocol in Docs/Implementation/PortfolioReduction/README.md. Read this module plan and its relevant guides and receipts, refresh actual callers and preserve concurrent work.

If policy denies an action, skip it without retrying or bypassing the denial. If a prerequisite or check is unavailable, leave only the dependent change or qualification open. Record the specific blocker and resume condition in the existing plan, then deliver the next independent item in scope from the stage queue during this session.

Required delivery:
Remove duplicate build freshness signatures and file-list scans. Bind selected-toolchain configure, cache recovery and readiness qualification to BuildPackaging Stage 1. Deliver independent Clean and dependency-sync simplifications while the selected build is unavailable. Use one request → configure/build → settlement → observation flow. Let CMake/Ninja own graph invalidation and use the selected compiler, generator, profile and SDK identity to reject incompatible caches. Point recovery at explicit Native compilation artifacts Clean. Retire per-dependency sync selection and sync the enabled pinned set as one request with parallel independent work. Replace the remaining Clean scope mappings with exactly the four approved scopes in order. Use the resolved steps for confirmation and execution. Preserve contained generated-output targets and source/download data. Use actual native, cooked, shader and dependency contracts for readiness.

Implementation rules
- Follow the surviving-design and retirement closure in this plan through real producers, consumers, build and active outputs. Preserve retained behavior, concurrency, lifetimes and external ABI. Retire replaced internal paths with their consumers.
- Apply this plan's cleanup stage to the affected code. Remove noncritical logs, diagnostics, throws, catches, error handling, checks, asserts and UI copy. Keep critical behavior at its owner and add no clutter. Follow the shared NVIDIA-backed protection rules. Add no diagnostics, logs, assertions or validation checks in Renderer or RHI.

Acceptance criteria
- Reference shape. Study CMake output and transitive target rules in Docs/References.md#integration-precedents and CMake generator and Ninja scheduling documentation in Docs/References.md#windows-build-and-rider-selection. Read request, configure/build, physical settlement and artifact observation in order. CMake/Ninja own dependency invalidation, Clean consumes the resolved steps, and the executor has no duplicate freshness scan or bookkeeping file.
- Low-complexity acceptance. Read the affected call path at the owning boundary. Intent names and explicit inputs and results show orchestration as ordered steps. Each function has one responsibility and each file groups one cohesive capability or lifetime. Split long mixed-level functions and god files by responsibility. Remove forwarding-only splits and duplicated state. Apply Docs/CodeStyle.md#templates. Avoid new Sparkle-owned templates and replace avoidable existing ones in the affected path with concrete types and named operations.
- A valid externally built/cooked product is recognized after Launcher restart without operation history. Missing/stale/incomplete products are not ready. Added/removed source and changed SDK/recipe invalidate correctly. Independent jobs overlap; conflicting output writers are ordered. Cancellation joins workers/processes; no history record is needed for correctness. Clean exposes exactly the four approved scopes in order, with no old-scope aliases or accidental source/cache/evidence deletion. LA-03 replacement plus callers must be measurably smaller than its retired responsibility.

Failure modes to reject
- A remembered successful operation marks missing/incomplete/stale artifacts ready.
- A new state/signature database replaces the old one, independent operations serialize, or cancellation fails to settle children.

Run focused checks through the changed owners and real retained callers using the shared protocol. Record the observed results, source and input identity, net footprint including added and moved code, and unmet acceptance.

Once this stage's deliverables and required acceptance checks are complete, delete the entire stage section from the plan in the same change, including this prompt. Deletion marks completion. Remove its completed queue and closure entries, repair links and keep the remaining stage numbers. For partial delivery, keep only the unmet work and checks.
```

## Stage 4: Use Qt ownership directly and close visual/workflow parity

Decisions: LA-25, LA-22, LA-26, LA-27.

**Implementation prompt:**

```text
Implement Stage 4 of Docs/Implementation/PortfolioReduction/03_Launcher.md: Use Qt ownership directly and close visual/workflow parity.
Use the Stage protocol in Docs/Implementation/PortfolioReduction/README.md. Read this module plan and its relevant guides and receipts, refresh actual callers and preserve concurrent work.

If policy denies an action, skip it without retrying or bypassing the denial. If a prerequisite or check is unavailable, leave only the dependent change or qualification open. Record the specific blocker and resume condition in the existing plan, then deliver the next independent item in scope from the stage queue during this session.

Required delivery:
Replace unnecessary wrapper widgets/manual layout/model duplication with standard Qt controls, layouts and existing model/delegate facilities. Retain one compact theme, existing previews and visual hierarchy. Avoid a replacement generic widget/service framework. Keep concurrent operations, scene-ready child handshake and path override contracts; native crash readiness validation remains distinct from post-crash monitoring.

Implementation rules
- Follow the surviving-design and retirement closure in this plan through real producers, consumers, build and active outputs. Preserve retained behavior, concurrency, lifetimes and external ABI. Retire replaced internal paths with their consumers.
- Apply this plan's cleanup stage to the affected code. Remove noncritical logs, diagnostics, throws, catches, error handling, checks, asserts and UI copy. Keep critical behavior at its owner and add no clutter. Follow the shared NVIDIA-backed protection rules. Add no diagnostics, logs, assertions or validation checks in Renderer or RHI.

Acceptance criteria
- Reference shape. Study Qt 6.11 item views in Docs/References.md#integration-precedents. Read view wiring at the widget, supported roles at the model and painting/size at the delegate. Keep operations and readiness outside the UI mechanics and verify no wrapper duplicates Qt layout, focus or selection state.
- Low-complexity acceptance. Read the affected call path at the owning boundary. Intent names and explicit inputs and results show orchestration as ordered steps. Each function has one responsibility and each file groups one cohesive capability or lifetime. Split long mixed-level functions and god files by responsibility. Remove forwarding-only splits and duplicated state. Apply Docs/CodeStyle.md#templates. Avoid new Sparkle-owned templates and replace avoidable existing ones in the affected path with concrete types and named operations.
- Compare retained pages/states at the three DPI settings and exercise keyboard focus/errors. Build/cook/sync/clean and Editor/Game launch work from source and prepared package. No developer SDK absence blocks reviewer runtime readiness; actual scene readiness still detects startup failure. Record final source/API/state/branch reduction and remaining largest files.

Failure modes to reject
- Standard Qt implementation changes selected appearance, previews, focus or supported-DPI states.
- The handshake reports process creation as scene success, or reviewer launch requires development tools.

Run focused checks through the changed owners and real retained callers using the shared protocol. Record the observed results, source and input identity, net footprint including added and moved code, and unmet acceptance.

Once this stage's deliverables and required acceptance checks are complete, delete the entire stage section from the plan in the same change, including this prompt. Deletion marks completion. Remove its completed queue and closure entries, repair links and keep the remaining stage numbers. For partial delivery, keep only the unmet work and checks.
```

## Cleanup stage

**Implementation prompt:**

```text
Implement the cleanup stage in Docs/Implementation/PortfolioReduction/03_Launcher.md. Review Tools/Launcher/SparkleLauncher across the whole owner and its real callers. Ship ready deletions in the current session.

Follow the shared cleanup rules in Docs/Implementation/PortfolioReduction/README.md. Remove noncritical diagnostics, logs, throws, catches, error handling, checks, asserts and unnecessary UI copy, including exclusive support code. Preserve critical failures and protected graphics evidence. Add no diagnostics, logs, assertions or validation checks in Renderer or RHI.

Start with Quick Start, scene cards, workspace setup, Clean, activity and operation results. Cut repeated help and hover copy, hidden labels with no functional consumer, duplicate status and log mirrors, and hover-only state used solely by removed text. Keep keyboard/focus behavior, accessible names, readiness, machine-readable progress, the scope and consequence of destructive operations, and a single actionable failure.

Exercise the changed GUI and CLI entry points. Check readiness or operation completion and a failure. For Clean copy, check that the user can still tell what will be removed before running it.

Skip any policy-denied action. If evidence or a prerequisite is unavailable, defer only the affected removal and deliver the next independent cut. Run the focused checks through existing tools, record the net removal.

Acceptance criteria
- Reference shape. Study Qt 6.11 item views in Docs/References.md#integration-precedents and NVIDIA engineering standards in Docs/References.md#code-style. Keep actionable copy with the widget or its delegate and progress/failure with the operation result. Delete duplicate tooltip/hidden copy state while the view preserves focus, accessibility and existing visual hierarchy.
- Low-complexity acceptance. Read the affected call path at the owning boundary. Intent names and explicit inputs and results show orchestration as ordered steps. Each function has one responsibility and each file groups one cohesive capability or lifetime. Split long mixed-level functions and god files by responsibility. Remove forwarding-only splits and duplicated state. Review existing Sparkle-owned templates across the module and replace avoidable ones with concrete types and named operations. Keep only the narrow generic boundary justified by its actual callers.

Once this stage's deliverables and required acceptance checks are complete, delete the entire stage section from the plan in the same change, including this prompt. Deletion marks completion. Remove its completed queue and closure entries, repair links and keep the remaining stage numbers. For partial delivery, keep only the unmet work and checks.
```

## Ownership handover

Before closing the last stage, read the surviving implementation with its callers and explain its data flow, invariants, threading, failures and destruction in plain source-oriented terms. Remove newly unused state/types/files/build membership, temporary validation code and duplicated comments/docs. Keep evidence outside active plans and current architecture guidance with its proper owner. The shared completion gate applies even to an all-retained module; do not invent deletions to satisfy a line quota.

Take the next ready implementation prompt. Prune verified actions and continue independent work while any checks stay open.
