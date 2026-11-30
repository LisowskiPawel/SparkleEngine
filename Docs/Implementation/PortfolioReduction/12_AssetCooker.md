# AssetCooker: staged reduction plan

[Execution order and shared delivery rules](README.md) | [Closed scope record](../PortfolioScopeDecisions.md) | [Engineering](../../Engineering.md)

Status: planned, source inspected on 25 November 2026 at `039d7b802` with the current documentation working tree. No stage is delivered by writing this plan. The [shared stage protocol](README.md#stage-protocol) applies without duplication here; remove each verified stage in the delivery change.

**Execution order: 12 of 21 (first focused visit).** Start: Stages 0-1 in Wave 4. Resume / dependency: Stage 2 within SceneCooker stage 2; stage 3 after TextureCooker stage 2, in Wave 5. Use the [stage queue](README.md#suggested-execution-order) for ready work. Dominant owners can change this module earlier as part of an owned change.

## Outcome and ownership

Make selected Showcase asset preparation a short explicit parallel workflow, with one shader sequencer and one texture request contract.

**Retain:** Incremental source/output identity, bounded parallel asset/texture work, accepted-output publication, selected scenes and supervised TextureCooker process.

**Target flow:** Launcher selects Showcase/profile/scopes -> AssetCooker resolves explicit prepared scene inputs -> importer/cooker work -> TextureCooker request stage -> complete accepted publication. Launcher invokes ShaderCompiler separately.

Dominant execution owner for: AC-01, AC-02, AC-03, AC-04, AC-05, AC-06, AC-07. Cross-module deletion/refactoring is authorized for this owner's complete system; keep touched module dependency/lifetime rules.

## Adapt the surviving design

- **One product grammar:** express Showcase, retained profiles/scopes and explicit source paths directly in command parsing and preparation. Remove multi-project/ALL/positional inference and extension probing from downstream requests and results, not just the CLI. Launcher owns direct ShaderCompiler invocation; delete the duplicate shader stage and its dependency/result bookkeeping.
- **One bounded preparation flow:** use the retained importer/cooker boundaries and supervised TextureCooker stage. Simplify per-stage request/result intermediates and duplicate publication state while preserving incremental identity, bounded parallel work, cancellation, child settlement and accepted-output publication. Keep used cook-assets/cook-textures routes.

**Structural acceptance:** trace maintainer full and incremental/no-change preparation from Launcher to accepted assets/textures; test failure/cancel without corrupting accepted output. Inventory the smaller CLI, stage sequence and state holders. A general project/stage registry with one selected project or duplicate shader orchestration fails.

**References used in the stages.** [Integration precedents](../../References.md#integration-precedents), [Code organization examples](../../References.md#code-style). Each prompt identifies the counterpart and the local source shape to accept.

Apply the [shared before/after design gate](README.md#reshape-the-surviving-design) within the existing owning stages; these requirements do not authorize additional feature cuts.

## Footprint and reduction obligation

Containing module baseline: **30 files / 1,550 physical code/script lines**. Assigned cross-module whole-file retirement candidates: **1 files / 24 lines**; assigned shared spans: **35 lines in 1 files**. These are unique allocations from the [ledger](README.md#footprint-and-size-targets), not a guaranteed net diff. Required replacements/callers, moved code and new retained behavior are accounted there. Data-only changes do not count as native code savings.

Measured containing scopes that need a smaller replacement (overlapping; **not deletable totals**):

| Decision | Existing shared/replacement scope |
| --- | --- |
| AC-03 | 7 files / 285 lines |
| AC-04 | 2 files / 462 lines |

## Named retirement closure

These are source-audit seeds for the owning stages, including indirect code/build/data paths. Follow the shared last-consumer fixed-point procedure; names alone are not a blind delete list. Refresh actual callers before editing. Remove a closure row only when its owning stage is verified complete; split a partially delivered row rather than retain a completed diary. Full third-party runtime/build removals require their own last-consumer proof.

| Decision / owning stage | Direct system and secondary retirement to close | Protected surviving consumers / boundary |
| --- | --- | --- |
| AC-03; stage 1 | Unused extra AssetCooker subset/category interfaces. Identify actual extra interface before deletion; prune command registrations, category enum/planner/executor switches and caller-specific state only after a retained caller migration. | Launcher actively calls cook-assets/cook-textures; keep them or update all callers in one change. No blanket category deletion. |
| AC-04; stage 1 | ALL/multi-project/permissive positional CLI. Retire alternate tokens/aliases/project enumeration, argument-escaping/reordering complexity, duplicated profile/root derivation, help/validation and Launcher caller assumptions after one explicit grammar is live. | Showcase profiles/root contracts, shared tool startup, noninteractive calls and parallel scene work. |
| AC-05; stage 1 | AssetCooker shader-stage wrapper. Retire shader runner/source/CMake dependency plus cook-shaders/full-project promises, categories and executor branches unique to that wrapper; update help/tests/callers. | Launcher -> ShaderCompiler sequence already used today, ShaderCompiler executable, Cook All and Editor compile/reload. |
| AC-07; stage 2 | Extension-probing scene-source resolution. Remove extension candidate tables/ambiguity/fallback branches after all level/catalog/preparation references name supported inputs explicitly. Close tool path/admission/build/cook callers and old output keys. | Contained relocatable paths, deterministic missing-source errors and each fixed Knight recipe constituent. |

## Stage 0: freeze the actual responsibility and smaller target

Trace CLI, CookProjectContent, ProjectCookPlanner/source probing, scene/texture stages and actual Launcher commands. Launcher calls cook-assets and cook-textures today; AC-03 must not delete those active endpoints blindly. Identify its independent cook-project/cook-shaders contract and the single-scene Knight preparation handoff.

Start at these current sources (entry/retirement seeds, not a blind delete list):

- [Tools/Cooking/AssetCooker/Private/Cli/AssetCookerCli.cpp](../../../Tools/Cooking/AssetCooker/Private/Cli/AssetCookerCli.cpp)
- [Tools/Cooking/AssetCooker/Private/Planning/ProjectCookPlanner.cpp](../../../Tools/Cooking/AssetCooker/Private/Planning/ProjectCookPlanner.cpp)
- [Tools/Launcher/SparkleLauncher/Private/Cook/CookOperationProcessRequests.cpp](../../../Tools/Launcher/SparkleLauncher/Private/Cook/CookOperationProcessRequests.cpp)

**Implementation prompt:**

```text
Prepare Stage 0 of Docs/Implementation/PortfolioReduction/12_AssetCooker.md: freeze the actual responsibility and smaller target.
Use the Stage protocol in Docs/Implementation/PortfolioReduction/README.md. Read this module plan and its relevant guides and receipts, refresh actual callers and preserve concurrent work.

If policy denies an action, skip it without retrying or bypassing the denial. If a prerequisite or check is unavailable, leave only the dependent change or qualification open. Record the specific blocker and resume condition in the existing plan, then deliver the next independent item in scope from the stage queue during this session.

Apply this plan's cleanup stage to the affected code. Remove noncritical logs, diagnostics, throws, catches, error handling, checks, asserts and UI copy. Keep critical behavior at its owner and add no clutter. Follow the shared NVIDIA-backed protection rules. Add no diagnostics, logs, assertions or validation checks in Renderer or RHI.

Acceptance criteria
- Reference shape. Study ShaderMake frontend and enkiTS C task scheduler API in Docs/References.md#integration-precedents. Sketch CLI admission, plan creation, bounded range work, tool invocation and publication. Identify which owner can remove an obsolete sequencing step while retaining actual dependency and settlement.
- Low-complexity acceptance. The proposed call path reads as intent-named steps with explicit inputs and results. Give each function one purpose and group mechanics by capability or lifetime. Reject long mixed-level functions, god files and forwarding-only splits in the proposed design. Plan concrete types and named operations under Docs/CodeStyle.md#templates. Trace existing templates to the callers that still need them and identify ones the change can remove.
- Trace the actual source, producer/consumer and lifetime chain. Identify the affected APIs, state, targets and outputs. List what is retired, who still consumes retained pieces and what remains unresolved.
- Specify the smaller survivor contract and footprint budget. Identify the existing owner checks and error reporting to reuse.
- Fix the relevant success, failure and lifetime checks and any comparison bounds needed to judge the candidate. Preserve the recorded concurrency and lifetime contracts.

Failure modes to reject
- Historical AssetCooker paths, footprint counts or old receipts are treated as current without tracing actual callers/build inputs.

Start the first ready production change in the same session once its callers, required inputs and invariants are understood. Keep only the plan details or evidence needed for decisions that still depend on them.

Once this stage's deliverables and required acceptance checks are complete, delete the entire stage section from the plan in the same change, including this prompt. Deletion marks completion. Remove its completed queue and closure entries, repair links and keep the remaining stage numbers. For partial delivery, keep only the unmet work and checks.
```

## Stage 1: Remove project/category/argument generality and duplicate shader sequencing

Decisions: AC-03, AC-04, AC-05.

**Implementation prompt:**

```text
Implement Stage 1 of Docs/Implementation/PortfolioReduction/12_AssetCooker.md: Remove project/category/argument generality and duplicate shader sequencing.
Use the Stage protocol in Docs/Implementation/PortfolioReduction/README.md. Read this module plan and its relevant guides and receipts, refresh actual callers and preserve concurrent work.

If policy denies an action, skip it without retrying or bypassing the denial. If a prerequisite or check is unavailable, leave only the dependent change or qualification open. Record the specific blocker and resume condition in the existing plan, then deliver the next independent item in scope from the stage queue during this session.

Required delivery:
Fix the sole product to Showcase and use a small explicit CLI. Retire ALL/discovery, permissive positional permutations and unused fine-grained subsets; retain/update the active cook-assets/cook-textures callers together. Remove AssetCooker-owned shader stage and narrow cook-project/cook-shaders promises; Launcher already sequences ShaderCompiler. Keep one working Cook All and noninteractive Editor/Launcher integration.

Implementation rules
- Follow the surviving-design and retirement closure in this plan through real producers, consumers, build and active outputs. Preserve retained behavior, concurrency, lifetimes and external ABI. Retire replaced internal paths with their consumers.
- Apply this plan's cleanup stage to the affected code. Remove noncritical logs, diagnostics, throws, catches, error handling, checks, asserts and UI copy. Keep critical behavior at its owner and add no clutter. Follow the shared NVIDIA-backed protection rules. Add no diagnostics, logs, assertions or validation checks in Renderer or RHI.

Acceptance criteria
- Reference shape. Study ShaderMake frontend in Docs/References.md#integration-precedents and Epic module organization in Docs/References.md#code-style. The CLI parses one explicit request and hands it to the cook plan. Compose only the actual asset/texture stages and let Launcher own shader sequencing. Remove rejected-mode state and avoid merging parser, planning and execution.
- Low-complexity acceptance. Read the affected call path at the owning boundary. Intent names and explicit inputs and results show orchestration as ordered steps. Each function has one responsibility and each file groups one cohesive capability or lifetime. Split long mixed-level functions and god files by responsibility. Remove forwarding-only splits and duplicated state. Apply Docs/CodeStyle.md#templates. Avoid new Sparkle-owned templates and replace avoidable existing ones in the affected path with concrete types and named operations.
- CLI validation/help and Launcher callers agree on one grammar; full/asset/texture/shader actions reach the correct retained owners. Failed stages preserve accepted outputs. No second project discovery or duplicate shader runner remains.

Failure modes to reject
- Removing category CLI generality breaks Launcher cook-assets/cook-textures or Cook All.
- Both Launcher and AssetCooker still sequence shaders, or unsupported positional/ALL aliases remain.

Run focused checks through the changed owners and real retained callers using the shared protocol. Record the observed results, source and input identity, net footprint including added and moved code, and unmet acceptance.

Once this stage's deliverables and required acceptance checks are complete, delete the entire stage section from the plan in the same change, including this prompt. Deletion marks completion. Remove its completed queue and closure entries, repair links and keep the remaining stage numbers. For partial delivery, keep only the unmet work and checks.
```

## Stage 2: Resolve explicit sources and one prepared scene product

The exact-source and single-product cook participation is delivered. The project planner admits each catalog input, bounds its path and groups it by the level's prepared scene name. The existing parallel constituent work settles before publication. Source and texture recooks, stable asset identities and failed publication were exercised in the [shared Stage 2 evidence](../../../build/validation/portfolio-reduction/showcase-stage-2/REPORT.md#current-sceneasset-candidate). The [SceneCooker plan](14_SceneCooker.md#stage-2-deliver-one-prepared-knight-scene-and-remove-runtime-multi-asset-composition) owns the remaining shared qualification.

**Reference and shape acceptance.** Study [Donut dependency composition and NVRHI build alongside enkiTS C task scheduler API](../../References.md#integration-precedents). Pass catalog-selected source paths to independent range workers, settle and publish one prepared result. Keep identity/grouping in the planner and merge/write mechanics with SceneCooker. Verify the boundary through the linked SceneCooker stage if the candidate changes. Delete this stage section when the linked qualification closes its remaining required checks.

## Stage 3: Consolidate parallel preparation/publication

Decisions: AC-01, AC-02, AC-06.

**Implementation prompt:**

```text
Implement Stage 3 of Docs/Implementation/PortfolioReduction/12_AssetCooker.md: Consolidate parallel preparation/publication.
Use the Stage protocol in Docs/Implementation/PortfolioReduction/README.md. Read this module plan and its relevant guides and receipts, refresh actual callers and preserve concurrent work.

If policy denies an action, skip it without retrying or bypassing the denial. If a prerequisite or check is unavailable, leave only the dependent change or qualification open. Record the specific blocker and resume condition in the existing plan, then deliver the next independent item in scope from the stage queue during this session.

Required delivery:
Remove redundant orchestration/state surfaced by stages 1/2. Retain parallel independent preparation, one supervised TextureCooker request-file stage, bounded cancellation/settlement and complete publication. One operation/process never implies one worker or global serial cooking.

Implementation rules
- Follow the surviving-design and retirement closure in this plan through real producers, consumers, build and active outputs. Preserve retained behavior, concurrency, lifetimes and external ABI. Retire replaced internal paths with their consumers.
- Apply this plan's cleanup stage to the affected code. Remove noncritical logs, diagnostics, throws, catches, error handling, checks, asserts and UI copy. Keep critical behavior at its owner and add no clutter. Follow the shared NVIDIA-backed protection rules. Add no diagnostics, logs, assertions or validation checks in Renderer or RHI.

Acceptance criteria
- Reference shape. Study enkiTS C task scheduler API alongside CMake output and transitive target rules in Docs/References.md#integration-precedents. Read prepare independent assets, supervise the one request-file worker and publish in order. Native jobs and guarded file publication retain separate owners. Eliminate ad hoc state and repeated supervision.
- Low-complexity acceptance. Read the affected call path at the owning boundary. Intent names and explicit inputs and results show orchestration as ordered steps. Each function has one responsibility and each file groups one cohesive capability or lifetime. Split long mixed-level functions and god files by responsibility. Remove forwarding-only splits and duplicated state. Apply Docs/CodeStyle.md#templates. Avoid new Sparkle-owned templates and replace avoidable existing ones in the affected path with concrete types and named operations.
- Check full then no-op/one-input-changed cook, interrupted child, invalid source and delayed readers. Existing accepted scene/texture outputs remain valid on failure; no-op avoids actual preparation without trusting a past success flag. Account for end-to-end source reduction across Launcher/AssetCooker, not just moved functions.

Failure modes to reject
- One operation or child process becomes serial cooking, or request deduplication races.
- Cancellation/child failure publishes a partial set or destroys the previous accepted output.

Run focused checks through the changed owners and real retained callers using the shared protocol. Record the observed results, source and input identity, net footprint including added and moved code, and unmet acceptance.

Once this stage's deliverables and required acceptance checks are complete, delete the entire stage section from the plan in the same change, including this prompt. Deletion marks completion. Remove its completed queue and closure entries, repair links and keep the remaining stage numbers. For partial delivery, keep only the unmet work and checks.
```

## Cleanup stage

**Implementation prompt:**

```text
Implement the cleanup stage in Docs/Implementation/PortfolioReduction/12_AssetCooker.md. Review Tools/Cooking/AssetCooker across the whole owner and its real callers. Ship ready deletions in the current session.

Follow the shared cleanup rules in Docs/Implementation/PortfolioReduction/README.md. Remove noncritical diagnostics, logs, throws, catches, error handling, checks, asserts and unnecessary UI copy, including exclusive support code. Preserve critical failures and protected graphics evidence. Add no diagnostics, logs, assertions or validation checks in Renderer or RHI.

Start with planning, dispatch, child tools and parallel scene preparation. Remove aggregate counters or banners used only for display, redundant preflight checks and catch/log/rethrow chains. Keep one failure at the admission, worker or publication owner, machine-readable progress with a real consumer, and safe accepted-output handling.

Run the affected cook command and a rejected input. Confirm that critical errors propagate once and that progress and accepted output still work.

Skip any policy-denied action. If evidence or a prerequisite is unavailable, defer only the affected removal and deliver the next independent cut. Run the focused checks through existing tools, record the net removal.

Acceptance criteria
- Reference shape. Study ShaderMake frontend in Docs/References.md#integration-precedents and NVIDIA engineering standards in Docs/References.md#code-style. Keep a concise CLI and a named cook result. Worker and publication owners supply one actionable failure. Delete reporting, repeated preflight and exception wrappers with their exclusive fields and callers.
- Low-complexity acceptance. Read the affected call path at the owning boundary. Intent names and explicit inputs and results show orchestration as ordered steps. Each function has one responsibility and each file groups one cohesive capability or lifetime. Split long mixed-level functions and god files by responsibility. Remove forwarding-only splits and duplicated state. Review existing Sparkle-owned templates across the module and replace avoidable ones with concrete types and named operations. Keep only the narrow generic boundary justified by its actual callers.

Once this stage's deliverables and required acceptance checks are complete, delete the entire stage section from the plan in the same change, including this prompt. Deletion marks completion. Remove its completed queue and closure entries, repair links and keep the remaining stage numbers. For partial delivery, keep only the unmet work and checks.
```

## Ownership handover

Before closing the last stage, read the surviving implementation with its callers and explain its data flow, invariants, threading, failures and destruction in plain source-oriented terms. Remove newly unused state/types/files/build membership, temporary validation code and duplicated comments/docs. Keep evidence outside active plans and current architecture guidance with its proper owner. The shared completion gate applies even to an all-retained module; do not invent deletions to satisfy a line quota.

Take the next ready implementation prompt. Prune verified actions and continue independent work while any checks stay open.
