# Third-party integration maintenance: staged reduction plan

[Execution order and shared delivery rules](README.md) | [Closed scope record](../PortfolioScopeDecisions.md) | [Engineering](../../Engineering.md)

Audit source recipes, patch consumers and native bindings while the final build and bundle are in qualification. [Stage protocol](README.md#stage-protocol)

Use the [code queue](README.md#suggested-execution-order) to choose work and the module qualification stage to record product evidence.

[Design and baseline record](../../../build/validation/portfolio-thirdparty-stage0-20261128/REPORT.md)

## Outcome and ownership

Retain production libraries and necessary maintained behavior while retiring only exclusive patches/dependencies after real consumers disappear.

**Retain:** Selected logging/JSON/process/tasks/window/UI/allocation/import/animation/shader libraries and required patches. Keep enkiTS parallel scheduling/settlement behavior and pinned Slang source/debug fixes until equivalent behavior is verified.

**Target flow:** Pinned dependency/patch identity -> compiled binding and narrow integration -> actual retained consumer -> runtime/build/notice closure.

Product qualification owns TP-01 through TP-04. RHI owns TP-05 and its backend diagnostics.

## Adapt the surviving design

- **Bind dependencies to their consumers.** SceneCooker uses Ozz offline builders and GameFramework links runtime playback. SourceImporters uses Assimp for FBX and cgltf for glTF. ShaderCompiler stages frontends and modules through its toolchain owner and linked DLLs through the shared runtime staging owner.
- **Preserve native contracts.** Keep include, link, export, allocator, context and source/debug identity boundaries explicit across DLLs. Match any future enkiTS patch reduction to actual use, including argument lifetime and physical settlement.

**Source design.** Trace every changed hunk through native bindings, real consumer targets, staging and notice obligations. Check the changed recipe or ABI at the owning boundary and preserve worker argument lifetime and settlement.

**References used in the stages.** [Integration precedents](../../References.md#integration-precedents), [Code organization examples](../../References.md#code-style). Each prompt identifies the counterpart and the local source shape to accept.

Use the [shared source design checks](README.md#reshape-the-surviving-design) in the affected stage.

## Footprint and reduction obligation

The active patch set is **seven files / 1,071 diff lines**. The code-accepted TP-03 candidate reduces the enkiTS patch from **675 to 611 lines** by restoring two unused C API bodies to their pinned upstream implementations. The candidate removes 22 lines from the prepared C binding and changes zero first-party source lines. [Candidate and focused checks](../../../build/validation/tp03-20261206/REPORT.md)

Stage 2 removed 17 unused Assimp translation units and their dependency records. FBX keeps the patched material path. ShaderCompiler uses one Slang module inventory for identity and staging, and stages DXC and SPIRV-Tools DLLs through its linked runtime owner. The repository retains all seven maintained patches. [Stage 2 build and inventory](../../../build/validation/tp02-20261206/REPORT.md)

## Product qualification stage

Match runtime DLLs, usable native diagnostic exports, notices and pinned inputs to the adopted build. Check the affected runtime consumer on the selected stack. [Final reduced-engine gate](README.md#final-reduced-engine-gate)

For TP-01, TP-02 and TP-04, verify final package identities from the staged products. Qualify the complete diagnostic Slang SDK, including its compiler frontend, and verify native shader correlation on the selected graphics stack.

For TP-03, verify the [isolated candidate](../../../build/validation/tp03-20261206/candidate.patch) against the final selected profiles and staged product imports. Exercise the delivered task consumers and confirm the notice and package identity match the prepared DLL. Regenerate the owned enkiTS build outputs for adoption.
