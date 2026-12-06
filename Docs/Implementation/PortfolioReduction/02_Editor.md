# Editor: staged reduction plan

[Execution order and shared delivery rules](README.md) | [Closed scope record](../PortfolioScopeDecisions.md) | [Engineering](../../Engineering.md)

Use the [shared stage protocol](README.md#stage-protocol) and [frozen design and check inputs](../../../build/validation/portfolio-editor-stage0-20261128/REPORT.md). The remaining gates are listed in execution order.

**Execution order: 02 of 21 (first focused visit).** Continue with Stages 1-2 in Wave 1 and Stages 3-4 in Wave 6. Use the [stage queue](README.md#suggested-execution-order) for ready work. Dominant owners can change this module earlier as part of an owned change.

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

Decisions: ED-12, ED-13, ED-14. Use the [retirement receipt](../../../build/validation/portfolio-editor-stage1-20261128/REPORT.md), [DLL follow-up](../../../build/validation/portfolio-editor-stage1-followup-20261128/REPORT.md) and [current qualification receipt](../../../build/validation/portfolio-editor-stage1-20261205/REPORT.md).

1. Inspect the final staged reviewer package for the runtime inventory and absence of retired inspection files and sidecars. Finish selected-stack qualification with BuildPackaging when it supplies matching products.
2. Exercise the remaining view and lifetime cases on D3D12 and Vulkan. Check D3D12 GBuffer Diffuse on the current candidate, atlas growth and stale handles, and resize, minimize, map change and close during delayed viewport readback or texture upload. Show independent worker overlap with the frozen settings. The recorded RenderDoc files replayed. Keep outstanding provider cells and the final external consumer of the exported memory snapshot with their owners.
3. Use a disposable local SparkleEngine workspace. With a matching build and cook running, reload a test copy of the cooked shader map whose reflection record refers past the resource binding table. Verify that the Editor reports the invalid record and continues rendering with the last accepted shaders. Restore the fixture files after the check.
4. Rebuild the frozen pre-cut source for the original visual reference and collect matched candidate images, load/frame percentiles and allocation observations on the frozen map matrix. Apply the [recorded sampling rules and bounds](../../../build/validation/portfolio-editor-stage0-20261128/CHECKS.md#inputs-and-numeric-bounds-fixed-before-a-candidate). Record unsupported cells explicitly and retain their gates. Once the outstanding cells pass, remove this stage and repair the queue links.

**Implementation prompt:**

```text
Continue Editor Stage 1 qualification in Docs/Implementation/PortfolioReduction/02_Editor.md. Work in the local SparkleEngine checkout and use a disposable local workspace for edited test fixtures. Use the linked receipts and run the remaining checks above with matching build and cooked inputs. Reuse the existing build, Renderer and ShaderCompiler owners. Record the input identities, observed results and unmet prerequisites.

Apply the shared Stage protocol in Docs/Implementation/PortfolioReduction/README.md#stage-protocol.

Apply this plan's cleanup rules to the affected Editor code.

Acceptance criteria
- Reference shape. Study Epic module organization in Docs/References.md#code-style and Slang session and reflection APIs in Docs/References.md#integration-precedents. Follow File > Shaders > Reload Cooked Shaders and the Console's ReloadShaders command through Application to the Renderer. ShaderCompiler produces the target reflection alongside the cooked native shader output. The Editor requests reload and displays the result from the owner.
```

## Stage 2: Remove property search and console completion

Decisions ED-19 and ED-20. The read-only `SetCVar` case in the [frozen checks](../../../build/validation/portfolio-editor-stage0-20261128/CHECKS.md#stage-2) needs a supported read-only CVar registration. The DevelopmentEditor candidate has no such registration. [Interactive qualification](../../../build/validation/portfolio-editor-stage2-20261130/REPORT.md)

## Stage 3: Bound maintainer persistence and forbid package authoring

Open decisions ED-22, ED-23 and ED-24. The current native save and reopen checks include camera, lighting, sky, object and material edits, invalid references after a recook, and the largest stock scene. [GameFramework receipt](../../../build/validation/portfolio-reduction/gameframework-stage-3/REPORT.md) [Earlier interactive observations](../../../build/validation/portfolio-editor-stage3-20261130/REPORT.md)

1. Repeat the File menu save and reopen check with the current document contract, using the [frozen checks](../../../build/validation/portfolio-editor-stage0-20261128/CHECKS.md#stage-3).
2. Observe storage exhaustion during temporary output and confirm the full Editor shutdown bound with a pending save.
3. Qualify the final relocated ShippingEditor reviewer archive once [BuildPackaging](09_BuildPackaging.md) supplies its reviewed release input inventory and matching products. Repeat the source-only admission, live edits, reset and supplied-file hash checks on that archive.

## Stage 4: Consolidate retained frontend ownership

Finish the outstanding window and input cells in the [frozen checks](../../../build/validation/portfolio-editor-stage0-20261128/CHECKS.md#stage-4-and-cross-stage-retained-contract-coverage). The available display ran at 96 DPI. The 150% and 200% title-bar, icon and input checks need a desktop at those scales on both APIs. At 100%, finish D3D12 title-button restore, active input focus-loss and atlas retirement. [Stage 4 qualification](../../../build/validation/portfolio-editor-stage4-20261201/REPORT.md)

On the matching Editor build, exercise UI capture and viewport camera routing on both APIs. Repeat Vulkan title drag, including after a fullscreen round trip, and restore after focus cancellation while relative input was active. [Platform native observations](../../../build/validation/portfolio-platform-stage0-20261128/closeout/REPORT.md)

## Cleanup stage

Use the [cleanup receipt](../../../build/validation/portfolio-editor-cleanup-20261203/REPORT.md) and [shared stage protocol](README.md#stage-protocol).

- Use a matching ShowcaseEditor build and cooked shaders once Renderer resolves the OutputEncodingCS reflection failure. Exercise the Outliner and Sky controls by pointer, keyboard undo and redo, source save and reload, Console input and shader reload failure, and the changed restart and capture controls on the matching build. Use a disposable source workspace for writes.
- Complete the remaining versioning review through the viewport request, frame presentation and edit submission owners. Preserve stale-work rejection and existing undo behavior through their live identities.

## Ownership handover

Before closing the last stage, read the surviving implementation with its callers and explain its data flow, invariants, threading, failures and destruction in plain source-oriented terms. Remove newly unused state/types/files/build membership, temporary validation code and duplicated comments/docs. Keep evidence outside active plans and current architecture guidance with its proper owner. The shared completion gate applies even to an all-retained module; do not invent deletions to satisfy a line quota.

Take the next ready implementation prompt. Prune verified actions and continue independent work while any checks stay open.
