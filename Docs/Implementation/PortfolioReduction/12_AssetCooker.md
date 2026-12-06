# AssetCooker: staged reduction plan

[Execution order and shared delivery rules](README.md) | [Closed scope record](../PortfolioScopeDecisions.md) | [Engineering](../../Engineering.md)

Status: active. Follow the [shared stage protocol](README.md#stage-protocol).

**Execution order: 12 of 21 (first focused visit).** Finish Stage 1 qualification in Wave 4. [SceneCooker Stage 2](14_SceneCooker.md#stage-2-qualify-the-prepared-scene-for-shipping-and-both-apis) owns the shared prepared-scene qualification. Use the [stage queue](README.md#suggested-execution-order) for ready work. Dominant owners can change this module earlier as part of an owned change.

[Design and baseline record](../../../build/validation/portfolio-reduction/assetcooker-stage-0/REPORT.md) | [Stage 3 validation](../../../build/validation/portfolio-reduction/assetcooker-stage-3-closure/REPORT.md)

## Outcome and ownership

Make selected Showcase asset preparation a short explicit parallel workflow, with one shader sequencer and one texture request contract.

**Retain:** Bounded parallel preparation, selected Showcase scenes, one supervised TextureCooker request batch and guarded publication.

Launcher runs ShaderCompiler for the shader scope. AssetCooker checks the selected Showcase inputs, cook tools, resolved texture requests and installed products before admitting preparation. The cookers share bounded task-range setup. Independent texture-discovery jobs return their own requests for one merge after settlement. TextureCooker writes to a private directory. AssetCooker publishes the accepted set after successful preparation. Launcher cancellation during replacement lets Core restore the previous set before the process settles.

Dominant execution owner for: AC-01, AC-02, AC-03, AC-04, AC-05, AC-06, AC-07. Cross-module deletion/refactoring is authorized for this owner's complete system; keep touched module dependency/lifetime rules.

## Adapt the surviving design

- **One bounded preparation flow:** Keep source import, native work and guarded publication with their respective owners. Preserve the scene and texture commands and the request-file process boundary.

**Structural acceptance:** trace maintainer full and incremental/no-change preparation from Launcher to accepted assets/textures; test failure/cancel without corrupting accepted output. Inventory the smaller CLI, stage sequence and state holders. A general project/stage registry with one selected project or duplicate shader orchestration fails.

**References used in the stages.** [Integration precedents](../../References.md#integration-precedents), [Code organization examples](../../References.md#code-style). Each prompt identifies the counterpart and the local source shape to accept.

Apply the [shared before/after design gate](README.md#reshape-the-surviving-design) within the existing owning stages; these requirements do not authorize additional feature cuts.

## Stage 1 qualification

The shared source-cache lock blocked the DevelopmentEditor build of `SparkleCookTools` and `SparkleLauncher`. Rebuild both targets once the cache is available and verify Cook All and accepted-output preservation with the staged tools.

## Cleanup stage

**Implementation prompt:**

```text
Implement the cleanup stage in Docs/Implementation/PortfolioReduction/12_AssetCooker.md. Review Tools/Cooking/AssetCooker across the whole owner and its real callers. Ship ready deletions in the current session.

Apply the shared Stage protocol in Docs/Implementation/PortfolioReduction/README.md#stage-protocol.

Start with planning, dispatch, child tools and parallel scene preparation. Remove aggregate counters or banners used only for display, redundant preflight checks and catch/log/rethrow chains. Keep one failure at the admission, worker or publication owner, machine-readable progress with a real consumer, and safe accepted-output handling.

Run the affected cook command and a rejected input. Confirm that critical errors propagate once and that progress and accepted output still work.

Acceptance criteria
- Reference shape. Study ShaderMake frontend in Docs/References.md#integration-precedents and NVIDIA engineering standards in Docs/References.md#code-style. Keep a concise CLI and a named cook result. Worker and publication owners supply one actionable failure. Delete reporting, repeated preflight and exception wrappers with their exclusive fields and callers.
```

## Ownership handover

Before closing the last stage, read the surviving implementation with its callers and explain its data flow, invariants, threading, failures and destruction in plain source-oriented terms. Remove newly unused state/types/files/build membership, temporary validation code and duplicated comments/docs. Keep evidence outside active plans and current architecture guidance with its proper owner. The shared completion gate applies even to an all-retained module; do not invent deletions to satisfy a line quota.

Take the next ready implementation prompt. Prune verified actions and continue independent work while any checks stay open.
