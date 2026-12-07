# Remaining implementation prompts

[Execution queue](README.md#suggested-execution-order) · [Scope decisions](../PortfolioScopeDecisions.md) · [Stage protocol](README.md#stage-protocol)

Copy the shared prompt and one work item. The baseline, receipt and failure rules apply to each item. Use local receipts when available and refresh the affected evidence when identities change.

## Shared prompt

> Implement the selected item against the current SparkleEngine tree. Start with a brief design checkpoint in ignored stage evidence. Freeze the live source and matching control inputs, trace owners and actual callers through active outputs, and record a net replacement budget that includes all producer, caller and build edits. Preserve concurrent changes. Reuse the named candidate and its applicable evidence. Run the affected build or cook and the specified real success, failure and lifetime controls. Apply the adoption gate, repeat affected checks after integration, and record the actual adopted footprint. If blocked, record the exact failed or unavailable check, its owner, the next discriminating action and any independent work completed. Update the execution index before handoff.

## Sole Clang and Ninja DLL route

**Owner.** Build and Packaging with Launcher, LA-04/17/18 and BU-01/02/03. The working tree uses Rider direct CMake with clang-cl, lld-link and Ninja Multi-Config for shared engine builds from a fresh workspace. [Rider setup](../../Engineering.md#rider-on-windows) ? [Route validation](../../../build/validation/portfolio-reduction/rider-route-20261207/REPORT.md)

> Finish qualification on matching products. Complete matched timing and verify the Rider workflows on fresh build trees.

- **Accept when** the selected route configures, builds, deploys and reaches native breakpoints from Rider for Launcher, Editor and Game. Verify that native products load their matching DLLs, that GUI, CLI and CMake expose the selected route. Native Clean removes its generated native outputs and preserves source caches and accepted cooked content.
- **Timing acceptance.** Match source, SDK inputs, targets and profile across the control and candidate. Complete cold, no-op and one-file cells plus applicable public header, PCH and link propagation. Warm medians and maxima stay within baseline × 1.10 + 1 second, and the cold native median within baseline × 1.10 + 5 seconds. Use three warm repetitions, no native writes on no-op, the agreed 16 compile and two link slots and the 32 GiB build-tree commit limit. Observe the existing 10-second cancel/quit bound and settle readers before Clean. [Frozen timing protocol](../../../build/validation/portfolio-reduction/buildpackaging-stage0/20261128-de3d090/20261203-b23be53/protocol.md)
- **Failure modes.** A change that drops current staging or readiness, missing DLL/PDB, source or cooked-content loss, unintended recompilation, or timing outside the bound holds adoption. Exclude samples affected by competing builds and rerun matched cells when the build roots are quiescent.

## Reference Path Tracer retirement

Use the [Stage 2 qualification prompt](ReferencePathTracerRetirement.md#stage-2--qualify-the-retained-real-time-path) and then the [Stage 3 adoption prompt](ReferencePathTracerRetirement.md#stage-3--adopt-the-retirement-and-close-the-footprint). Candidate `8dd1b9622` adds 220 Renderer lines of savings to the 2,992-line code/script reduction. Renderer carries all **3,212 code/script lines and 1,050 shader lines**, including **1,587 support lines** counted once across Application, Editor and Core.

## Automatic mesh batching

**Owner and budget.** Renderer, RE-07. The rebased direct-packet candidate removes **118 physical lines net** across its Renderer-owned patch, including setting removal in the callers and defaults. This cut carries zero support credit. [Direct-path patch and historical results](../../../build/validation/portfolio-reduction/renderer-stage-3/direct-path/REPORT.md)

> Rebase the direct-packet candidate in isolation. Unchanged authored groups keep their shared ranges, compatible opaque ungrouped instances use the existing indexed packet, and transparent work retains stable back-to-front order. Remove the automatic grouping policy, sort key, setting, persistence and UI together. Run current BistroExterior and Modern Sponza prepared workloads with matched products, plus authored-group and many-ungrouped controls that distinguish the two policies. Use the existing visibility and recording owners.

The isolated candidate is `cbf456ed9` on `e8f8a4992`. It also removes the retired Editor search keyword and still cuts 118 lines net. Both builders emitted one authored range for 8,192 instances. The same ungrouped input emitted one stock packet and 8,192 direct packets. The rebuilt direct control passed coverage, mesh/material/object identity, transparent ordering and storage reuse. Current Bistro source and Modern Sponza input, cooked file and resolved texture hashes match the frozen receipts. [Candidate patch](../../../build/validation/re07-20261207/direct.patch) · [Direct packet control](../../../build/validation/re07-20261207/packet-direct/run.log) · [Fixture verification](../../../build/validation/re07-20261207/fixture-verification.json)

The candidate built `ShowcaseGame` and `ShowcaseEditor` with both RHI backends, plus `ShaderCompiler`, and published fresh DXIL and SPIR-V products. The D3D12 raster Bistro pair with the verified archived shader publication returned byte-identical readbacks after a history reset. Both runs timed out after writing the readbacks. [Qualification receipt](../../../build/validation/re07-20261207/REPORT.md)

Two archived stock Vulkan Bistro raster runs matched depth, normals and radiance at frame 60. By frame 70, linear radiance and SDR differed beyond tolerance. Repeats with a history reset after frame 60 matched at frames 61 and 71. Earlier native stock replays found divergent indirect reservoir history at frame 301. The first producing pass and frame still need confirmation. PresentMon again failed ETW session admission with access denied. Full paired image qualification, live command counts and capture-free cost gates remain open. [Stock repeat](../../../build/validation/re07-20261207/bistro-vulkan-no-reset-stock-repeat.json) · [Reset repeat](../../../build/validation/re07-20261207/bistro-vulkan-reset-stock-repeat.json)

- **Accept when** packet coverage, material/object identity, transparent order, reuse and authored ranges pass, and the full production build passes on both APIs and GBuffer routes. Match raw depth, normals and radiance and final SDR at the agreed tolerances. Apply the frozen CPU, GPU and displayed-frame noninferiority and memory gates with live command counts and capture-free timing. [Frozen image and cost contract](../../../build/validation/portfolio-reduction/renderer-stage-0/CHECKS.md#positive-failure-and-lifetime-exits)
- **Failure modes.** Lost or duplicated instances, changed material mapping, image mismatch, excessive draw growth with a cost regression, unrepeatable controls or unavailable presented-frame timing hold adoption. The prior Vulkan mismatch needs a matched first-divergence investigation. Use the retired Knight controls as historical evidence and freeze the retained Modern Sponza inputs for current runs.

## enkiTS patch adoption

**Owner and budget.** ThirdParty, TP-03. The isolated candidate takes the maintained enkiTS patch from **675 to 611 lines** and its generated C binding down 22 lines. It changes zero first-party code/script lines. [Candidate and controls](../../../build/validation/tp03-20261206/REPORT.md)

The live caller recheck, regenerated carrier, DevelopmentEditor and ShippingGame DLL exports, native settlement controls, rebuilt cook tools and focused notice staging passed. The candidate is in the isolated TP-03 worktree. The Showcase rebuild ran out of disk space. [Adoption receipt](../../../build/validation/tp03-adoption-20261206/REPORT.md)

> Complete the selected Clang/Ninja DLL build and stage Showcase Editor and Showcase Game. Compare their imports and staged bytes against the prepared dependency, run the retained runtime paths and held settlement controls with the staged DLLs, and adopt the four candidate files together after qualification passes. Refresh the caller closure against any intervening source changes.

- **Accept when** the admitted source pin and expected carrier bytes match, exports and real imports are preserved, and final products exercise bounded cook work, async texture settlement and the retained runtime task paths. Verify staged DLL and notice hashes and rerun initialization failure, cancellation and physical settlement controls with matching products.
- **Failure modes.** A newly discovered consumer, changed export, stale carrier, staging hash mismatch, failure to clean up partial initialization, or early callback/context release holds adoption. Preserve scheduler concurrency and the retained fallible constructors and completion APIs.

## Launcher operation results

**Owner and budget.** Launcher, LA-03/19/20/21/23/24/25. The isolated `levels.run` candidate removes **99 net support lines**, taking SparkleLauncher from **14,486 to 14,387** on the sole-route candidate. The real GUI and CLI controls passed incomplete and stale artifact admission, scene-ready recovery after restart, cancellation settlement, overlap, Activity diagnostics, keyboard activation and the Developer and extracted Shipping layouts. [Acceptance matrix and rebased patch](../../../build/validation/portfolio-reduction/launcher-operation-results/selected-route/REPORT.md)

**Dependency.** The 11 damaged Launcher sources were recovered against the frozen hashes. A source replay on the current Rider route takes Launcher from 14,569 to 14,470 lines. GUI and CLI replay on the selected route still depends on the Build and Packaging qualification above. [Route validation](../../../build/validation/portfolio-reduction/rider-route-20261207/REPORT.md)

> After Build and Packaging passes matched timing and adopts the selected route, apply the rebased launch patch and reconcile any intervening Launcher changes. Rebuild under the canonical route, remeasure the full slice and replay the recorded GUI and CLI cases on matching staged products. Credit the actual live reduction after the post-adoption checks pass.

