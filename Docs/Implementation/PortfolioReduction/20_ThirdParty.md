# Third-party integration maintenance: staged reduction plan

[Execution order and shared delivery rules](README.md) | [Closed scope record](../PortfolioScopeDecisions.md) | [Engineering](../../Engineering.md)

Audit source recipes, patch consumers and native bindings while the final build and bundle are in qualification. [Stage protocol](README.md#stage-protocol)

Use the [code queue](README.md#suggested-execution-order) to choose work and the module qualification stage to record product evidence.

[Design and baseline record](../../../build/validation/portfolio-thirdparty-stage0-20261128/REPORT.md)

## Outcome and ownership

Retain production libraries and necessary maintained behavior while retiring only exclusive patches/dependencies after real consumers disappear.

**Retain:** Selected logging/JSON/process/tasks/window/UI/allocation/import/animation/shader libraries and required patches. Keep enkiTS parallel scheduling/settlement behavior and pinned Slang source/debug fixes until equivalent behavior is verified.

**Target flow:** Pinned dependency/patch identity -> compiled binding and narrow integration -> actual retained consumer -> runtime/build/notice closure.

Dominant execution owner for: TP-01, TP-02, TP-03, TP-04.

Delegated complete systems: TP-05 -> [RHI](06_RHI.md). Cross-module deletion/refactoring is authorized for this owner's complete system; keep touched module dependency/lifetime rules.

## Adapt the surviving design

- **Binding follows real use:** after native enkiTS users are migrated and PTLAS and runtime-Ozz edges close with their dominant owners, narrow dependency recipes, patches, compile bindings and SDK staging to the actual retained consumers. Keep libraries and required patches selected for retention; upstream API reuse replaces duplicate first-party mechanics only when the full path is smaller and qualified.
- **Keep per-library semantics:** maintain explicit include/link/export, allocator/context and source/debug identity boundaries across DLLs. Retire only unused enkiTS extension hunks after consumer and native-equivalence proof; do not replace the scheduler or drop required concurrency/settlement behavior. Ozz offline remains a cook dependency; Assimp remains required for FBX.

**Source design.** Trace every changed hunk through native bindings, real consumer targets, staging and notice obligations. Check the changed recipe or ABI at the owning boundary and preserve worker argument lifetime and settlement.

**References used in the stages.** [Integration precedents](../../References.md#integration-precedents), [Code organization examples](../../References.md#code-style). Each prompt identifies the counterpart and the local source shape to accept.

Use the [shared source design checks](README.md#reshape-the-surviving-design) in the affected stage.

## Footprint and reduction obligation

The maintained patch set is **seven files / 1,071 diff lines**, unchanged since November. Reconcile compiled bindings and runtime payload separately through the actual owner and final build inventory.

Measured containing scopes that need a smaller replacement (overlapping; **not deletable totals**):

| Decision | Existing shared/replacement scope |
| --- | --- |
| TP-03 | 3 files / 790 lines |

## Named retirement closure

These are source-audit seeds for the owning stages, including indirect code/build/data paths. Follow the shared last-consumer fixed-point procedure; names alone are not a blind delete list. Refresh actual callers before editing. Remove a closure row only when its owning stage is verified complete; split a partially delivered row rather than retain a completed diary. Full third-party runtime/build removals require their own last-consumer proof.

| Decision / owning stage | Direct system and secondary retirement to close | Protected surviving consumers / boundary |
| --- | --- | --- |
| TP-03; stage 1 | Unused maintained enkiTS extensions. After all domain cuts, trace patch hunks/native ABI declarations, exported bindings, RuntimeSource required-source/hash admission and fork recipes. Prune only hunks without a live owner or a proven smaller equivalent; update qualified patch/source bytes. | Native task graph/ranges, failure/cancel/settlement, external registration and parallel frame/load/Launcher/texture work; entire scheduler/fork is not an assumed saving. |

## Stage 1: Retire only unused enkiTS extensions after consumers vanish

**Code acceptance (TP-03).** Trace every candidate patch hunk through native ABI bindings, required-source recipes and task consumers. Remove only an extension with no live consumer or a verified smaller equivalent. Apply the pinned recipe in an isolated tree and build one affected native caller. Preserve argument lifetime, external-thread registration, bounded parallel ranges, cancellation and physical settlement. Exercise the affected real task boundary with a small local control.

## Stage 2: Close retained dependency/patch/ABI inventory

**Code acceptance (TP-01/02/04).** Trace each changed dependency to its actual compiled target, native symbols, runtime staging and notice. Remove last-consumer residue and duplicate wrappers. Keep required Slang source/debug fixes and graphics SDK diagnostics. Verify affected recipes, linkage and actual staged inventory at the changed owner. Shared source/code cleanup proceeds while full-package identity is pending.

## Product qualification stage

Match runtime DLLs, usable native diagnostic exports, notices and pinned inputs to the adopted build in [BuildPackaging Stage 4](09_BuildPackaging.md#stage-4-close-the-inspection-bundle-and-maintainer-iteration-loop). Check the affected runtime consumer on the selected stack.
