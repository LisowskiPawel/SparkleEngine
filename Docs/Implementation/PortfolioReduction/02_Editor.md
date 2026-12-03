# Editor: staged reduction plan

[Execution order and shared delivery rules](README.md) | [Closed scope record](../PortfolioScopeDecisions.md) | [Engineering](../../Engineering.md)

Use the [shared stage protocol](README.md#stage-protocol) and [frozen design and check inputs](../../../build/validation/portfolio-editor-stage0-20261128/REPORT.md). The remaining gates are listed in execution order.

**Execution order: 02 of 21 (first focused visit).** Continue with Stages 1-2 in Wave 1. Resume / dependency: Stages 3-4 in Wave 6, with GameFramework stage 3 and its loading contract. Use the [stage queue](README.md#suggested-execution-order) for ready work. Dominant owners can change this module earlier as part of an owned change.

## Outcome and ownership

Keep a polished scene-inspection and editing frontend with a direct path from immutable observations to game-owned edits and approved persistence.

**Retain:** Outliner, live transforms/visibility/material variants/cameras/lights, render/effect controls, undo/redo and drag coalescing, console execution and recall, compile/reload, screenshot/capture launch, preferences, custom title bar and existing generated icons. Maintainer saves persist approved fields; reviewer changes remain in-session.

**Target flow:** UI reads immutable world views -> typed edits reach the game-thread owner -> accepted state publishes to Renderer; explicit maintainer save writes the narrow level schema.

Dominant execution owner for: ED-01, ED-02, ED-03, ED-04, ED-05, ED-06, ED-07, ED-08, ED-09, ED-10, ED-11, ED-12, ED-13, ED-14, ED-15, ED-16, ED-17, ED-18, ED-19, ED-20, ED-21, ED-22, ED-23, ED-24. Cross-module deletion/refactoring is authorized for this owner's complete system; keep touched module dependency/lifetime rules.

## Adapt the surviving design

- **Remaining frontend:** narrow selection/query contracts and frame data to the outliner, selected property controls, rendering options and console execution and recall. Keep custom chrome/icons and the accepted controls.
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
| ED-24; stage 3 | Qualify the source-only save gate on the final relocated reviewer archive after BuildPackaging supplies its reviewed input inventory. | Live edits, undo, reload and per-user settings. |
| ED-23; stage 3 | Finish the frozen source-object and document admission cases at scale. | Approved persistence, correct object binding before publication and undo. |

## Stage 1: Delete mesh, texture and shader inspection subsystems

Decisions: ED-12, ED-13, ED-14. The [retirement receipt](../../../build/validation/portfolio-editor-stage1-20261128/REPORT.md) and [DLL follow-up](../../../build/validation/portfolio-editor-stage1-followup-20261128/REPORT.md) bind the completed work. Finish qualification against the current source/build and matching cooked inputs.

1. Inspect a staged reviewer package for required runtime binaries and the absence of retired inspection files and sidecars. Finish selected-stack qualification with BuildPackaging when that identity is available.
2. Exercise the remaining view and lifetime cases on D3D12 and Vulkan. Check D3D12 GBuffer Diffuse, atlas growth and stale handles, and resize, minimize, map change and close during delayed viewport readback or texture upload. Show independent worker overlap with the frozen settings. Observe native replay and any required provider cells. Keep the final external consumer of the exported memory snapshot unresolved until its owner supplies evidence.
3. Load a local test fixture with invalid shader reflection data through the Editor shader reload path. Confirm that reload rejects the candidate and the accepted shaders remain usable.
4. Rebuild the frozen pre-cut source for the original visual reference and collect matched candidate images, load/frame percentiles and allocation observations on the frozen map matrix. Apply the [recorded sampling rules and bounds](../../../build/validation/portfolio-editor-stage0-20261128/CHECKS.md#inputs-and-numeric-bounds-fixed-before-a-candidate). Record unsupported cells explicitly and retain their gates. Once the outstanding cells pass, remove this stage and repair the queue links.

**Implementation prompt:**

```text
Continue Editor Stage 1 qualification in Docs/Implementation/PortfolioReduction/02_Editor.md. Use the linked receipts and run the remaining relevant checks above on matching current inputs. Reuse the existing build, renderer and shader owners. Record the observed checks.

Apply the shared Stage protocol in Docs/Implementation/PortfolioReduction/README.md#stage-protocol.

Apply this plan's cleanup rules to the affected Editor code.

Acceptance criteria
- Reference shape. Study Epic module organization in Docs/References.md#code-style and Slang session and reflection APIs in Docs/References.md#integration-precedents. Trace toolbar/panel actions to narrow Editor commands, compiler/reflection owners and native outputs. The frontend keeps the reload action and its result, with no inspection model or duplicate reflection work.
```

## Stage 2: Remove property search and console completion

Decisions ED-19 and ED-20. The read-only `SetCVar` case in the [frozen checks](../../../build/validation/portfolio-editor-stage0-20261128/CHECKS.md#stage-2) needs a supported read-only CVar registration. The DevelopmentEditor candidate has no such registration. [Interactive qualification](../../../build/validation/portfolio-editor-stage2-20261130/REPORT.md)

## Stage 3: Bound maintainer persistence and forbid package authoring

Open decisions ED-22, ED-23 and ED-24. Use the [owner and Editor receipt](../../../build/validation/portfolio-editor-stage3-20261130/REPORT.md) for the earlier observations and the [current save and reopen checks](../../../build/validation/portfolio-reduction/unversioned-contracts-20261203/REPORT.md) for the current document contract.

1. Exercise saved camera and lighting choices, invalid object references after a recook, and the largest valid scene in the [frozen checks](../../../build/validation/portfolio-editor-stage0-20261128/CHECKS.md#stage-3). The level document stores the authored choices and references used by the current loader. Use the same writer and [GameFramework Stage 3](05_GameFramework.md#stage-3-simplify-level-description-and-immutable-view-publication).
2. Observe storage exhaustion during temporary output and confirm the full Editor shutdown bound with a pending save.
3. Qualify the final relocated ShippingEditor reviewer archive once [BuildPackaging](09_BuildPackaging.md) supplies its reviewed release input inventory and matching products. Repeat the source-only admission, live edits, reset and supplied-file hash checks on that archive.

## Stage 4: Consolidate retained frontend ownership

Finish the outstanding window and input cells in the [frozen checks](../../../build/validation/portfolio-editor-stage0-20261128/CHECKS.md#stage-4-and-cross-stage-retained-contract-coverage). The available display ran at 96 DPI. The 150% and 200% title-bar, icon and input checks need a desktop at those scales on both APIs. At 100%, finish D3D12 title-button restore, active input focus-loss and atlas retirement. [Stage 4 qualification](../../../build/validation/portfolio-editor-stage4-20261201/REPORT.md)

## Cleanup stage

Review `SceneSkyInspector::Build` where sky override, field conversion and transaction submission meet. Review concrete value parsing overloads in `EditorViewportSettingsSerialization.cpp` while keeping the shared settings field list.

**Implementation prompt:**

```text
Implement the cleanup stage in Docs/Implementation/PortfolioReduction/02_Editor.md. Review Engine/Editor across the whole owner and its real callers. Ship ready deletions in the current session.

Apply the shared Stage protocol in Docs/Implementation/PortfolioReduction/README.md#stage-protocol.

Start with Outliner, Details, console, shader results, preferences and level status. Delete redundant tooltip or hover text, hidden explanatory or debug copy, repeated status and panel-side exception relogging. Remove fields and formatting used only to present deleted copy. Keep discoverable controls, accessible names, actionable failures, save and undo/redo behavior, and meaningful capture controls.

Exercise affected actions from the Editor with keyboard as well as pointer where relevant. Check an actionable failure and that save, undo and tool state still behave as required.

Acceptance criteria
- Reference shape. Study Epic module organization and NVIDIA engineering standards in Docs/References.md#code-style. Trace each removed hover/status field through its panel and action. The existing command/result owner supplies needed feedback and the panel owns concise presentation, with no hidden copy model or giant UI handler.
```

## Ownership handover

Before closing the last stage, read the surviving implementation with its callers and explain its data flow, invariants, threading, failures and destruction in plain source-oriented terms. Remove newly unused state/types/files/build membership, temporary validation code and duplicated comments/docs. Keep evidence outside active plans and current architecture guidance with its proper owner. The shared completion gate applies even to an all-retained module; do not invent deletions to satisfy a line quota.

Take the next ready implementation prompt. Prune verified actions and continue independent work while any checks stay open.
