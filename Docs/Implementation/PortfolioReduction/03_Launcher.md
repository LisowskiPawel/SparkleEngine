# Launcher: staged reduction plan

[Execution order and shared delivery rules](README.md) | [Closed scope record](../PortfolioScopeDecisions.md) | [Engineering](../../Engineering.md)

Status: active. [Shared stage protocol](README.md#stage-protocol) | [Design checkpoint](../../../build/validation/portfolio-reduction/launcher-stage0/REPORT.md) | [Stage 1 closeout](../../../build/validation/portfolio-reduction/launcher-stage1/CLOSEOUT.md) | [Stage 2 evidence](../../../build/validation/portfolio-reduction/launcher-stage2/REPORT.md)

**Execution order: 03 of 21.** Resume Stage 2 in Wave 3 after BuildPackaging Stage 1. Stages 3–4 follow in Wave 6. See the [stage queue](README.md#suggested-execution-order).

## Outcome and ownership

Keep the developer control surface and reviewer Quick Start; remove the machinery that turns ordinary operations into an environment-management product.

**Retain:** Scene browsing/previews, build/cook/sync/clean, CLI automation, configured debugger launch, launch readiness, explicit path overrides, independent concurrent operations and the current visual character. Preserve the four ordered Clean scopes: All; Content; Native compilation artifacts; Third-party compilation artifacts.

**Target flow:** GUI/CLI request -> one typed operation owner -> CMake/tool process or bounded worker work -> actual artifact observation -> UI result.

Dominant execution owner for: LA-01, LA-02, LA-03, LA-05, LA-06, LA-07, LA-08, LA-09, LA-10, LA-11, LA-12, LA-13, LA-14, LA-15, LA-16, LA-19, LA-20, LA-21, LA-22, LA-23, LA-24, LA-25, LA-26, LA-27, LA-28, AP-07, RV-01.

Delegated complete systems: LA-04 -> [BuildPackaging](09_BuildPackaging.md); LA-17 -> [BuildPackaging](09_BuildPackaging.md); LA-18 -> [BuildPackaging](09_BuildPackaging.md). Cross-module deletion/refactoring is authorized for this owner's complete system; keep touched module dependency/lifetime rules.

## Adapt the surviving design

- **Fixed product and build policy:** GUI and CLI create the same typed requests for the selected suite, Showcase, clang-cl and Ninja Multi-Config. Remove obsolete project/compiler/generator choices from request/state models and callers when BuildPackaging delivers that policy; retain six profiles, both APIs and explicit paths. Build/cook orchestration should read as preparation, execution, observation and result, with process/filesystem mechanics owned below it.
- **Artifact facts and Qt:** compute readiness directly from the accepted outputs and their dependencies. Use standard Qt ownership, controls, layouts and models for the retained pages. Model only real operation conflicts; independent jobs remain concurrent. Debug-tool launch hands off without managed incident polling, while native fault collection remains owned by the engine.
- **Dependency sync:** show required and optional recipes, observed cache state and the pinned version in compact rows. Individual Sync and Sync All share the pinned recipe runner. Sync All uses the enabled set.

**Structural acceptance:** trace one GUI and one CLI build/cook/launch request through the same owner; restart with externally prepared outputs; show the reduced request/state/control-flow inventory and visual parity. A one-option selector, mirrored readiness store or wrapper chain retained only to preserve old call sites fails.

**References used in the stages.** [Native tools and APIs](../../References.md#tools-and-apis), [Integration precedents](../../References.md#integration-precedents), [Windows and Rider build references](../../References.md#windows-build-and-rider-selection), [Code organization examples](../../References.md#code-style). Each prompt identifies the counterpart and the local source shape to accept.

Apply the [shared before/after design gate](README.md#reshape-the-surviving-design) within the existing owning stages; these requirements do not authorize additional feature cuts.

## Footprint and reduction obligation

Stage 4 measured **187 files / 15,885 physical code, build and resource lines**. The cleanup removes 126 net lines across 21 files, excluding the concurrent Showcase path migration. Refresh the remaining replacement scopes before implementation. Include replacements, callers and moved code in the net count. [Original allocation](README.md#footprint-and-size-targets) | [Stage 3 activity receipt](../../../build/validation/portfolio-reduction/launcher-stage3/activity/REPORT.md) | [Stage 3 execution receipt](../../../build/validation/portfolio-reduction/launcher-stage3/execution/REPORT.md) | [Stage 3 Clean, Sync and scheduling checks](../../../build/validation/portfolio-reduction/launcher-stage3/current/REPORT.md) | [Stage 4 footprint](../../../build/validation/portfolio-reduction/launcher-stage4/footprint.json) | [Cleanup receipt](../../../build/validation/portfolio-reduction/launcher-cleanup/REPORT.md)

Historical overlapping replacement baselines from 25 November (refresh before each remaining stage; **not deletable totals**):

| Decision | Existing shared/replacement scope |
| --- | --- |
| LA-03 | 35 files / 3,924 lines |
| LA-25 | 18 files / 1,773 lines |

## Named retirement closure

These are source-audit seeds for the owning stages, including indirect code/build/data paths. Follow the shared last-consumer fixed-point procedure; names alone are not a blind delete list. Refresh actual callers before editing. Remove a closure row only when its owning stage is verified complete; split a partially delivered row rather than retain a completed diary. Full third-party runtime/build removals require their own last-consumer proof.

| Decision / owning stage | Direct system and secondary retirement to close | Protected surviving consumers / boundary |
| --- | --- | --- |
| LA-15, AP-07; stage 2 | Qualify the retained native fault path on both APIs at the final selected build/shader/SDK/source identity. [Stage 2 receipt](../../../build/validation/portfolio-reduction/launcher-stage2/REPORT.md) | Native input/readiness checks, callbacks, dump/marker sidecars, matched native/shader symbols, bounded collection settlement and explicit debugger launch remain protected. |
| LA-03 / LA-19 / LA-20; stage 3 | Bind cache admission and configure/build to the selected BuildPackaging Stage 1 route. Qualify suite incremental builds, SDK and recipe invalidation, and Native compilation artifacts recovery. | CMake/Ninja graph ownership, compatible cache identity, physical settlement and explicit recovery. |
| LA-21; stage 3 | Finish selected native deployment and admitted input readiness. Qualify stale and incomplete products, scene-ready restart and physical operation settlement with matching suite artifacts. | Active operation presentation, cancellation/settlement and the latest result with its log. |
| LA-25; stage 4 | Finish physical DPI and assistive-technology parity and source/package workflow qualification on matching outputs. | Retained Qt controls, theme, previews, focus and scene-ready launch. |

## Outstanding qualification from earlier UI delivery

Launcher scene-view qualification still requires physical fractional/mixed-DPI, assistive-technology and broader GUI/GPU/profile/capture/package checks. [Bound delivery record](../../../build/validation/launcher-item-views/candidate-20261122/REPORT.md)

## Stage 2: Qualify retained native GPU diagnostics

Decisions LA-15 and AP-07. D3D12 and Vulkan qualification remain open. The isolated candidate SDK passes the pinned Slang checks and runs the required compiler CLI. [Selected candidate](../../../build/validation/portfolio-reduction/launcher-stage2/CANDIDATE-32eab8f7.md) · [Earlier report comparison](../../../build/validation/portfolio-reduction/launcher-stage2/READINESS-32eab8f7.md)

- After [BuildPackaging Stage 1](09_BuildPackaging.md#stage-1-deliver-the-sole-clangninjarider-dll-build-route), publish the selected Clang/Ninja DLL diagnostic executable, native module/PDB receipt and matching shader export, map and library. Record both API results under one receipt bound to the selected source, SDK, driver and artifact identities.
- Record the runnable opt-in fault case and use it in separate D3D12 and Vulkan runs after ordinary marked frames. Include the dumps and shader sidecars opened in Nsight Graphics, attributable scopes, matching shader/source and native symbols, and DRED or supported Vulkan checkpoints.
- Verify marker reuse across command lists and frames in flight, observed callback and writer completion during device loss and shutdown, and incomplete-collection and write-failure results. Obtain Application/RHI runtime signoff on the selected identities. If the Application sink's `Drain` is split, include publication and settlement regression results.

After both API qualifications pass, remove this stage, its queue and closure entries, and any links to the retired stage. Keep the remaining stage numbers.

## Stage 3: Replace build/status bookkeeping with a small execution flow

Isolated clang-cl 22.1.8 candidates linked the standalone DevelopmentEditor Launcher and the suite's DevelopmentEditor and DevelopmentGame products. A separate Launcher-issued CLI configure generated the candidate Ninja Multi-Config suite. Final cache admission and execution qualification require the supported route from [BuildPackaging Stage 1](09_BuildPackaging.md#stage-1-deliver-the-sole-clangninjarider-dll-build-route). [CLI configure result](../../../build/validation/portfolio-reduction/buildpackaging-stage1/973ffd4/launcher-own-configure-final.stdout.txt) · [Earlier execution and Native Clean checks](../../../build/validation/portfolio-reduction/launcher-stage3/dec05/REPORT.md)

The GUI observes the selected scene again after restart and the CLI rejects a missing, truncated or actively written scene publication before launch. [Selected-scene checks](../../../build/validation/portfolio-reduction/launcher-stage3/scene-readiness/REPORT.md)

- Finish selected compiler, generator, profile and SDK cache admission and configure/build through both GUI and CLI. Qualify suite source addition/removal, SDK and recipe changes, no-op iteration and incompatible-cache rejection. Verify Native compilation artifacts Clean against the selected suite's compiled target inventory, preserving source/download data and evidence.
- Finish readiness for the selected native deployment, complete imported content and admitted dependency inputs. Qualify stale-output rejection and successful scene readiness after restart with matching externally built and cooked suite outputs. Refresh the observed prerequisites after external changes and physical operation settlement.
- Qualify overlap, conflicting writer order and cancellation with the selected suite's configure, build and cook processes. Bind the results and final execution footprint to the source, compiler, SDK and artifact identities. Remove this stage and its remaining queue and closure entries when those checks pass.

## Stage 4: Use Qt ownership directly and close visual/workflow parity

Decisions LA-25, LA-22, LA-26 and LA-27. [Qt implementation and focused checks](../../../build/validation/portfolio-reduction/launcher-stage4/REPORT.md)

- Finish physical and mixed-DPI visual parity and assistive-technology navigation. Confirm selected state, previews, keyboard focus and actionable errors on the retained pages.
- After [BuildPackaging Stage 1](09_BuildPackaging.md#stage-1-deliver-the-sole-clangninjarider-dll-build-route), qualify Build, Cook, Sync and Clean through the source and prepared-product workflows on matching source and artifact identities. Exercise packaged Editor and Game launch on a reviewer machine without developer SDKs, including explicit path overrides and failure after native process creation before scene readiness. Reuse matching Stage 3 execution evidence. Refer native crash qualification to Stage 2.

## Ownership handover

Before closing the last stage, read the surviving implementation with its callers and explain its data flow, invariants, threading, failures and destruction in plain source-oriented terms. Remove newly unused state/types/files/build membership, temporary validation code and duplicated comments/docs. Keep evidence outside active plans and current architecture guidance with its proper owner. The shared completion gate applies even to an all-retained module; do not invent deletions to satisfy a line quota.

Take the next ready implementation prompt. Prune verified actions and continue independent work while any checks stay open.
