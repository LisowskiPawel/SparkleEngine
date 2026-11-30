# ToolSupport: staged reduction plan

[Execution order and shared delivery rules](README.md) | [Closed scope record](../PortfolioScopeDecisions.md) | [Engineering](../../Engineering.md)

Status: planned, source inspected on 25 November 2026 at `039d7b802` with the current documentation working tree. No stage is delivered by writing this plan. The [shared stage protocol](README.md#stage-protocol) applies without duplication here; remove each verified stage in the delivery change.

**Execution order: 10 of 21 (first focused visit).** Start: Stages 0-1 in Wave 4. Resume / dependency: Stage 2 at the end of Wave 5 after the fixed Knight recipe and source users settle. Use the [stage queue](README.md#suggested-execution-order) for ready work. Dominant owners can change this module earlier as part of an owned change.

## Outcome and ownership

Remove a general project/content browser model while retaining one shared tool startup and the exact Showcase acquisition/layout contract.

**Retain:** Shared startup/errors/progress and source/output format contracts, retained scene identities and required source/download/error explanations. Keep parallel tool work and actual artifact observation.

**Target flow:** Showcase explicit catalog and product roots -> retained source/pack dependency facts -> Launcher/cook consumers. Runtime readiness reads prepared outputs, not acquisition history.

Dominant execution owner for: TS-01, TS-02, TS-03, TS-04. Cross-module deletion/refactoring is authorized for this owner's complete system; keep touched module dependency/lifetime rules.

## Adapt the surviving design

- **One Showcase catalog:** remove general project enumeration and family/group/admission presentation layers from catalog schemas, loaders, Launcher models and cook requests. Represent the retained scenes and real constituent source/pack dependencies directly. Fixed user-project scope does not erase internal Engine/shared-shader roots or Knight's multiple preparation inputs.
- **Neutral tool contracts:** keep one explicit startup/path/error/progress boundary used by actual tools. Remove project-policy mirrors and forwarding-only adapters; leave process supervision and domain publication with their owners. Read runtime readiness from actual prepared outputs, independently of source acquisition state.

**Structural acceptance:** trace scene selection to acquisition/preparation and reviewer launch, including missing Knight inputs and absent development SDKs. Show a flatter catalog/API with retained actionable failures. A renamed general project registry, acquisition history used as runtime readiness or new universal tool service fails.

**References used in the stages.** [Code organization examples](../../References.md#code-style), [Integration precedents](../../References.md#integration-precedents). Each prompt identifies the counterpart and the local source shape to accept.

Apply the [shared before/after design gate](README.md#reshape-the-surviving-design) within the existing owning stages; these requirements do not authorize additional feature cuts.

## Footprint and reduction obligation

Containing module baseline: **20 files / 1,428 physical code/script lines**. Assigned cross-module whole-file retirement candidates: **0 files / 0 lines**; assigned shared spans: **0 lines in 0 files**. These are unique allocations from the [ledger](README.md#footprint-and-size-targets), not a guaranteed net diff. Required replacements/callers, moved code and new retained behavior are accounted there. Data-only changes do not count as native code savings.

Measured containing scopes that need a smaller replacement (overlapping; **not deletable totals**):

| Decision | Existing shared/replacement scope |
| --- | --- |
| TS-02 | 5 files / 524 lines |
| TS-03 | 8 files / 1,053 lines |
| TS-04 | 6 files / 760 lines |

## Named retirement closure

These are source-audit seeds for the owning stages, including indirect code/build/data paths. Follow the shared last-consumer fixed-point procedure; names alone are not a blind delete list. Refresh actual callers before editing. Remove a closure row only when its owning stage is verified complete; split a partially delivered row rather than retain a completed diary. Full third-party runtime/build removals require their own last-consumer proof.

| Decision / owning stage | Direct system and secondary retirement to close | Protected surviving consumers / boundary |
| --- | --- | --- |
| TS-02; stage 1 | General project discovery/selection. Retire ToolSupport catalog/project enumerators, Core/product root fallback, Launcher selectors, cooker ALL paths, CMake Projects.cmake project discovery and package project matrices together. | Only Showcase is a user project; internal Engine/shared shader scopes, standalone Launcher and real root overrides remain. |
| TS-03; stage 2 | Scene-family/variant presentation framework. Remove Family/VariantKind parsing/fields/enums, derived row grouping, selection models/delegates and unused GUI/CLI formatting while flattening retained scene entries. | Actual pack dependency/acquisition edges needed for Knight preparation and retained content readiness, not a duplicated browser model. |
| TS-04; stage 2 | Unused catalog admission/capability policy. Review validator/reader fields, unsupported/download/game capability branches and duplicated reasons against retained packs; remove field producers and consumers together only when none remains. | Manual-source/acquisition/integrity/required-input errors and necessary pack parent relationships; entry removal alone is not proof of dead policy. |

## Stage 0: freeze the actual responsibility and smaller target

Trace ProjectLevelCatalog reader/validator, Core root helpers, Launcher project and content resolution, cook planning and CMake project discovery. Separate family/variant presentation from the Base/Curtains/Knight dependency edges in the ten-map catalog.

Start at these current sources (entry/retirement seeds, not a blind delete list):

- [Tools/Support/ToolSupport/Public/ProjectLevelCatalog.h](../../../Tools/Support/ToolSupport/Public/ProjectLevelCatalog.h)
- [Tools/Support/ToolSupport/Private/Projects/ProjectLevelCatalog.cpp](../../../Tools/Support/ToolSupport/Private/Projects/ProjectLevelCatalog.cpp)
- [Tools/Support/ToolSupport/Private/Projects/ProjectLevelCatalogValidator.cpp](../../../Tools/Support/ToolSupport/Private/Projects/ProjectLevelCatalogValidator.cpp)
- [Tools/Support/ToolSupport/Private/SourceAssetPaths.cpp](../../../Tools/Support/ToolSupport/Private/SourceAssetPaths.cpp)

**Implementation prompt:**

```text
Prepare Stage 0 of Docs/Implementation/PortfolioReduction/10_ToolSupport.md: freeze the actual responsibility and smaller target.
Use the Stage protocol in Docs/Implementation/PortfolioReduction/README.md. Read this module plan and its relevant guides and receipts, refresh actual callers and preserve concurrent work.

If policy denies an action, skip it without retrying or bypassing the denial. If a prerequisite or check is unavailable, leave only the dependent change or qualification open. Record the specific blocker and resume condition in the existing plan, then deliver the next independent item in scope from the stage queue during this session.

Apply this plan's cleanup stage to the affected code. Remove noncritical logs, diagnostics, throws, catches, error handling, checks, asserts and UI copy. Keep critical behavior at its owner and add no clutter. Follow the shared NVIDIA-backed protection rules. Add no diagnostics, logs, assertions or validation checks in Renderer or RHI.

Acceptance criteria
- Reference shape. Study Epic module organization in Docs/References.md#code-style and Donut dependency composition and NVRHI build in Docs/References.md#integration-precedents. Sketch explicit workspace/product inputs, narrow support APIs and consuming tools. Keep existing progress and child-process protocols with their actual roles and catalog policy outside the shared utilities.
- Low-complexity acceptance. The proposed call path reads as intent-named steps with explicit inputs and results. Give each function one purpose and group mechanics by capability or lifetime. Reject long mixed-level functions, god files and forwarding-only splits in the proposed design. Plan concrete types and named operations under Docs/CodeStyle.md#templates. Trace existing templates to the callers that still need them and identify ones the change can remove.
- Trace the actual source, producer/consumer and lifetime chain. Identify the affected APIs, state, targets and outputs. List what is retired, who still consumes retained pieces and what remains unresolved.
- Specify the smaller survivor contract and footprint budget. Identify the existing owner checks and error reporting to reuse.
- Fix the relevant success, failure and lifetime checks and any comparison bounds needed to judge the candidate. Preserve the recorded concurrency and lifetime contracts.

Failure modes to reject
- Historical ToolSupport paths, footprint counts or old receipts are treated as current without tracing actual callers/build inputs.

Start the first ready production change in the same session once its callers, required inputs and invariants are understood. Keep only the plan details or evidence needed for decisions that still depend on them.

Once this stage's deliverables and required acceptance checks are complete, delete the entire stage section from the plan in the same change, including this prompt. Deletion marks completion. Remove its completed queue and closure entries, repair links and keep the remaining stage numbers. For partial delivery, keep only the unmet work and checks.
```

## Stage 1: Retire general multi-project discovery as one cross-module system

Decisions: TS-02.

**Implementation prompt:**

```text
Implement Stage 1 of Docs/Implementation/PortfolioReduction/10_ToolSupport.md: Retire general multi-project discovery as one cross-module system.
Use the Stage protocol in Docs/Implementation/PortfolioReduction/README.md. Read this module plan and its relevant guides and receipts, refresh actual callers and preserve concurrent work.

If policy denies an action, skip it without retrying or bypassing the denial. If a prerequisite or check is unavailable, leave only the dependent change or qualification open. Record the specific blocker and resume condition in the existing plan, then deliver the next independent item in scope from the stage queue during this session.

Required delivery:
Fix user-product selection to Showcase across ToolSupport, Core/product composition, Launcher, cookers, CMake and packaging. Remove project enumeration/selection/fallback state and duplicate discovery. Keep internal Engine/shared shader domains, standalone Launcher and required source/cooked root distinction; they are not extra user projects.

Implementation rules
- Follow the surviving-design and retirement closure in this plan through real producers, consumers, build and active outputs. Preserve retained behavior, concurrency, lifetimes and external ABI. Retire replaced internal paths with their consumers.
- Apply this plan's cleanup stage to the affected code. Remove noncritical logs, diagnostics, throws, catches, error handling, checks, asserts and UI copy. Keep critical behavior at its owner and add no clutter. Follow the shared NVIDIA-backed protection rules. Add no diagnostics, logs, assertions or validation checks in Renderer or RHI.

Acceptance criteria
- Reference shape. Study Epic module organization in Docs/References.md#code-style and Donut dependency composition and NVRHI build in Docs/References.md#integration-precedents. Host composition selects Showcase once and passes concrete paths to shared tools. Eliminate independent discovery and mirrors in callers while preserving internal shader domains and package-relative roots.
- Low-complexity acceptance. Read the affected call path at the owning boundary. Intent names and explicit inputs and results show orchestration as ordered steps. Each function has one responsibility and each file groups one cohesive capability or lifetime. Split long mixed-level functions and god files by responsibility. Remove forwarding-only splits and duplicated state. Apply Docs/CodeStyle.md#templates. Avoid new Sparkle-owned templates and replace avoidable existing ones in the affected path with concrete types and named operations.
- Source and relocated reviewer products identify Showcase without scanning for another project. Explicit path overrides work; a missing developer source catalog does not block a prepared runtime. No hidden ALL/project selector remains in retained entry points; roots have one authority with Core stage 2.

Failure modes to reject
- Showcase-only policy leaves project/ALL selectors or duplicate root discovery alive elsewhere.
- Internal Engine/shared-shader/standalone Launcher boundaries are mistaken for extra projects and deleted.

Run focused checks through the changed owners and real retained callers using the shared protocol. Record the observed results, source and input identity, net footprint including added and moved code, and unmet acceptance.

Once this stage's deliverables and required acceptance checks are complete, delete the entire stage section from the plan in the same change, including this prompt. Deletion marks completion. Remove its completed queue and closure entries, repair links and keep the remaining stage numbers. For partial delivery, keep only the unmet work and checks.
```

## Stage 2: Flatten presentation and delete unused admission branches

Decisions: TS-03, TS-04.

**Implementation prompt:**

```text
Implement Stage 2 of Docs/Implementation/PortfolioReduction/10_ToolSupport.md: Flatten presentation and delete unused admission branches.
Use the Stage protocol in Docs/Implementation/PortfolioReduction/README.md. Read this module plan and its relevant guides and receipts, refresh actual callers and preserve concurrent work.

If policy denies an action, skip it without retrying or bypassing the denial. If a prerequisite or check is unavailable, leave only the dependent change or qualification open. Record the specific blocker and resume condition in the existing plan, then deliver the next independent item in scope from the stage queue during this session.

Required delivery:
Use explicit retained scene entries, removing unneeded family/add-on variant presentation fields and their UI/parser branches. Preserve actual Knight/base/Curtains preparation dependencies until its fixed recipe owns them, plus source availability/manual-download errors and integrity checks needed by retained packs. Delete policy only after its last consumer vanishes; removed catalog data alone is not proof of dead code.

Implementation rules
- Follow the surviving-design and retirement closure in this plan through real producers, consumers, build and active outputs. Preserve retained behavior, concurrency, lifetimes and external ABI. Retire replaced internal paths with their consumers.
- Apply this plan's cleanup stage to the affected code. Remove noncritical logs, diagnostics, throws, catches, error handling, checks, asserts and UI copy. Keep critical behavior at its owner and add no clutter. Follow the shared NVIDIA-backed protection rules. Add no diagnostics, logs, assertions or validation checks in Renderer or RHI.

Acceptance criteria
- Reference shape. Study Qt 6.11 item views in Docs/References.md#integration-precedents and Epic module organization in Docs/References.md#code-style. Pass explicit selected scene metadata into the current view model while source availability stays with its domain owner. Remove obsolete presentation fields through parser and view, with one permission/acquisition path.
- Low-complexity acceptance. Read the affected call path at the owning boundary. Intent names and explicit inputs and results show orchestration as ordered steps. Each function has one responsibility and each file groups one cohesive capability or lifetime. Split long mixed-level functions and god files by responsibility. Remove forwarding-only splits and duplicated state. Apply Docs/CodeStyle.md#templates. Avoid new Sparkle-owned templates and replace avoidable existing ones in the affected path with concrete types and named operations.
- All ten selected scenes resolve/cook/launch and acquisition failures identify the real missing input. Dependency graph contains required Knight inputs, no retired Candles/future add-on route. Tool startup/progress remains shared and thread-safe rather than copied into each executable.

Failure modes to reject
- Flattened presentation drops real Knight/base/Curtains preparation or useful acquisition failures.
- Unused policy remains behind hidden fields, or shared startup/path/progress code is copied into each tool.

Run focused checks through the changed owners and real retained callers using the shared protocol. Record the observed results, source and input identity, net footprint including added and moved code, and unmet acceptance.

Once this stage's deliverables and required acceptance checks are complete, delete the entire stage section from the plan in the same change, including this prompt. Deletion marks completion. Remove its completed queue and closure entries, repair links and keep the remaining stage numbers. For partial delivery, keep only the unmet work and checks.
```

## Cleanup stage

**Implementation prompt:**

```text
Implement the cleanup stage in Docs/Implementation/PortfolioReduction/10_ToolSupport.md. Review Tools/Support/ToolSupport and shared tool-facing entry points across the whole owner and its real callers. Ship ready deletions in the current session.

Follow the shared cleanup rules in Docs/Implementation/PortfolioReduction/README.md. Remove noncritical diagnostics, logs, throws, catches, error handling, checks, asserts and unnecessary UI copy, including exclusive support code. Preserve critical failures and protected graphics evidence. Add no diagnostics, logs, assertions or validation checks in Renderer or RHI.

Start with console formatting, project/artifact discovery, progress and child-process helpers. Remove unused severity variants, report helpers, repeated preflight and propagated error text when the owner already provides it. Keep machine-readable progress, actionable shared errors and paths/results that live callers use.

Exercise one real tool and the affected Launcher or downstream consumer. Confirm that the retained output contract still parses and a failed tool produces a useful error.

Skip any policy-denied action. If evidence or a prerequisite is unavailable, defer only the affected removal and deliver the next independent cut. Run the focused checks through existing tools, record the net removal.

Acceptance criteria
- Reference shape. Study Epic module organization and NVIDIA engineering standards in Docs/References.md#code-style. Tools call the named process, path or progress mechanism directly. Remove unused severity/formatting and preflight wrappers without collecting catalog policy, process supervision and GUI formatting in a general helper file.
- Low-complexity acceptance. Read the affected call path at the owning boundary. Intent names and explicit inputs and results show orchestration as ordered steps. Each function has one responsibility and each file groups one cohesive capability or lifetime. Split long mixed-level functions and god files by responsibility. Remove forwarding-only splits and duplicated state. Review existing Sparkle-owned templates across the module and replace avoidable ones with concrete types and named operations. Keep only the narrow generic boundary justified by its actual callers.

Once this stage's deliverables and required acceptance checks are complete, delete the entire stage section from the plan in the same change, including this prompt. Deletion marks completion. Remove its completed queue and closure entries, repair links and keep the remaining stage numbers. For partial delivery, keep only the unmet work and checks.
```

## Ownership handover

Before closing the last stage, read the surviving implementation with its callers and explain its data flow, invariants, threading, failures and destruction in plain source-oriented terms. Remove newly unused state/types/files/build membership, temporary validation code and duplicated comments/docs. Keep evidence outside active plans and current architecture guidance with its proper owner. The shared completion gate applies even to an all-retained module; do not invent deletions to satisfy a line quota.

Take the next ready implementation prompt. Prune verified actions and continue independent work while any checks stay open.
