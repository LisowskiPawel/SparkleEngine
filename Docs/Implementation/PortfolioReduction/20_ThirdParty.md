# Third-party integration maintenance: staged reduction plan

[Execution order and shared delivery rules](README.md) | [Closed scope record](../PortfolioScopeDecisions.md) | [Engineering](../../Engineering.md)

Status: planned, source inspected on 25 November 2026 at `039d7b802` with the current documentation working tree. No stage is delivered by writing this plan. The [shared stage protocol](README.md#stage-protocol) applies without duplication here; remove each verified stage in the delivery change.

**Execution order: 20 of 21 (first focused visit).** Start: Stages 0-2 in Wave 8 after BuildPackaging stages 2-3. Resume / dependency: Do not retire a patch/library before its real callers disappear; finish before the final package gate. Use the [stage queue](README.md#suggested-execution-order) for ready work. Dominant owners can change this module earlier as part of an owned change.

## Outcome and ownership

Retain production libraries and necessary maintained behavior while retiring only exclusive patches/dependencies after real consumers disappear.

**Retain:** Selected logging/JSON/process/tasks/window/UI/allocation/import/animation/shader libraries and required patches. Keep enkiTS parallel scheduling/settlement behavior and pinned Slang source/debug fixes until equivalent behavior is verified.

**Target flow:** Pinned dependency/patch identity -> compiled binding and narrow integration -> actual retained consumer -> runtime/build/notice closure.

Dominant execution owner for: TP-01, TP-02, TP-03, TP-04.

Delegated complete systems: TP-05 -> [RHI](06_RHI.md). Cross-module deletion/refactoring is authorized for this owner's complete system; keep touched module dependency/lifetime rules.

## Adapt the surviving design

- **Binding follows real use:** after native enkiTS users are migrated and PTLAS/PLY/runtime-Ozz edges close with their dominant owners, narrow dependency recipes, patches, compile bindings and SDK staging to the actual retained consumers. Keep libraries and required patches selected for retention; upstream API reuse replaces duplicate first-party mechanics only when the full path is smaller and qualified.
- **Keep per-library semantics:** maintain explicit include/link/export, allocator/context and source/debug identity boundaries across DLLs. Retire only unused enkiTS extension hunks after consumer and native-equivalence proof; do not replace the scheduler or drop required concurrency/settlement behavior. Ozz offline remains a cook dependency; Assimp remains required for FBX.

**Structural acceptance:** map every changed dependency/patch hunk to a native consumer and build/runtime/notice contribution, then verify the changed ABI and threaded lifecycle. A recipe retained solely for a retired system, blanket static/linkage rule or locally duplicated supported library mechanism without a required contract fails.

**References used in the stages.** [Integration precedents](../../References.md#integration-precedents), [Code organization examples](../../References.md#code-style). Each prompt identifies the counterpart and the local source shape to accept.

Apply the [shared before/after design gate](README.md#reshape-the-surviving-design) within the existing owning stages; these requirements do not authorize additional feature cuts.

## Footprint and reduction obligation

Containing module baseline: **33 files / 1,078 physical code/script lines**. Assigned cross-module whole-file retirement candidates: **0 files / 0 lines**; assigned shared spans: **0 lines in 0 files**. These are unique allocations from the [ledger](README.md#footprint-and-size-targets), not a guaranteed net diff. Required replacements/callers, moved code and new retained behavior are accounted there. Data-only changes do not count as native code savings.

Measured containing scopes that need a smaller replacement (overlapping; **not deletable totals**):

| Decision | Existing shared/replacement scope |
| --- | --- |
| TP-03 | 3 files / 790 lines |

## Named retirement closure

These are source-audit seeds for the owning stages, including indirect code/build/data paths. Follow the shared last-consumer fixed-point procedure; names alone are not a blind delete list. Refresh actual callers before editing. Remove a closure row only when its owning stage is verified complete; split a partially delivered row rather than retain a completed diary. Full third-party runtime/build removals require their own last-consumer proof.

| Decision / owning stage | Direct system and secondary retirement to close | Protected surviving consumers / boundary |
| --- | --- | --- |
| TP-03; stage 1 | Unused maintained enkiTS extensions. After all domain cuts, trace patch hunks/native ABI declarations, exported bindings, RuntimeSource required-source/hash admission and fork recipes. Prune only hunks without a live owner or a proven smaller equivalent; update qualified patch/source bytes. | Native task graph/ranges, failure/cancel/settlement, external registration and parallel frame/load/Launcher/texture work; entire scheduler/fork is not an assumed saving. |

## Stage 0: freeze the actual responsibility and smaller target

Trace all seven maintained patches to live consumers and the actual installed/prepared compiler bytes. Do not infer a patch is redundant from absence of .slang assets. Separate scheduler extensions from native jobs/lifetime semantics and dependency ABI/global/allocator behavior across DLLs. NVAPI retirement is owned only by RHI stage 2.

Start at these current sources (entry/retirement seeds, not a blind delete list):

- [ThirdParty/enkits/RuntimeSource.cmake](../../../ThirdParty/enkits/RuntimeSource.cmake)
- [ThirdParty/enkits/Patches/enkiTS-sparkle-runtime.patch](../../../ThirdParty/enkits/Patches/enkiTS-sparkle-runtime.patch)
- [ThirdParty/slang/Patches/SlangDebugInformationFormat.patch](../../../ThirdParty/slang/Patches/SlangDebugInformationFormat.patch)
- [ThirdParty/slang/Patches/SlangLoopSourceLocations.patch](../../../ThirdParty/slang/Patches/SlangLoopSourceLocations.patch)
- [ThirdParty/README.md](../../../ThirdParty/README.md)

**Implementation prompt:**

```text
Prepare Stage 0 of Docs/Implementation/PortfolioReduction/20_ThirdParty.md: freeze the actual responsibility and smaller target.
Use the Stage protocol in Docs/Implementation/PortfolioReduction/README.md. Read this module plan and its relevant guides and receipts, refresh actual callers and preserve concurrent work.

If policy denies an action, skip it without retrying or bypassing the denial. If a prerequisite or check is unavailable, leave only the dependent change or qualification open. Record the specific blocker and resume condition in the existing plan, then deliver the next independent item in scope from the stage queue during this session.

Apply this plan's cleanup stage to the affected code. Remove noncritical logs, diagnostics, throws, catches, error handling, checks, asserts and UI copy. Keep critical behavior at its owner and add no clutter. Follow the shared NVIDIA-backed protection rules. Add no diagnostics, logs, assertions or validation checks in Renderer or RHI.

Acceptance criteria
- Reference shape. Study Donut dependency composition and NVRHI build in Docs/References.md#integration-precedents and Epic module organization in Docs/References.md#code-style. Map one pinned recipe or patch to consuming targets, bindings and deployment. Keep acquisition and backend integration separate and identify the transitive consumers of every candidate cut.
- Low-complexity acceptance. The proposed call path reads as intent-named steps with explicit inputs and results. Give each function one purpose and group mechanics by capability or lifetime. Reject long mixed-level functions, god files and forwarding-only splits in the proposed design. Plan concrete types and named operations under Docs/CodeStyle.md#templates. Trace existing templates to the callers that still need them and identify ones the change can remove.
- Trace the actual source, producer/consumer and lifetime chain. Identify the affected APIs, state, targets and outputs. List what is retired, who still consumes retained pieces and what remains unresolved.
- Specify the smaller survivor contract and footprint budget. Identify the existing owner checks and error reporting to reuse.
- Fix the relevant success, failure and lifetime checks and any comparison bounds needed to judge the candidate. Preserve the recorded concurrency and lifetime contracts.

Failure modes to reject
- Historical ThirdParty paths, footprint counts or old receipts are treated as current without tracing actual callers/build inputs.

Start the first ready production change in the same session once its callers, required inputs and invariants are understood. Keep only the plan details or evidence needed for decisions that still depend on them.

Once this stage's deliverables and required acceptance checks are complete, delete the entire stage section from the plan in the same change, including this prompt. Deletion marks completion. Remove its completed queue and closure entries, repair links and keep the remaining stage numbers. For partial delivery, keep only the unmet work and checks.
```

## Stage 1: Retire only unused enkiTS extensions after consumers vanish

Decisions: TP-03.

**Implementation prompt:**

```text
Implement Stage 1 of Docs/Implementation/PortfolioReduction/20_ThirdParty.md: Retire only unused enkiTS extensions after consumers vanish.
Use the Stage protocol in Docs/Implementation/PortfolioReduction/README.md. Read this module plan and its relevant guides and receipts, refresh actual callers and preserve concurrent work.

If policy denies an action, skip it without retrying or bypassing the denial. If a prerequisite or check is unavailable, leave only the dependent change or qualification open. Record the specific blocker and resume condition in the existing plan, then deliver the next independent item in scope from the stage queue during this session.

Required delivery:
After GameFramework/Launcher/frame owners narrow their state, audit each maintained extension against all remaining calls. Remove only an extension with no retained consumer or a smaller verified native equivalent, then update patch/source hashes and recipe validation. Keep ranges, dependencies, cancellation/failure propagation, task argument ownership, external-thread registration and physical completion. No scheduler replacement or thread-pool collapse is approved.

Implementation rules
- Follow the surviving-design and retirement closure in this plan through real producers, consumers, build and active outputs. Preserve retained behavior, concurrency, lifetimes and external ABI. Retire replaced internal paths with their consumers.
- Apply this plan's cleanup stage to the affected code. Remove noncritical logs, diagnostics, throws, catches, error handling, checks, asserts and UI copy. Keep critical behavior at its owner and add no clutter. Follow the shared NVIDIA-backed protection rules. Add no diagnostics, logs, assertions or validation checks in Renderer or RHI.

Acceptance criteria
- Reference shape. Study enkiTS C task scheduler API in Docs/References.md#integration-precedents. Compare each patch entry with the pinned range/dependency/wait interface and actual Sparkle callers. Remove only unused extensions or proven native equivalents and preserve domain cancellation and physical settlement in their owners.
- Low-complexity acceptance. Read the affected call path at the owning boundary. Intent names and explicit inputs and results show orchestration as ordered steps. Each function has one responsibility and each file groups one cohesive capability or lifetime. Split long mixed-level functions and god files by responsibility. Remove forwarding-only splits and duplicated state. Apply Docs/CodeStyle.md#templates. Avoid new Sparkle-owned templates and replace avoidable existing ones in the affected path with concrete types and named operations.
- Real Launcher, scene-load, parallel world/render and shutdown consumers pass capacity/settlement/cancel checks. Patch reapplication/source qualification works from clean prepared dependency source. No unaccounted worker, dangling native argument or added global scheduling lock; entire fork saving is not claimed.

Failure modes to reject
- An extension is removed by patch size rather than live consumers, or source/patch hashes are no longer qualified.
- Task argument lifetime, external-thread registration, cancellation/settlement or parallel scheduling contracts break.

Run focused checks through the changed owners and real retained callers using the shared protocol. Record the observed results, source and input identity, net footprint including added and moved code, and unmet acceptance.

Once this stage's deliverables and required acceptance checks are complete, delete the entire stage section from the plan in the same change, including this prompt. Deletion marks completion. Remove its completed queue and closure entries, repair links and keep the remaining stage numbers. For partial delivery, keep only the unmet work and checks.
```

## Stage 2: Close retained dependency/patch/ABI inventory

Decisions: TP-01, TP-02, TP-04.

**Implementation prompt:**

```text
Implement Stage 2 of Docs/Implementation/PortfolioReduction/20_ThirdParty.md: Close retained dependency/patch/ABI inventory.
Use the Stage protocol in Docs/Implementation/PortfolioReduction/README.md. Read this module plan and its relevant guides and receipts, refresh actual callers and preserve concurrent work.

If policy denies an action, skip it without retrying or bypassing the denial. If a prerequisite or check is unavailable, leave only the dependent change or qualification open. Record the specific blocker and resume condition in the existing plan, then deliver the next independent item in scope from the stage queue during this session.

Required delivery:
Keep required patches/forks, including Slang debug/source fixes, while pruning only dependencies whose owning system closes last-consumer removal. Check recipes/bindings/notices and conditional DLL runtime/allocator/global requirements; do not impose one static/shared rule on every vendor. Do not add new SDK algorithms as part of cleanup.

Implementation rules
- Follow the surviving-design and retirement closure in this plan through real producers, consumers, build and active outputs. Preserve retained behavior, concurrency, lifetimes and external ABI. Retire replaced internal paths with their consumers.
- Apply this plan's cleanup stage to the affected code. Remove noncritical logs, diagnostics, throws, catches, error handling, checks, asserts and UI copy. Keep critical behavior at its owner and add no clutter. Follow the shared NVIDIA-backed protection rules. Add no diagnostics, logs, assertions or validation checks in Renderer or RHI.

Acceptance criteria
- Reference shape. Study Donut dependency composition and NVRHI build alongside Slang session and reflection APIs in Docs/References.md#integration-precedents. Keep pins/patches with their dependency and bindings/export/debug identity at the consuming target. Trace shared-library and runtime use before deleting a recipe or introducing another general integration layer.
- Low-complexity acceptance. Read the affected call path at the owning boundary. Intent names and explicit inputs and results show orchestration as ordered steps. Each function has one responsibility and each file groups one cohesive capability or lifetime. Split long mixed-level functions and god files by responsibility. Remove forwarding-only splits and duplicated state. Apply Docs/CodeStyle.md#templates. Avoid new Sparkle-owned templates and replace avoidable existing ones in the affected path with concrete types and named operations.
- Prepared source/patch bytes and actual runtime DLL inputs are identified for the selected toolchain. Slang symbols/source and native diagnostic exports are usable; independent library tests are not a substitute for Sparkle integration. Required libraries remain attributed and removal savings are credited to the system owner once.

Failure modes to reject
- A required Slang/allocator/global/ABI patch is dropped without equivalent integration evidence.
- A blanket static/shared policy or dependency purge breaks real DLL/runtime/debug consumers or attribution.

Run focused checks through the changed owners and real retained callers using the shared protocol. Record the observed results, source and input identity, net footprint including added and moved code, and unmet acceptance.

Once this stage's deliverables and required acceptance checks are complete, delete the entire stage section from the plan in the same change, including this prompt. Deletion marks completion. Remove its completed queue and closure entries, repair links and keep the remaining stage numbers. For partial delivery, keep only the unmet work and checks.
```

## Cleanup stage

**Implementation prompt:**

```text
Implement the cleanup stage in Docs/Implementation/PortfolioReduction/20_ThirdParty.md. Review ThirdParty recipes, first-party bindings and maintained patches across the whole owner and its real callers. Ship ready deletions in the current session.

Follow the shared cleanup rules in Docs/Implementation/PortfolioReduction/README.md. Remove noncritical diagnostics, logs, throws, catches, error handling, checks, asserts and unnecessary UI copy, including exclusive support code. Preserve critical failures and protected graphics evidence. Add no diagnostics, logs, assertions or validation checks in Renderer or RHI.

Start with first-party dependency discovery, admission, adapters and patches. Remove repeated acquire/build messages, duplicate diagnostics at integration boundaries and patch hunks used only for disabled reporting. Check caller and runtime inventory before deleting shared outputs. Preserve attribution, identity, required upstream ABI and native graphics evidence. Leave upstream vendor internals under their dependency owner.

Exercise the affected dependency through a real retained target and confirm one actionable failure. Check runtime payload or shader/debug identity if the integration supplies it.

Skip any policy-denied action. If evidence or a prerequisite is unavailable, defer only the affected removal and deliver the next independent cut. Run the focused checks through existing tools, record the net removal.

Acceptance criteria
- Reference shape. Study Donut dependency composition and NVRHI build in Docs/References.md#integration-precedents and NVIDIA engineering standards in Docs/References.md#code-style. First-party recipes expose selected targets directly, bindings own native mechanics, and each patch has a retained purpose. Remove redundant reporting and guard wrappers without hiding provenance or ABI checks.
- Low-complexity acceptance. Read the affected call path at the owning boundary. Intent names and explicit inputs and results show orchestration as ordered steps. Each function has one responsibility and each file groups one cohesive capability or lifetime. Split long mixed-level functions and god files by responsibility. Remove forwarding-only splits and duplicated state. Review existing Sparkle-owned templates across the module and replace avoidable ones with concrete types and named operations. Keep only the narrow generic boundary justified by its actual callers.

Once this stage's deliverables and required acceptance checks are complete, delete the entire stage section from the plan in the same change, including this prompt. Deletion marks completion. Remove its completed queue and closure entries, repair links and keep the remaining stage numbers. For partial delivery, keep only the unmet work and checks.
```

## Ownership handover

Before closing the last stage, read the surviving implementation with its callers and explain its data flow, invariants, threading, failures and destruction in plain source-oriented terms. Remove newly unused state/types/files/build membership, temporary validation code and duplicated comments/docs. Keep evidence outside active plans and current architecture guidance with its proper owner. The shared completion gate applies even to an all-retained module; do not invent deletions to satisfy a line quota.

Take the next ready implementation prompt. Prune verified actions and continue independent work while any checks stay open.
