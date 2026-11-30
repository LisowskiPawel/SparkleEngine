# Editor: staged reduction plan

[Execution order and shared delivery rules](README.md) | [Closed scope record](../PortfolioScopeDecisions.md) | [Engineering](../../Engineering.md)

Use the [shared stage protocol](README.md#stage-protocol) and [frozen design and check inputs](../../../build/validation/portfolio-editor-stage0-20261128/REPORT.md). The remaining gates are listed in execution order.

**Execution order: 02 of 21 (first focused visit).** Continue with Stages 1-2 in Wave 1. Resume / dependency: Stages 3-4 in Wave 6, with GameFramework stage 3 and its loading contract. Use the [stage queue](README.md#suggested-execution-order) for ready work. Dominant owners can change this module earlier as part of an owned change.

## Outcome and ownership

Keep a polished scene-inspection and editing frontend with a direct path from immutable observations to game-owned edits and approved persistence.

**Retain:** Outliner, live transforms/visibility/material variants/cameras/lights, render/effect controls, undo/redo and drag coalescing, console execution/history, compile/reload, screenshot/capture launch, preferences, custom title bar and existing generated icons. Maintainer saves persist approved fields; reviewer changes remain in-session.

**Target flow:** UI reads immutable world views -> typed edits reach the game-thread owner -> accepted state publishes to Renderer; explicit maintainer save writes the narrow level schema.

Dominant execution owner for: ED-01, ED-02, ED-03, ED-04, ED-05, ED-06, ED-07, ED-08, ED-09, ED-10, ED-11, ED-12, ED-13, ED-14, ED-15, ED-16, ED-17, ED-18, ED-19, ED-20, ED-21, ED-22, ED-23, ED-24. Cross-module deletion/refactoring is authorized for this owner's complete system; keep touched module dependency/lifetime rules.

## Adapt the surviving design

- **Remaining frontend:** narrow selection/query contracts and frame data to the outliner, selected property controls, rendering options and console execution/history. Keep custom chrome/icons and the accepted controls.
- **One edit/save path:** immutable world observations feed the UI; typed edits are applied by the game owner. Maintainer persistence uses source-qualified identities and one narrow level writer. Reviewer edits stay in-session. Keep undo/coalescing and asynchronous preparation without copying the world or creating a second authoring model.

**Structural acceptance:** follow selection -> observation -> edit -> publication -> undo and maintainer save through real callers. Confirm package edits reset, no retired query/update work runs per frame, and added ED-23 code is charged to the footprint. Reject a UI-owned world mirror or a compatibility persistence layer.

**References used in the stages.** [Code organization examples](../../References.md#code-style), [Integration precedents](../../References.md#integration-precedents). Each prompt identifies the counterpart and the local source shape to accept.

Apply the [shared before/after design gate](README.md#reshape-the-surviving-design) within the existing owning stages; these requirements do not authorize additional feature cuts.

## Footprint and reduction obligation

Containing module baseline: **152 files / 12,005 physical code/script lines**. Assigned cross-module whole-file retirement candidates: **24 files / 2,394 lines**; assigned shared spans: **35 lines in 2 files**. These are unique allocations from the [ledger](README.md#footprint-and-size-targets), not a guaranteed net diff. Required replacements/callers, moved code and new retained behavior are accounted there. Data-only changes do not count as native code savings.

Measured containing scopes that need a smaller replacement (overlapping; **not deletable totals**):

| Decision | Existing shared/replacement scope |
| --- | --- |
| ED-24 | 2 files / 497 lines |

## Named retirement closure

These are source-audit seeds for the owning stages, including indirect code/build/data paths. Follow the shared last-consumer fixed-point procedure; names alone are not a blind delete list. Refresh actual callers before editing. Remove a closure row only when its owning stage is verified complete; split a partially delivered row rather than retain a completed diary. Full third-party runtime/build removals require their own last-consumer proof.

| Decision / owning stage | Direct system and secondary retirement to close | Protected surviving consumers / boundary |
| --- | --- | --- |
| ED-24; stage 3 | Reviewer-bundle scene writes. Qualify the final relocated reviewer archive against the source-only save gate and inspect the final paired writer for any package authoring route. | ED-22/23 explicit writable-source saves, live edits/undo, per-user settings and reload/reset; do not delete the shared level writer. |
| ED-23; stage 3 | Do not grow a second save/session/persistence framework while adding the approved overrides: consolidate source-qualified identity, projection and writer callers; remove obsolete save-field mirrors. | This is accepted new implementation work, not a deletion credit. Preserve correct identity, undo, explicit maintainer saves and reviewer in-session edits. |

## Stage 1: Delete mesh, texture and shader inspection subsystems

Decisions: ED-12, ED-13, ED-14. The [retirement receipt](../../../build/validation/portfolio-editor-stage1-20261128/REPORT.md) and [DLL follow-up](../../../build/validation/portfolio-editor-stage1-followup-20261128/REPORT.md) bind the completed work. Finish qualification against the current source/build and matching cooked inputs.

1. Inspect a staged reviewer package for required runtime binaries and the absence of retired inspection files and sidecars. Finish selected-stack qualification with BuildPackaging when that identity is available.
2. Exercise the remaining view and lifetime cases on D3D12 and Vulkan. Check D3D12 GBuffer Diffuse, atlas growth and stale handles, and resize, minimize, map change and close during delayed viewport readback or texture upload. Show independent worker overlap with the frozen settings. Observe native replay and any required provider cells. Keep the final external consumer of the exported memory snapshot unresolved until its owner supplies evidence.
3. Reject malformed reflection through the real shader reload owner and confirm that the accepted generation remains usable.
4. Rebuild the frozen pre-cut source for the original visual reference and collect matched candidate images, load/frame percentiles and allocation observations on the frozen map matrix. Apply the [recorded sampling rules and bounds](../../../build/validation/portfolio-editor-stage0-20261128/CHECKS.md#inputs-and-numeric-bounds-fixed-before-a-candidate). Record unsupported cells explicitly and retain their gates. Once the outstanding cells pass, remove this stage and repair the queue links.

**Implementation prompt:**

```text
Continue Editor Stage 1 qualification in Docs/Implementation/PortfolioReduction/02_Editor.md. Use the linked receipts and run the remaining relevant checks above on matching current inputs. Reuse the existing build, renderer and shader owners. Record the observed checks.

If policy denies an action, skip it without retrying or bypassing the denial. If a prerequisite or check is unavailable, leave only the dependent change or qualification open. Record the specific blocker and resume condition in the existing plan, then deliver the next independent item in scope from the stage queue during this session.

Apply this plan's cleanup stage to the affected code. Remove noncritical logs, diagnostics, throws, catches, error handling, checks, asserts and UI copy. Keep critical behavior at its owner and add no clutter. Follow the shared NVIDIA-backed protection rules. Add no diagnostics, logs, assertions or validation checks in Renderer or RHI.

Acceptance criteria
- Reference shape. Study Epic module organization in Docs/References.md#code-style and Slang session and reflection APIs in Docs/References.md#integration-precedents. Trace toolbar/panel actions to narrow Editor commands, compiler/reflection owners and native outputs. The frontend keeps the reload action and its result, with no inspection model or duplicate reflection work.
- Low-complexity acceptance. Trace the delivered call path through its real consumer. Confirm intent-named orchestration, one responsibility per function and cohesive capability or lifetime files. Flag mixed-level functions or god files in the owning stage and keep independent qualification moving. Apply Docs/CodeStyle.md#templates to any code changes. Review avoidable templates with the owning cleanup stage and continue independent verification.

Once this stage's deliverables and required acceptance checks are complete, delete the entire stage section from the plan in the same change, including this prompt. Deletion marks completion. Remove its completed queue and closure entries, repair links and keep the remaining stage numbers. For partial delivery, keep only the unmet work and checks.
```

## Stage 2: Remove property search and console completion

Decisions: ED-19, ED-20. The [Stage 2 receipt](../../../build/validation/portfolio-editor-stage2-20261128/REPORT.md) records the cut, build and passing checks. Finish the remaining interactive qualification on the current candidate.

1. Exercise the retained Details controls with camera, light, sky, static and skeletal mesh, and variant selections. Confirm typed edit and publication through the selected controls, selection change ending a drag, separate entities with the same interaction key, generation replacement, and initial variant undo.
2. Verify the retained Outliner and Settings search widgets, console filter/copy/clear, keyboard Up/Down with draft restoration, and visible command failures. Exercise live compile with and without symbols and confirm explicit reload through the actual shader owner. The [frozen checks](../../../build/validation/portfolio-editor-stage0-20261128/CHECKS.md#stage-2) specify the unobserved input cases.

**Implementation prompt:**

```text
Continue Editor Stage 2 qualification in Docs/Implementation/PortfolioReduction/02_Editor.md. Run the remaining interactive checks above through the actual Editor and shader owners, using the linked controls. Record the observed checks.

If policy denies an action, skip it without retrying or bypassing the denial. If a prerequisite or check is unavailable, leave only the dependent change or qualification open. Record the specific blocker and resume condition in the existing plan, then deliver the next independent item in scope from the stage queue during this session.

Apply this plan's cleanup stage to the affected code. Remove noncritical logs, diagnostics, throws, catches, error handling, checks, asserts and UI copy. Keep critical behavior at its owner and add no clutter. Follow the shared NVIDIA-backed protection rules. Add no diagnostics, logs, assertions or validation checks in Renderer or RHI.

Acceptance criteria
- Reference shape. Study Epic module organization and NVIDIA engineering standards in Docs/References.md#code-style. Follow Details edits from UI controls to the typed world command and console input to its existing command owner. Inspect retained panels for direct intent flow without resurrecting search/completion controllers.
- Low-complexity acceptance. Trace the delivered call path through its real consumer. Confirm intent-named orchestration, one responsibility per function and cohesive capability or lifetime files. Flag mixed-level functions or god files in the owning stage and keep independent qualification moving. Apply Docs/CodeStyle.md#templates to any code changes. Review avoidable templates with the owning cleanup stage and continue independent verification.

Once this stage's deliverables and required acceptance checks are complete, delete the entire stage section from the plan in the same change, including this prompt. Deletion marks completion. Remove its completed queue and closure entries, repair links and keep the remaining stage numbers. For partial delivery, keep only the unmet work and checks.
```

## Stage 3: Bound maintainer persistence and forbid package authoring

Decisions: ED-22, ED-23, ED-24.

The [Stage 3 evidence](../../../build/validation/portfolio-editor-stage3-20261128/REPORT.md) records the current save baseline, recook identity checks, and source-only save admission. Resume durable overrides with [SceneCooker Stage 2](14_SceneCooker.md#stage-2-deliver-one-prepared-knight-scene-and-remove-runtime-multi-asset-composition) and [GameFramework Stage 3](05_GameFramework.md#stage-3-simplify-level-description-and-immutable-view-publication). Re-run the [transform, visibility and material-variant example](../../../build/validation/portfolio-editor-stage0-20261128/example.json) with the prepared identity through the real importer, cook, Editor edit and reload flow.

**Implementation prompt:**

```text
Implement Stage 3 of Docs/Implementation/PortfolioReduction/02_Editor.md: Bound maintainer persistence and forbid package authoring.
Use the Stage protocol in Docs/Implementation/PortfolioReduction/README.md. Read this module plan and its relevant guides and receipts, refresh actual callers and preserve concurrent work.

If policy denies an action, skip it without retrying or bypassing the denial. If a prerequisite or check is unavailable, leave only the dependent change or qualification open. Record the specific blocker and resume condition in the existing plan, then deliver the next independent item in scope from the stage queue during this session.

Required delivery:
With GameFramework stage 3, retain one explicit save projection and small writer for camera/light/sky plus approved per-object transform/visibility/material overrides. Reuse source-qualified cooked node/object identity; runtime EntityId or pointer values are not persistent keys. Reject/reset overrides when source identity no longer matches. Preserve the existing source-only save gate in the paired writer and validate the relocated reviewer archive. Keep reviewer edits in-session and use one level document and writer.

Implementation rules
- Follow the surviving-design and retirement closure in this plan through real producers, consumers, build and active outputs. Preserve retained behavior, concurrency, lifetimes and external ABI. Retire replaced internal paths with their consumers.
- Apply this plan's cleanup stage to the affected code. Remove noncritical logs, diagnostics, throws, catches, error handling, checks, asserts and UI copy. Keep critical behavior at its owner and add no clutter. Follow the shared NVIDIA-backed protection rules. Add no diagnostics, logs, assertions or validation checks in Renderer or RHI.

Acceptance criteria
- Reference shape. Study Epic module organization in Docs/References.md#code-style. The menu requests a save, GameFramework projects the approved fields, and the level writer performs persistence. Source-qualified keys cross the boundary directly with no UI serializer, second format or broad save file.
- Low-complexity acceptance. Read the affected call path at the owning boundary. Intent names and explicit inputs and results show orchestration as ordered steps. Each function has one responsibility and each file groups one cohesive capability or lifetime. Split long mixed-level functions and god files by responsibility. Remove forwarding-only splits and duplicated state. Apply Docs/CodeStyle.md#templates. Avoid new Sparkle-owned templates and replace avoidable existing ones in the affected path with concrete types and named operations.
- An explicit maintainer save/reload restores the selected fields and undo semantics remain correct. Reordered/replaced source identities cannot silently edit another object. Failed save preserves accepted document bytes. A relocated reviewer bundle supports all live edits but writes no scene data; reload restores defaults. Record ED-23 added lines separately: this approved new behavior is not deletion savings.

Failure modes to reject
- Saved runtime IDs/indices silently target another object after source changes.
- Reviewer edits modify supplied scene files, or a failed maintainer save corrupts accepted data.

Run focused checks through the changed owners and real retained callers using the shared protocol. Record the observed results, source and input identity, net footprint including added and moved code, and unmet acceptance.

Once this stage's deliverables and required acceptance checks are complete, delete the entire stage section from the plan in the same change, including this prompt. Deletion marks completion. Remove its completed queue and closure entries, repair links and keep the remaining stage numbers. For partial delivery, keep only the unmet work and checks.
```

## Stage 4: Consolidate retained frontend ownership

Decisions: ED-01, ED-08, ED-10, ED-17, ED-18.

**Implementation prompt:**

```text
Implement Stage 4 of Docs/Implementation/PortfolioReduction/02_Editor.md: Consolidate retained frontend ownership.
Use the Stage protocol in Docs/Implementation/PortfolioReduction/README.md. Read this module plan and its relevant guides and receipts, refresh actual callers and preserve concurrent work.

If policy denies an action, skip it without retrying or bypassing the denial. If a prerequisite or check is unavailable, leave only the dependent change or qualification open. Record the specific blocker and resume condition in the existing plan, then deliver the next independent item in scope from the stage queue during this session.

Required delivery:
Collapse forwarding-only controllers and duplicate derived view state exposed by the cuts, using existing Editor composition owners. Keep custom title/hit testing, icon catalog/lifetime and the working console, preferences and undo command set. Coordinate GF-09 loading/empty failure UI without adding a second world-lifecycle owner.

Implementation rules
- Follow the surviving-design and retirement closure in this plan through real producers, consumers, build and active outputs. Preserve retained behavior, concurrency, lifetimes and external ABI. Retire replaced internal paths with their consumers.
- Apply this plan's cleanup stage to the affected code. Remove noncritical logs, diagnostics, throws, catches, error handling, checks, asserts and UI copy. Keep critical behavior at its owner and add no clutter. Follow the shared NVIDIA-backed protection rules. Add no diagnostics, logs, assertions or validation checks in Renderer or RHI.

Acceptance criteria
- Reference shape. Study Epic module organization and NVIDIA engineering standards in Docs/References.md#code-style. Panels compose recognizable actions and render views while existing transaction, preference and console owners perform their mechanics. Remove forwarding controllers without combining unrelated state or workflows in one frontend file.
- Low-complexity acceptance. Read the affected call path at the owning boundary. Intent names and explicit inputs and results show orchestration as ordered steps. Each function has one responsibility and each file groups one cohesive capability or lifetime. Split long mixed-level functions and god files by responsibility. Remove forwarding-only splits and duplicated state. Apply Docs/CodeStyle.md#templates. Avoid new Sparkle-owned templates and replace avoidable existing ones in the affected path with concrete types and named operations.
- Native window interaction, DPI, icons, selection/undo and in-process map switching work on both APIs. UI observes snapshots and edits execute on the world owner; no render/global-world lock is introduced. Specialist can trace one edit and one saved property without walking obsolete diagnostic layers.

Failure modes to reject
- Wrapper cleanup changes the retained title bar/icons/DPI interaction or drops undo coalescing.
- Map failure exposes a partial world or a new UI/render lock serializes observations and edits.

Run focused checks through the changed owners and real retained callers using the shared protocol. Record the observed results, source and input identity, net footprint including added and moved code, and unmet acceptance.

Once this stage's deliverables and required acceptance checks are complete, delete the entire stage section from the plan in the same change, including this prompt. Deletion marks completion. Remove its completed queue and closure entries, repair links and keep the remaining stage numbers. For partial delivery, keep only the unmet work and checks.
```

## Cleanup stage

**Implementation prompt:**

```text
Implement the cleanup stage in Docs/Implementation/PortfolioReduction/02_Editor.md. Review Engine/Editor across the whole owner and its real callers. Ship ready deletions in the current session.

Follow the shared cleanup rules in Docs/Implementation/PortfolioReduction/README.md. Remove noncritical diagnostics, logs, throws, catches, error handling, checks, asserts and unnecessary UI copy, including exclusive support code. Preserve critical failures and protected graphics evidence. Add no diagnostics, logs, assertions or validation checks in Renderer or RHI.

Start with Outliner, Details, console, shader results, preferences and level status. Delete redundant tooltip or hover text, hidden explanatory or debug copy, repeated status and panel-side exception relogging. Remove fields and formatting used only to present deleted copy. Keep discoverable controls, accessible names, actionable failures, save and undo/redo behavior, and meaningful capture controls.

Exercise affected actions from the Editor with keyboard as well as pointer where relevant. Check an actionable failure and that save, undo and tool state still behave as required.

Skip any policy-denied action. If evidence or a prerequisite is unavailable, defer only the affected removal and deliver the next independent cut. Run the focused checks through existing tools, record the net removal.

Acceptance criteria
- Reference shape. Study Epic module organization and NVIDIA engineering standards in Docs/References.md#code-style. Trace each removed hover/status field through its panel and action. The existing command/result owner supplies needed feedback and the panel owns concise presentation, with no hidden copy model or giant UI handler.
- Low-complexity acceptance. Read the affected call path at the owning boundary. Intent names and explicit inputs and results show orchestration as ordered steps. Each function has one responsibility and each file groups one cohesive capability or lifetime. Split long mixed-level functions and god files by responsibility. Remove forwarding-only splits and duplicated state. Review existing Sparkle-owned templates across the module and replace avoidable ones with concrete types and named operations. Keep only the narrow generic boundary justified by its actual callers.

Once this stage's deliverables and required acceptance checks are complete, delete the entire stage section from the plan in the same change, including this prompt. Deletion marks completion. Remove its completed queue and closure entries, repair links and keep the remaining stage numbers. For partial delivery, keep only the unmet work and checks.
```

## Ownership handover

Before closing the last stage, read the surviving implementation with its callers and explain its data flow, invariants, threading, failures and destruction in plain source-oriented terms. Remove newly unused state/types/files/build membership, temporary validation code and duplicated comments/docs. Keep evidence outside active plans and current architecture guidance with its proper owner. The shared completion gate applies even to an all-retained module; do not invent deletions to satisfy a line quota.

Take the next ready implementation prompt. Prune verified actions and continue independent work while any checks stay open.
