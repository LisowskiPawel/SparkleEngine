# Launcher: staged reduction plan

[Execution order and shared delivery rules](README.md) | [Closed scope record](../PortfolioScopeDecisions.md) | [Engineering](../../Engineering.md)

Launcher shares cooked-scene admission across the source catalog, prepared workspace, and explicit run planning. The Build, Cook, and Clean pages use one Qt scope selector. Selected-route adoption and product qualification remain open. [Stage protocol](README.md#stage-protocol)

## Outcome and ownership

Keep the developer control surface and reviewer Quick Start; remove the machinery that turns ordinary operations into an environment-management product.

**Retain:** Scene browsing/previews, build/cook/sync/clean, CLI automation, configured debugger launch, launch readiness, explicit path overrides, independent concurrent operations and the current visual character. Preserve the four ordered Clean scopes: All; Content; Native compilation artifacts; Third-party compilation artifacts.

**Target flow:** GUI/CLI request -> one typed operation owner -> CMake/tool process or bounded worker work -> actual artifact observation -> UI result.

Dominant execution owner for: LA-01, LA-02, LA-03, LA-05, LA-06, LA-07, LA-08, LA-09, LA-10, LA-11, LA-12, LA-13, LA-14, LA-15, LA-16, LA-19, LA-20, LA-21, LA-22, LA-23, LA-24, LA-25, LA-26, LA-27, LA-28, AP-07, RV-01.

Delegated complete systems: LA-04 -> [BuildPackaging](09_BuildPackaging.md); LA-17 -> [BuildPackaging](09_BuildPackaging.md); LA-18 -> [BuildPackaging](09_BuildPackaging.md). Cross-module deletion/refactoring is authorized for this owner's complete system; keep touched module dependency/lifetime rules.

## Adapt the surviving design

- **Fixed product and build policy:** GUI and CLI create the same typed requests for the selected suite, Showcase, clang-cl and Ninja Multi-Config. The isolated BuildPackaging candidate removes obsolete project/compiler/generator choices and retains six profiles, both APIs and explicit paths. Build/cook orchestration should read as preparation, execution, observation and result, with process/filesystem mechanics owned below it.
- **Artifact facts and Qt:** compute readiness directly from the accepted outputs and their dependencies. Use standard Qt ownership, controls, layouts and models for the retained pages. Model only real operation conflicts; independent jobs remain concurrent. Debug-tool launch hands off without managed incident polling, while native fault collection remains owned by the engine.
- **Dependency sync:** show required and optional recipes, observed cache state and the pinned version in compact rows. Individual Sync and Sync All share the pinned recipe runner. Sync All uses the enabled set.

**Source design.** Trace the changed GUI and CLI operations through one owner and show fewer requests, state stores or wrappers. Verify the affected operation with a local input. Physical visual parity and the externally prepared workflow belong to product qualification.

**References used in the stages.** [Native tools and APIs](../../References.md#tools-and-apis), [Integration precedents](../../References.md#integration-precedents), [Windows and Rider build references](../../References.md#windows-build-and-rider-selection), [Code organization examples](../../References.md#code-style). Each prompt identifies the counterpart and the local source shape to accept.

Use the [shared source design checks](README.md#reshape-the-surviving-design) in the affected stage.

## Footprint and reduction obligation

The 6 December inventory counted **177 files / 14,999 lines**, down 4,663 lines from 19,662. Shared scene admission, scope selection, and Activity presentation remove **94 net lines and two files** against that snapshot. Reconcile this change with the adopted toolchain inputs before crediting it toward the 480-line support-code allocation. [Counting basis](../PortfolioScopeDecisions.md#where-the-code-footprint-actually-is) · [Launcher receipt](../../../build/validation/portfolio-reduction/launcher-closeout/REPORT.md)

## Named retirement closure

These are source-audit seeds for the owning stages, including indirect code/build/data paths. Follow the shared last-consumer fixed-point procedure; names alone are not a blind delete list. Refresh actual callers before editing. Remove a closure row only when its owning stage is verified complete; split a partially delivered row rather than retain a completed diary. Full third-party runtime/build removals require their own last-consumer proof.

| Decision / owning stage | Direct system and secondary retirement to close | Protected surviving consumers / boundary |
| --- | --- | --- |
| LA-15, AP-07; stage 2 | Qualify the retained native fault path on both APIs at the final selected build/shader/SDK/source identity. [Stage 2 receipt](../../../build/validation/portfolio-reduction/launcher-stage2/REPORT.md) | Native input/readiness checks, callbacks, dump/marker sidecars, matched native/shader symbols, bounded collection settlement and explicit debugger launch remain protected. |
| LA-03 / LA-19 / LA-20; stage 3 | Bind cache admission and configure/build to the selected BuildPackaging route. Qualify suite incremental builds, SDK and recipe invalidation, and Native compilation artifacts recovery. | CMake/Ninja graph ownership, compatible cache identity, physical settlement and explicit recovery. |
| LA-21; stage 3 | Finish selected native deployment and admitted input readiness. Qualify stale and incomplete products, scene-ready restart and physical operation settlement with matching suite artifacts. | Active operation presentation, cancellation/settlement and the latest result with its log. |
| LA-25; stage 4 | Finish physical DPI and assistive-technology parity and source/package workflow qualification on matching outputs. | Retained Qt controls, theme, previews, focus and scene-ready launch. |

## Stage 3: Replace build/status bookkeeping with a small execution flow

The isolated BuildPackaging candidate binds the typed GUI and CLI requests to the selected compiler, generator, profiles, and SDK paths. This follow-up adds the selected UCRT library to cache admission and verifies linked-runtime repair and missing-input rejection with the DevelopmentEditor suite inventory. [Candidate patch and evidence](../../../build/validation/portfolio-reduction/launcher-stage3/native-sdk-admission/REPORT.md)

Carry the follow-up through BuildPackaging adoption. Verify the replacement canonical build trees, suite deployment and stale inputs on the matching products. Preserve cancellation, independent operation overlap, conflicting writer ordering, and the Native Clean source and download exclusions. Remeasure the allocation on the adopted inputs. [Build route adoption](09_BuildPackaging.md#stage-0-finish-the-native-build-timing-baseline) · [Support-code allocation](README.md#remaining-reduction-work)

## Product qualification stage

### Selected build and frontend

- On the adopted route, exercise GUI and CLI configure/build, additions and removals, SDK and recipe changes, incremental no-op, Native Clean, and cache rejection. Use matching suite artifacts to verify external cook and scene-ready restart, coupled write ordering, and physical cancellation. [Earlier execution checks](../../../build/validation/portfolio-reduction/launcher-stage3/dec05/REPORT.md) · [Launcher receipt](../../../build/validation/portfolio-reduction/launcher-closeout/REPORT.md)
- On physical fractional and mixed-DPI displays, verify layout, focus, and assistive-technology announcements. On a machine without developer SDKs, extract the matching package, exercise Editor and Game launch with explicit path overrides, and check error recovery after native process creation. [Native display and accessibility evidence](../../../build/validation/portfolio-reduction/launcher-stage4/dec06/REPORT.md)

### Stage 2: Qualify retained native GPU diagnostics

Decisions LA-15 and AP-07. D3D12 and Vulkan fault qualification remains open. The isolated candidate SDK passes the pinned Slang checks and runs the required compiler CLI. Launcher admitted healthy Aftermath sessions on both APIs with the rebuilt Reference-free RHI candidate. [Launcher handoff and native identities](../../../build/validation/portfolio-rhi-stage0-20261128/rhi-launcher-match-20261206/REPORT.md) · [Selected SDK candidate](../../../build/validation/portfolio-reduction/launcher-stage2/CANDIDATE-32eab8f7.md) · [Earlier report comparison](../../../build/validation/portfolio-reduction/launcher-stage2/READINESS-32eab8f7.md)

- After [Build route adoption](09_BuildPackaging.md#stage-0-finish-the-native-build-timing-baseline), publish the selected Clang/Ninja DLL diagnostic executable, native module/PDB receipt and matching shader export, map and library. Record both API results under one receipt bound to the selected source, SDK, driver and artifact identities.
- Admit a Slang SDK that emits a full DXIL PDB matched to the published code. Verify native debugger source lookup and repeatability for DXIL and the embedded SPIR-V debug data at the final SDK and invocation paths. The prepared ordinary SDK passes artifact checks. The currently admitted diagnostic SDK omitted the full PDB. [SDK comparison](../../../build/validation/portfolio-reduction/shadercompiler-stage-3/REPORT.md#slang-full-pdb) · [Prepared SDK export](../../../build/validation/portfolio-reduction/shadercompiler-stage-3/closeout-live-slang.json)
- Record the runnable opt-in fault case and use it in separate D3D12 and Vulkan runs after ordinary marked frames. Include the dumps and shader sidecars opened in Nsight Graphics, attributable scopes, matching shader/source and native symbols, and DRED or supported Vulkan checkpoints.
- Verify marker reuse across command lists and frames in flight, observed callback and writer completion during device loss and shutdown, and incomplete-collection and write-failure results. Obtain Application/RHI runtime signoff on the selected identities. If the Application sink's `Drain` is split, include publication and settlement regression results.
