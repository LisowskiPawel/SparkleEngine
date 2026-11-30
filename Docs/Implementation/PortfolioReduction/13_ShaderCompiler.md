# ShaderCompiler: staged reduction plan

[Execution order and shared delivery rules](README.md) | [Closed scope record](../PortfolioScopeDecisions.md) | [Engineering](../../Engineering.md)

Status: planned, source inspected on 25 November 2026 at `039d7b802` with the current documentation working tree. No stage is delivered by writing this plan. The [shared stage protocol](README.md#stage-protocol) applies without duplication here; remove each verified stage in the delivery change.

**Execution order: 13 of 21 (first focused visit).** Start: Stages 0-1 in Wave 4. Resume / dependency: Stages 2-3 in Wave 7 after the retained shader/pass set settles. Use the [stage queue](README.md#suggested-execution-order) for ready work. Dominant owners can change this module earlier as part of an owned change.

## Outcome and ownership

Keep one correct incremental parallel shader tool with DXC/Slang and matched native debug data; remove optional reports and redundant source/export mechanisms only when equivalence is proven.

**Retain:** DXC and Slang, target enumeration, shader-id/changed/include closure selection, bounded parallel sessions, runtime reflection/host ABI checks, accepted-output publication, symbols/source identity and required native exports.

**Target flow:** Typed registered shaders + source/include identity -> independent compiler sessions -> checked code/reflection/debug products -> one accepted publication -> runtime reload and native debugging.

Dominant execution owner for: CP-01, CP-02, CP-03, CP-04, CP-05, CP-06, CP-07, CP-08, CP-09, CP-10. Cross-module deletion/refactoring is authorized for this owner's complete system; keep touched module dependency/lifetime rules.

## Adapt the surviving design

- **Runtime-oriented products:** after optional analysis/catalog reporting and export-selector retirement, narrow CLI/request/result records and callers to selected code, reflection, debug and publication products. Remove report-centric stores/aggregation and obsolete selectors throughout validation/build users. Keep symbols and the live SPIRV-Tools disassembly/debug consumers.
- **Delegate supported mechanics:** keep compiler-specific include/preprocess/compile operations at the actual DXC/Slang boundary. Replace first-party preprocessing only through its qualified smaller path, then remove old intermediates and include-policy mirrors. Registered shader selection, independent sessions, source/include identity, typed ABI checks and accepted-output reload stay explicit and parallel.

**Structural acceptance:** run changed/include invalidation, symbols/source correlation, both target layouts and reload/cancel/failure publication checks on real callers. Show net savings including compiler adapters and debug products. A report-shaped runtime model, lost source identity or a shipped old/new preprocessing path fails; conditional failure leaves the sole authorized path and the stage open.

**References used in the stages.** [Integration precedents](../../References.md#integration-precedents). Each prompt identifies the counterpart and the local source shape to accept.

Apply the [shared before/after design gate](README.md#reshape-the-surviving-design) within the existing owning stages; these requirements do not authorize additional feature cuts.

## Footprint and reduction obligation

Containing module baseline: **104 files / 7,938 physical code/script lines**. Assigned cross-module whole-file retirement candidates: **8 files / 213 lines**; assigned shared spans: **0 lines in 0 files**. These are unique allocations from the [ledger](README.md#footprint-and-size-targets), not a guaranteed net diff. Required replacements/callers, moved code and new retained behavior are accounted there. Data-only changes do not count as native code savings.

Measured containing scopes that need a smaller replacement (overlapping; **not deletable totals**):

| Decision | Existing shared/replacement scope |
| --- | --- |
| CP-04 | 6 files / 560 lines |
| CP-08 | 2 files / 260 lines |
| CP-09 | 2 files / 49 lines |

## Named retirement closure

These are source-audit seeds for the owning stages, including indirect code/build/data paths. Follow the shared last-consumer fixed-point procedure; names alone are not a blind delete list. Refresh actual callers before editing. Remove a closure row only when its owning stage is verified complete; split a partially delivered row rather than retain a completed diary. Full third-party runtime/build removals require their own last-consumer proof.

| Decision / owning stage | Direct system and secondary retirement to close | Protected surviving consumers / boundary |
| --- | --- | --- |
| CP-03; stage 1 | Optional shader analysis/stats/report pipeline. Retire Analysis/CookedShaderStatsPass, --analysis parsing/registries and report-only counters/formatters; rewrite ValidateShaderCompilerCli.cmake count/report expectations around retained invariant checks. | Typed shader contracts/ABI/reflection, exact debug export; SPIRV-Tools disassembly has ShaderMakeOutputs/SpirVDisassembler debug consumers. |
| CP-08; stage 1 | Second debug export CLI route. Retire --debug-artifacts option/state and exclusive output-directory branches after --debug-info shared publication owns exact fresh code/source/symbol exports. Update Launcher/diagnostic/validation consumers and output help. | Native export manifests/identifiers, full debug source/PDBs and matched code; no deletion of writer mechanics still used by --debug-info. |
| CP-09; stage 1 | Optional backend/target/shader listing and inspection commands. Retire CLI registrations/presentation and exclusive inspection readers/output types; update list-backends/list-targets/list-shaders/inspect-shader validation callers and shared formatting after final use. | Backend/target enums/mappings, shader registration validation and runtime reflection/ABI; listing API internals may still resolve real compile jobs. |
| CP-04; stage 2 | Redundant owned include/preprocessor machinery. After proven native replacement, retire include expander/mount/resolver mirrors, source/path caches and duplicated closure identity only where the single compiler path owns the same contract. Recheck callers, validation and SDK staging. | Canonical source containment, include invalidation/diagnostics, private source/debug correlation, concurrent DXC/Slang sessions; no dual filesystem fallback. |

## Existing workspace validation entry points

In the configured root workspace, run `code_style_check` or `ShaderCompilerCliValidation` with `cmake --build build --config <Profile> --target <Target>`. The standalone Launcher lacks these targets. Shader validation requires `SPARKLE_ENABLE_SHADER_COMPILER=ON` and cooks DXIL/SPIR-V into Shared's cooked shader directory.

## Outstanding shader-tool product qualification

ShaderMake code/build/CLI checks do not qualify development Editor reload/cancel/close, D3D12/Vulkan pipelines or native shader-source correlation; verify retained developer functionality, compiler/SDK delivery for your workflow and the frozen compiler cost cells against the [bound qualification record](../../../build/validation/shadermake/stage-2/20261122-next/qualification.json) and [remaining constraints](../../../build/validation/shadermake/closeout-20261122/qualification-handoff.md). Do not require compiler/SDK setup merely to run the inspection bundle.

## Stage 0: freeze the actual responsibility and smaller target

Trace CLI selectors, ValidateShaderCompilerCli.cmake, mount/preprocessing identity, ShaderMake invocation and ShaderArtifactPublication. The validation target calls reports/analysis/shader-id/changed; optional UI removal does not mean unreferenced code. Preserve source paths/private source/export bytes required by Aftermath and Slang patches.

Start at these current sources (entry/retirement seeds, not a blind delete list):

- [Tools/Shaders/ShaderCompiler/Private/Cli/ShaderCookOptions.cpp](../../../Tools/Shaders/ShaderCompiler/Private/Cli/ShaderCookOptions.cpp)
- [Tools/Shaders/ShaderCompiler/ValidateShaderCompilerCli.cmake](../../../Tools/Shaders/ShaderCompiler/ValidateShaderCompilerCli.cmake)
- [Tools/Shaders/ShaderCompiler/Private/Compiler/ShaderSourcePreprocessor.cpp](../../../Tools/Shaders/ShaderCompiler/Private/Compiler/ShaderSourcePreprocessor.cpp)
- [Tools/Shaders/ShaderCompiler/Private/Cooking/Publication/ShaderArtifactPublication.cpp](../../../Tools/Shaders/ShaderCompiler/Private/Cooking/Publication/ShaderArtifactPublication.cpp)

**Implementation prompt:**

```text
Prepare Stage 0 of Docs/Implementation/PortfolioReduction/13_ShaderCompiler.md: freeze the actual responsibility and smaller target.
Use the Stage protocol in Docs/Implementation/PortfolioReduction/README.md. Read this module plan and its relevant guides and receipts, refresh actual callers and preserve concurrent work.

If policy denies an action, skip it without retrying or bypassing the denial. If a prerequisite or check is unavailable, leave only the dependent change or qualification open. Record the specific blocker and resume condition in the existing plan, then deliver the next independent item in scope from the stage queue during this session.

Apply this plan's cleanup stage to the affected code. Remove noncritical logs, diagnostics, throws, catches, error handling, checks, asserts and UI copy. Keep critical behavior at its owner and add no clutter. Follow the shared NVIDIA-backed protection rules. Add no diagnostics, logs, assertions or validation checks in Renderer or RHI.

Acceptance criteria
- Reference shape. Study ShaderMake frontend alongside Slang session and reflection APIs in Docs/References.md#integration-precedents. Sketch one unit of requested shader work, native session inputs and the compiler/reflection outputs required by the publisher. Keep CLI selection and include/reflection mechanics in distinct owners.
- Low-complexity acceptance. The proposed call path reads as intent-named steps with explicit inputs and results. Give each function one purpose and group mechanics by capability or lifetime. Reject long mixed-level functions, god files and forwarding-only splits in the proposed design. Plan concrete types and named operations under Docs/CodeStyle.md#templates. Trace existing templates to the callers that still need them and identify ones the change can remove.
- Trace the actual source, producer/consumer and lifetime chain. Identify the affected APIs, state, targets and outputs. List what is retired, who still consumes retained pieces and what remains unresolved.
- Specify the smaller survivor contract and footprint budget. Identify the existing owner checks and error reporting to reuse.
- Fix the relevant success, failure and lifetime checks and any comparison bounds needed to judge the candidate. Preserve the recorded concurrency and lifetime contracts.

Failure modes to reject
- Historical ShaderCompiler paths, footprint counts or old receipts are treated as current without tracing actual callers/build inputs.

Start the first ready production change in the same session once its callers, required inputs and invariants are understood. Keep only the plan details or evidence needed for decisions that still depend on them.

Once this stage's deliverables and required acceptance checks are complete, delete the entire stage section from the plan in the same change, including this prompt. Deletion marks completion. Remove its completed queue and closure entries, repair links and keep the remaining stage numbers. For partial delivery, keep only the unmet work and checks.
```

## Stage 1: Remove optional analysis/catalog presentation and consolidate export CLI

Decisions: CP-03, CP-08, CP-09.

**Implementation prompt:**

```text
Implement Stage 1 of Docs/Implementation/PortfolioReduction/13_ShaderCompiler.md: Remove optional analysis/catalog presentation and consolidate export CLI.
Use the Stage protocol in Docs/Implementation/PortfolioReduction/README.md. Read this module plan and its relevant guides and receipts, refresh actual callers and preserve concurrent work.

If policy denies an action, skip it without retrying or bypassing the denial. If a prerequisite or check is unavailable, leave only the dependent change or qualification open. Record the specific blocker and resume condition in the existing plan, then deliver the next independent item in scope from the stage queue during this session.

Required delivery:
Delete stand-alone analysis/stats/catalog/inspection command presentation and exclusive writers; keep ABI/registration validation as a real compiler invariant and update the existing validation target. Use --debug-info as the public symbols switch; retire --debug-artifacts only after its exact code/source/fresh-output guarantees live in the shared publisher. Update all Launcher/diagnostic/script callers; do not remove the shader-target enum. SPIRV-Tools has retained ShaderMakeOutputs/SpirVDisassembler debug consumers; report removal alone does not retire its SDK/runtime.

Implementation rules
- Follow the surviving-design and retirement closure in this plan through real producers, consumers, build and active outputs. Preserve retained behavior, concurrency, lifetimes and external ABI. Retire replaced internal paths with their consumers.
- Apply this plan's cleanup stage to the affected code. Remove noncritical logs, diagnostics, throws, catches, error handling, checks, asserts and UI copy. Keep critical behavior at its owner and add no clutter. Follow the shared NVIDIA-backed protection rules. Add no diagnostics, logs, assertions or validation checks in Renderer or RHI.

Acceptance criteria
- Reference shape. Study ShaderMake frontend in Docs/References.md#integration-precedents. Keep a small command surface that admits compile/export inputs and hands off dispatch. Remove optional reports without fusing compiler work, typed validation or native debug export into CLI code.
- Low-complexity acceptance. Read the affected call path at the owning boundary. Intent names and explicit inputs and results show orchestration as ordered steps. Each function has one responsibility and each file groups one cohesive capability or lifetime. Split long mixed-level functions and god files by responsibility. Remove forwarding-only splits and duplicated state. Apply Docs/CodeStyle.md#templates. Avoid new Sparkle-owned templates and replace avoidable existing ones in the affected path with concrete types and named operations.
- Full, shader-id and changed-source cooks still pass deterministic/invalid-selector/accepted-output checks. Both target contracts and symbols/source exports remain matched; stale debug identity is rejected. Updated validation checks retained behavior rather than expecting removed report text.

Failure modes to reject
- Removed catalog/stats/export commands survive as aliases or existing validation still calls them.
- Consolidated --debug-info drops fresh exact code/source/debug artifacts, ABI checks or target enumeration.

Run focused checks through the changed owners and real retained callers using the shared protocol. Record the observed results, source and input identity, net footprint including added and moved code, and unmet acceptance.

Once this stage's deliverables and required acceptance checks are complete, delete the entire stage section from the plan in the same change, including this prompt. Deletion marks completion. Remove its completed queue and closure entries, repair links and keep the remaining stage numbers. For partial delivery, keep only the unmet work and checks.
```

## Stage 2: Replace first-party preprocessing only through proven compiler reuse

Decisions: CP-04.

**Implementation prompt:**

```text
Implement Stage 2 of Docs/Implementation/PortfolioReduction/13_ShaderCompiler.md: Replace first-party preprocessing only through proven compiler reuse.
Use the Stage protocol in Docs/Implementation/PortfolioReduction/README.md. Read this module plan and its relevant guides and receipts, refresh actual callers and preserve concurrent work.

If policy denies an action, skip it without retrying or bypassing the denial. If a prerequisite or check is unavailable, leave only the dependent change or qualification open. Record the specific blocker and resume condition in the existing plan, then deliver the next independent item in scope from the stage queue during this session.

Required delivery:
Investigate a smaller ShaderMake/DXC/Slang-owned include path with a minimal virtual-path adapter only if required. Preserve source mount containment/canonicalization, include closure/invalidation, defines/entry identity, diagnostics and debug-source mapping. Keep parallel isolated compiler sessions. Remove the old machinery/callers together after a candidate is both smaller end to end and semantically equivalent; no permanent dual path or speculative include service.

Implementation rules
- Follow the surviving-design and retirement closure in this plan through real producers, consumers, build and active outputs. Preserve retained behavior, concurrency, lifetimes and external ABI. Retire replaced internal paths with their consumers.
- Apply this plan's cleanup stage to the affected code. Remove noncritical logs, diagnostics, throws, catches, error handling, checks, asserts and UI copy. Keep critical behavior at its owner and add no clutter. Follow the shared NVIDIA-backed protection rules. Add no diagnostics, logs, assertions or validation checks in Renderer or RHI.

Acceptance criteria
- Reference shape. Study DXC include handler alongside Slang session and reflection APIs in Docs/References.md#integration-precedents. Use the native include handler or session filesystem for compiler reads while Sparkle supplies the minimal mount/identity policy. Track actual dependencies and debug paths without parallel preprocessors or one global mutable session.
- Low-complexity acceptance. Read the affected call path at the owning boundary. Intent names and explicit inputs and results show orchestration as ordered steps. Each function has one responsibility and each file groups one cohesive capability or lifetime. Split long mixed-level functions and god files by responsibility. Remove forwarding-only splits and duplicated state. Apply Docs/CodeStyle.md#templates. Avoid new Sparkle-owned templates and replace avoidable existing ones in the affected path with concrete types and named operations.
- Compile representative shared/nested includes and retained stages for DXIL/SPIR-V through both kept backends where supported. Changed includes select exactly affected shaders; escaping/missing includes fail without replacing accepted outputs. Source correlation/native debugging works at this exact toolchain identity. If the contract is not met, keep the minimum current path and leave conditional retirement open.

Failure modes to reject
- Native includes change containment, include closure/invalidation, diagnostics or source correlation.
- A failed replacement leaves old/new preprocessors or a compatibility filesystem active; a smaller but incorrect candidate is accepted.

Run focused checks through the changed owners and real retained callers using the shared protocol. Record the observed results, source and input identity, net footprint including added and moved code, and unmet acceptance.

Once this stage's deliverables and required acceptance checks are complete, delete the entire stage section from the plan in the same change, including this prompt. Deletion marks completion. Remove its completed queue and closure entries, repair links and keep the remaining stage numbers. For partial delivery, keep only the unmet work and checks.
```

## Stage 3: Close retained compiler/publication boundaries

Decisions: CP-01, CP-02, CP-05, CP-06, CP-07, CP-10.

**Implementation prompt:**

```text
Implement Stage 3 of Docs/Implementation/PortfolioReduction/13_ShaderCompiler.md: Close retained compiler/publication boundaries.
Use the Stage protocol in Docs/Implementation/PortfolioReduction/README.md. Read this module plan and its relevant guides and receipts, refresh actual callers and preserve concurrent work.

If policy denies an action, skip it without retrying or bypassing the denial. If a prerequisite or check is unavailable, leave only the dependent change or qualification open. Record the specific blocker and resume condition in the existing plan, then deliver the next independent item in scope from the stage queue during this session.

Required delivery:
Consolidate duplicate code/reflection/debug identity representations left by stages 1/2. Keep typed ABI data with its real consumers, bounded parallel compile jobs and correct accepted-output locks/journals. Remove Reference/morph/PTLAS shader registrations only through the corresponding system owner.

Implementation rules
- Follow the surviving-design and retirement closure in this plan through real producers, consumers, build and active outputs. Preserve retained behavior, concurrency, lifetimes and external ABI. Retire replaced internal paths with their consumers.
- Apply this plan's cleanup stage to the affected code. Remove noncritical logs, diagnostics, throws, catches, error handling, checks, asserts and UI copy. Keep critical behavior at its owner and add no clutter. Follow the shared NVIDIA-backed protection rules. Add no diagnostics, logs, assertions or validation checks in Renderer or RHI.

Acceptance criteria
- Reference shape. Study Slang session and reflection APIs alongside CMake output and transitive target rules in Docs/References.md#integration-precedents. Native compile and reflection feed one typed output generation. Keep identity and acceptance in the publisher, with explicit producer/consumer edges and no code/debug manifest mirrors.
- Low-complexity acceptance. Read the affected call path at the owning boundary. Intent names and explicit inputs and results show orchestration as ordered steps. Each function has one responsibility and each file groups one cohesive capability or lifetime. Split long mixed-level functions and god files by responsibility. Remove forwarding-only splits and duplicated state. Apply Docs/CodeStyle.md#templates. Avoid new Sparkle-owned templates and replace avoidable existing ones in the affected path with concrete types and named operations.
- Parallel repeated/incremental cooks and Editor reload remain deterministic; consumers cannot read incomplete products. Exact code/PDB/source/debug identifiers survive both APIs and retained GPU diagnostic workflows. Net reduction includes any replacement adapter, altered validation and publication code.

Failure modes to reject
- Deduplicated code/reflection/debug state loses a consumed ABI field or identity association.
- Parallel cooks/reloads expose incomplete output, publish nondeterministically or regress compiler-session concurrency.

Run focused checks through the changed owners and real retained callers using the shared protocol. Record the observed results, source and input identity, net footprint including added and moved code, and unmet acceptance.

Once this stage's deliverables and required acceptance checks are complete, delete the entire stage section from the plan in the same change, including this prompt. Deletion marks completion. Remove its completed queue and closure entries, repair links and keep the remaining stage numbers. For partial delivery, keep only the unmet work and checks.
```

## Cleanup stage

**Implementation prompt:**

```text
Implement the cleanup stage in Docs/Implementation/PortfolioReduction/13_ShaderCompiler.md. Review Tools/Shaders/ShaderCompiler across the whole owner and its real callers. Ship ready deletions in the current session.

Follow the shared cleanup rules in Docs/Implementation/PortfolioReduction/README.md. Remove noncritical diagnostics, logs, throws, catches, error handling, checks, asserts and unnecessary UI copy, including exclusive support code. Preserve critical failures and protected graphics evidence. Add no diagnostics, logs, assertions or validation checks in Renderer or RHI.

Start with CLI reports, job dispatch, DXC/Slang failures, reflection and stage publication. Remove nonessential summaries, repeated per-shader logging and catches that only restate native errors. Keep the compiler source location and actionable error, host/shader ABI and accepted-generation checks, and existing symbols and source correlation used by graphics tools.

Compile or reload through the affected retained path and trigger an ordinary compiler failure using existing inputs. Verify the matched output and that the accepted shader generation survives failure.

Skip any policy-denied action. If evidence or a prerequisite is unavailable, defer only the affected removal and deliver the next independent cut. Run the focused checks through existing tools, record the net removal.

Acceptance criteria
- Reference shape. Study ShaderMake frontend alongside Slang session and reflection APIs in Docs/References.md#integration-precedents. Keep compiler failure and source location at the native adapter's result boundary. Remove optional reports and repeated translation while compile, reflect and publish remain distinct named operations.
- Low-complexity acceptance. Read the affected call path at the owning boundary. Intent names and explicit inputs and results show orchestration as ordered steps. Each function has one responsibility and each file groups one cohesive capability or lifetime. Split long mixed-level functions and god files by responsibility. Remove forwarding-only splits and duplicated state. Review existing Sparkle-owned templates across the module and replace avoidable ones with concrete types and named operations. Keep only the narrow generic boundary justified by its actual callers.

Once this stage's deliverables and required acceptance checks are complete, delete the entire stage section from the plan in the same change, including this prompt. Deletion marks completion. Remove its completed queue and closure entries, repair links and keep the remaining stage numbers. For partial delivery, keep only the unmet work and checks.
```

## Ownership handover

Before closing the last stage, read the surviving implementation with its callers and explain its data flow, invariants, threading, failures and destruction in plain source-oriented terms. Remove newly unused state/types/files/build membership, temporary validation code and duplicated comments/docs. Keep evidence outside active plans and current architecture guidance with its proper owner. The shared completion gate applies even to an all-retained module; do not invent deletions to satisfy a line quota.

Take the next ready implementation prompt. Prune verified actions and continue independent work while any checks stay open.
