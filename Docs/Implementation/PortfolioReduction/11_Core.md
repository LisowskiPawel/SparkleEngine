# Core: staged reduction plan

[Execution order and shared delivery rules](README.md) | [Closed scope record](../PortfolioScopeDecisions.md) | [Engineering](../../Engineering.md)

Remaining work covers product-root ownership and the final Core caller checks. Use the [shared stage protocol](README.md#stage-protocol).

**Execution order: 11 of 21 (first focused visit).** Start with Stages 0 and 2 in Wave 4. Resume Stage 3 in Wave 7 after Application and final root/DLL consumers. Use the [stage queue](README.md#suggested-execution-order) for ready work. Dominant owners can change this module earlier as part of an owned change.

## Outcome and ownership

Keep neutral mechanisms and make product layout authority small and explicit.

**Retain:** CVar execution, category logging, events/subscriptions, child-process supervision, path containment/publication, UTF-8/JSON/hash mechanisms and their concurrency/lifetime contracts.

**Target flow:** Host/product composition selects roots -> neutral Core values/mechanisms validate and operate -> domain owners interpret products/results. Core has no Editor/Renderer dependency.

Dominant execution owner for: CO-01, CO-02, CO-03, CO-04, CO-05, CO-06. Cross-module deletion/refactoring is authorized for this owner's complete system; keep touched module dependency/lifetime rules.

## Adapt the surviving design

- **Product policy leaves Core:** composition supplies the selected product/workspace roots once. Core validates explicit paths and provides neutral filesystem/process/publication mechanisms; remove competing discovery caches, project selection and forwarding APIs from consumers. Keep a single authority without a new global service locator.
- **Narrow actual mechanisms:** reshape callers around explicit inputs and results and existing retained library facilities. Keep logging/CVar/event/process ownership and concurrency boundaries cohesive; remove a wrapper or duplicate store only when the full caller chain no longer needs its invariant. No broad rewrite of retained foundation contracts is authorized by this stage.

**Structural acceptance:** trace Launcher, host and tool startup to the same root authority, including explicit overrides, missing paths, containment and DLL callers. Show no upward Core dependency or hidden duplicated roots. Moving discovery elsewhere unchanged or scattering fixed paths through callers fails.

**References used in the stages.** [Code organization examples](../../References.md#code-style), [Integration precedents](../../References.md#integration-precedents). Each prompt identifies the counterpart and the local source shape to accept.

Apply the [shared before/after design gate](README.md#reshape-the-surviving-design) within the existing owning stages; these requirements do not authorize additional feature cuts.

## Footprint and reduction obligation

The [frozen baseline](README.md#footprint-and-size-targets) counted **127 files / 7,278 physical code/script lines**. CO-06 covers a measured containing scope of **23 files / 1,128 lines**. Count the full replacement and its callers against that scope.

## Named retirement closure

These are source-audit seeds for the owning stages, including indirect code/build/data paths. Follow the shared last-consumer fixed-point procedure; names alone are not a blind delete list. Refresh actual callers before editing. Remove a closure row only when its owning stage is verified complete; split a partially delivered row rather than retain a completed diary. Full third-party runtime/build removals require their own last-consumer proof.

| Decision / owning stage | Direct system and secondary retirement to close | Protected surviving consumers / boundary |
| --- | --- | --- |
| CO-06; stage 2 | Duplicate Core-owned product/layout discovery. Close engine/project/cooked root scans, product-selection defaults, mirrored root records, forwarding API/global mutable state and tool/runtime callers after composition supplies one small authority. | Neutral containment/filesystem/publication and one source/package layout contract; relocated runtime and concurrent immutable roots. |

## Stage 0: freeze the actual responsibility and smaller target

Trace engine/project/cooked-root discovery to host startup, Launcher, tools, resource resolution and relocated package consumers. Separate portable byte/path mechanisms from Showcase-specific selection. Count the proposed smaller API, retained storage and host composition before approving a move; relocating the same 969 lines is not a win.

Start at these current sources (entry/retirement seeds, not a blind delete list):

- [Engine/Core/Public/Paths/FileSystemPaths.h](../../../Engine/Core/Public/Paths/FileSystemPaths.h)
- [Engine/Core/Private/Paths](../../../Engine/Core/Private/Paths)
- [Engine/Core/Private/Process](../../../Engine/Core/Private/Process)

**Implementation prompt:**

```text
Prepare Stage 0 of Docs/Implementation/PortfolioReduction/11_Core.md: freeze the actual responsibility and smaller target.
Use the Stage protocol in Docs/Implementation/PortfolioReduction/README.md. Read this module plan and its relevant guides and receipts, refresh actual callers and preserve concurrent work.

If policy denies an action, skip it without retrying or bypassing the denial. If a prerequisite or check is unavailable, leave only the dependent change or qualification open. Record the specific blocker and resume condition in the existing plan, then deliver the next independent item in scope from the stage queue during this session.

Apply this plan's cleanup stage to the affected code. Remove noncritical logs, diagnostics, throws, catches, error handling, checks, asserts and UI copy. Keep critical behavior at its owner and add no clutter. Follow the shared NVIDIA-backed protection rules. Add no diagnostics, logs, assertions or validation checks in Renderer or RHI.

Acceptance criteria
- Reference shape. Study Epic module organization in Docs/References.md#code-style. Map composition, root values and neutral filesystem/process primitives. Keep product discovery outside neutral mechanisms and each proposed function focused on one invariant or operation.
- Low-complexity acceptance. The proposed call path reads as intent-named steps with explicit inputs and results. Give each function one purpose and group mechanics by capability or lifetime. Reject long mixed-level functions, god files and forwarding-only splits in the proposed design. Plan concrete types and named operations under Docs/CodeStyle.md#templates. Trace existing templates to the callers that still need them and identify ones the change can remove.
- Trace the actual source, producer/consumer and lifetime chain. Identify the affected APIs, state, targets and outputs. List what is retired, who still consumes retained pieces and what remains unresolved.
- Specify the smaller survivor contract and footprint budget. Identify the existing owner checks and error reporting to reuse.
- Fix the relevant success, failure and lifetime checks and any comparison bounds needed to judge the candidate. Preserve the recorded concurrency and lifetime contracts.

Failure modes to reject
- Historical Core paths, footprint counts or old receipts are treated as current without tracing actual callers/build inputs.

Start the first ready production change in the same session once its callers, required inputs and invariants are understood. Keep only the plan details or evidence needed for decisions that still depend on them.

Once this stage's deliverables and required acceptance checks are complete, delete the entire stage section from the plan in the same change, including this prompt. Deletion marks completion. Remove its completed queue and closure entries, repair links and keep the remaining stage numbers. For partial delivery, keep only the unmet work and checks.
```

## Stage 2: Replace product-root discovery with one bounded authority

Decisions: CO-06.

**Implementation prompt:**

```text
Implement Stage 2 of Docs/Implementation/PortfolioReduction/11_Core.md: Replace product-root discovery with one bounded authority.
Use the Stage protocol in Docs/Implementation/PortfolioReduction/README.md. Read this module plan and its relevant guides and receipts, refresh actual callers and preserve concurrent work.

If policy denies an action, skip it without retrying or bypassing the denial. If a prerequisite or check is unavailable, leave only the dependent change or qualification open. Record the specific blocker and resume condition in the existing plan, then deliver the next independent item in scope from the stage queue during this session.

Required delivery:
With ToolSupport/host composition, pass the minimum explicit engine/Showcase/cooked roots to actual consumers or retain a smaller existing root owner. Remove duplicate discovery/project scans and forwarding state. Keep one layout contract for source and extracted products, no universal path service or per-module mirrored roots. Do not delete Core primitives merely because policy moves.

Implementation rules
- Follow the surviving-design and retirement closure in this plan through real producers, consumers, build and active outputs. Preserve retained behavior, concurrency, lifetimes and external ABI. Retire replaced internal paths with their consumers.
- Apply this plan's cleanup stage to the affected code. Remove noncritical logs, diagnostics, throws, catches, error handling, checks, asserts and UI copy. Keep critical behavior at its owner and add no clutter. Follow the shared NVIDIA-backed protection rules. Add no diagnostics, logs, assertions or validation checks in Renderer or RHI.

Acceptance criteria
- Reference shape. Study Epic module organization in Docs/References.md#code-style and Donut dependency composition and NVRHI build in Docs/References.md#integration-precedents. Pass one small root contract from real host composition to neutral Core owners and actual consumers. Keep publication/containment independent of selection and delete rediscovery, mirrors and forwarding accessors.
- Low-complexity acceptance. Read the affected call path at the owning boundary. Intent names and explicit inputs and results show orchestration as ordered steps. Each function has one responsibility and each file groups one cohesive capability or lifetime. Split long mixed-level functions and god files by responsibility. Remove forwarding-only splits and duplicated state. Apply Docs/CodeStyle.md#templates. Avoid new Sparkle-owned templates and replace avoidable existing ones in the affected path with concrete types and named operations.
- Before retiring the old path, demonstrate fewer APIs/state/lines across Core plus new composition/callers. Relocated Launcher/Editor/Game, tools, content reads and path overrides resolve correctly without source prerequisites for reviewer runs. Concurrent readers see initialized immutable roots; initialization is not a global hot-path lock.

Failure modes to reject
- Root policy is merely moved with the same code/state, or two discovery authorities survive.
- Relocated products require source/project discovery, or parallel readers observe uninitialized/changing roots.

Run focused checks through the changed owners and real retained callers using the shared protocol. Record the observed results, source and input identity, net footprint including added and moved code, and unmet acceptance.

Once this stage's deliverables and required acceptance checks are complete, delete the entire stage section from the plan in the same change, including this prompt. Deletion marks completion. Remove its completed queue and closure entries, repair links and keep the remaining stage numbers. For partial delivery, keep only the unmet work and checks.
```

## Stage 3: Close neutral contract and DLL caller checks

Decisions: CO-01, CO-02, CO-03, CO-04.

**Implementation prompt:**

```text
Implement Stage 3 of Docs/Implementation/PortfolioReduction/11_Core.md: Close neutral contract and DLL caller checks.
Use the Stage protocol in Docs/Implementation/PortfolioReduction/README.md. Read this module plan and its relevant guides and receipts, refresh actual callers and preserve concurrent work.

If policy denies an action, skip it without retrying or bypassing the denial. If a prerequisite or check is unavailable, leave only the dependent change or qualification open. Record the specific blocker and resume condition in the existing plan, then deliver the next independent item in scope from the stage queue during this session.

Required delivery:
Apply Editor console-completion and Launcher history/incident removals only through their owning stages. Remove genuinely unconsumed helpers and keep readable neutral contracts; preserve process cancellation/settlement, file publication guards and category logger behavior across DLL boundaries.

Implementation rules
- Follow the surviving-design and retirement closure in this plan through real producers, consumers, build and active outputs. Preserve retained behavior, concurrency, lifetimes and external ABI. Retire replaced internal paths with their consumers.
- Apply this plan's cleanup stage to the affected code. Remove noncritical logs, diagnostics, throws, catches, error handling, checks, asserts and UI copy. Keep critical behavior at its owner and add no clutter. Follow the shared NVIDIA-backed protection rules. Add no diagnostics, logs, assertions or validation checks in Renderer or RHI.

Acceptance criteria
- Reference shape. Study Epic module organization in Docs/References.md#code-style. Keep the public value or operation needed by each real DLL caller and the implementation under its invariant owner. Trace process and publication failure behavior without spanning unrelated mechanisms in one file.
- Low-complexity acceptance. Read the affected call path at the owning boundary. Intent names and explicit inputs and results show orchestration as ordered steps. Each function has one responsibility and each file groups one cohesive capability or lifetime. Split long mixed-level functions and god files by responsibility. Remove forwarding-only splits and duplicated state. Apply Docs/CodeStyle.md#templates. Avoid new Sparkle-owned templates and replace avoidable existing ones in the affected path with concrete types and named operations.
- Exercise a real DLL consumer, UTF-8/error paths and child failure/cancellation/output draining. Failed cooker publication preserves accepted files. No duplicate roots/event/log/process infrastructure survives under new names.

Failure modes to reject
- A real DLL consumer loses exports, logger state or process completion/error behavior.
- Readers release publication guards too early, or cancellation frees process/worker arguments before settlement.

Run focused checks through the changed owners and real retained callers using the shared protocol. Record the observed results, source and input identity, net footprint including added and moved code, and unmet acceptance.

Once this stage's deliverables and required acceptance checks are complete, delete the entire stage section from the plan in the same change, including this prompt. Deletion marks completion. Remove its completed queue and closure entries, repair links and keep the remaining stage numbers. For partial delivery, keep only the unmet work and checks.
```

## Cleanup stage

**Implementation prompt:**

```text
Implement the cleanup stage in Docs/Implementation/PortfolioReduction/11_Core.md. Review Engine/Core across the whole owner and its real callers. Ship ready deletions in the current session.

Follow the shared cleanup rules in Docs/Implementation/PortfolioReduction/README.md. Remove noncritical diagnostics, logs, throws, catches, error handling, checks, asserts and unnecessary UI copy, including exclusive support code. Preserve critical failures and protected graphics evidence. Add no diagnostics, logs, assertions or validation checks in Renderer or RHI.

Start with logger bootstrap and sinks, process/output ownership, paths, files and public error helpers. Remove dead log categories and formatters, duplicate path/input checks and catch-and-rethrow wrappers. Keep the shared sink and result mechanisms needed by retained consumers, real native failure context, containment, cancellation and atomic publication.

Run the affected Core owner through an actual consumer. Confirm the changed failure and lifetime or publication behavior, including a DLL consumer when the changed interface requires one.

Skip any policy-denied action. If evidence or a prerequisite is unavailable, defer only the affected removal and deliver the next independent cut. Run the focused checks through existing tools, record the net removal.

Acceptance criteria
- Reference shape. Study NVIDIA engineering standards and Epic module organization in Docs/References.md#code-style. Route errors through the process/file/path owner and retain sink ownership. Cut dead categories or redundant wrappers while keeping synchronization, lifetime and error ownership clear from narrow signatures.
- Low-complexity acceptance. Read the affected call path at the owning boundary. Intent names and explicit inputs and results show orchestration as ordered steps. Each function has one responsibility and each file groups one cohesive capability or lifetime. Split long mixed-level functions and god files by responsibility. Remove forwarding-only splits and duplicated state. Review existing Sparkle-owned templates across the module and replace avoidable ones with concrete types and named operations. Keep only the narrow generic boundary justified by its actual callers. Start with numeric parsing, JSON admission and binary I/O helpers. Trace real instantiations and preserve event lifetime and checked I/O while narrowing the generic surface.

Once this stage's deliverables and required acceptance checks are complete, delete the entire stage section from the plan in the same change, including this prompt. Deletion marks completion. Remove its completed queue and closure entries, repair links and keep the remaining stage numbers. For partial delivery, keep only the unmet work and checks.
```

## Ownership handover

Before closing the last stage, read the surviving implementation with its callers and explain its data flow, invariants, threading, failures and destruction in plain source-oriented terms. Remove newly unused state/types/files/build membership, temporary validation code and duplicated comments/docs. Keep evidence outside active plans and current architecture guidance with its proper owner. The shared completion gate applies even to an all-retained module; do not invent deletions to satisfy a line quota.

Take the next ready implementation prompt. Prune verified actions and continue independent work while any checks stay open.
