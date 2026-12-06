# Build, packaging and repository automation: staged reduction plan

[Execution order and shared delivery rules](README.md) | [Closed scope record](../PortfolioScopeDecisions.md) | [Engineering](../../Engineering.md)

The isolated build candidate passed code acceptance. Native timing, canonical migration and offline package qualification are the remaining build and packaging stages. [Stage protocol](README.md#stage-protocol)

Use the [code queue](README.md#suggested-execution-order) to choose work and the module qualification stage to record product evidence.

## Outcome and ownership

Deliver one fast maintainer toolchain and a minimal complete reviewer runtime, retiring alternate compiler/generator/linkage and release-process obligations.

**Retain:** clang-cl, Ninja Multi-Config, Rider direct CMake, engine DLLs/private PCHs, six configurations, standalone Launcher, both APIs, intentional native diagnostics, required runtime closure/notices/identity and local refinable style tooling.

**Target flow:** One selected toolchain + targets/profile -> parallel incremental CMake/Ninja build -> owned runtime deployment/inventory -> one complete offline Launcher/Editor/Game package.

Dominant execution owner for: LA-04, LA-17, LA-18, BU-01, BU-02, BU-03, BU-04, BU-05, BU-06, BU-07, BU-08, BU-09, BU-10, BU-11, BU-12. Cross-module deletion/refactoring is authorized for this owner's complete system; keep touched module dependency/lifetime rules.

## Adapt the surviving design

- **One runtime bundle inventory:** after extra modes/automation and developer package payloads retire, narrow target/output staging and package metadata to actual Launcher/Editor/Game dependencies, selected content, identity and notices. Maintainer tools remain in the workspace. Remove obsolete schema/option plumbing rather than replacing the bespoke process with a package framework; preserve required source/license companions and native debug identity.

**Source design.** Check the reduced options and target/deployment edges through the actual DLL consumer and staged inventory. Keep runtime and license dependencies. Timing and offline rehearsal govern adoption and delivery.

**References used in the stages.** [Windows and Rider build references](../../References.md#windows-build-and-rider-selection), [Build and automation examples](../../References.md#pipeline-automation), [Integration precedents](../../References.md#integration-precedents), [Documentation examples](../../References.md#documentation-examples). Each prompt identifies the counterpart and the local source shape to accept.

The [sole build route receipt](../../../build/validation/portfolio-reduction/buildpackaging-stage1/live-20261206/REPORT.md) records the rebased Clang/Ninja DLL candidate, standalone Launcher and ShowcaseEditor builds, runtime inventory, and **562 net support-code lines** removed in the frozen inventory.

The [completed Stage 2 receipt](../../../build/validation/portfolio-reduction/buildpackaging-stage2/973ffd4/REPORT.md) records the fixed suite composition, retired automation entry points, native products and GPU-crash build checks.

The [Stage 3 receipt](../../../build/validation/portfolio-reduction/buildpackaging-stage3/973ffd4/REPORT.md) records the reduced reviewer inventory, diagnostic identity, paired ZIP measurement, preserved importer and relocated startup checks.

The [cleanup receipt](../../../build/validation/portfolio-reduction/buildpackaging-cleanup/ffc32d3/REPORT.md) records the direct build and staging entry points, cache admission, and archive import checks.

Use the [shared source design checks](README.md#reshape-the-surviving-design) in the affected stage.

## Footprint and reduction obligation

The CMake directory snapshot is **45 files / 2,840 lines**, down 367 lines from 3,207. See the [6 December source inventory](../PortfolioScopeDecisions.md#where-the-code-footprint-actually-is) for the counting basis.

## Recorded maintainer workflow and build selection

This is the pre-reduction workflow and observed environment, retained for Stage 0 comparison. The versions and commands describe the recorded baseline, not the selected future route or current-release qualification. The approved Clang/Ninja/Rider/DLL decisions and their conditional exits above remain authoritative.

### Requirements

The recorded Windows baseline is below. This is existing build evidence, not a second compiler/IDE support commitment:

| Tool | Version |
| --- | --- |
| Visual Studio Community / MSVC | 2026 18.7.0 / 14.51.36231 |
| Windows SDK | 10.0.26100.0 |
| CMake / Git for Windows | 4.3.3 / 2.54.0 |
| Qt | 6.11.1, MSVC x64 |
| Vulkan SDK | 1.4.350.0, with Slang 2026.8 and DXC 1.9.0.5347 |

Observed candidate tools on 25 November: **clang-cl/lld-link 22.1.3, Ninja 1.13.2 and Rider 2026.1.2**; the installed CMake remains 4.3.3. The [build-stack recommendation](../PortfolioScopeDecisions.md#recommended-windows-build-stack) compares generators, names the retained Windows compatibility inputs and leaves Rider/native-debug/DLL qualification open. These versions describe the observed setup, not the latest available releases.

The offline shader tool stages ShaderMake, `dxc.exe`, `slangc.exe` and their DLL/module payloads through its CMake owner. `DXC_SDK_ROOT`, `SLANG_SDK_ROOT` and `SPIRV_TOOLS_SDK_ROOT` select explicit SDK inputs; ShaderMake does not acquire compilers. The tool's `slang-standard-module-*` trees are managed SDK payload: unchanged preparation preserves them; SDK changes repair/prune their contents. Slang 2026.8 full-PDB CLI export needs the pinned [loop-location](../../../ThirdParty/slang/Patches/SlangLoopSourceLocations.patch) and [debug-format](../../../ThirdParty/slang/Patches/SlangDebugInformationFormat.patch) corrections. Use short paths: the SDK directory exporter can omit long-path artifacts, which the cooker rejects. Ordinary SDK setup does not amend qualified GPU-crash receipts.

The project and standalone Launcher minimum is CMake 3.30, including its configuration-aware transitive dependency metadata; the [Visual Studio 18 2026 generator](https://cmake.org/cmake/help/latest/generator/Visual%20Studio%2018%202026.html) below requires 4.2+. Launcher currently uses four top-level build jobs, with separate MSVC/Visual Studio per-project compile policy. The proposed Ninja starting bound on this 16-core/32-thread, approximately 64-GB machine is 16 compile jobs and at most two links, subject to timing/peak-memory checks. It is not a measured optimum. Private PCHs do not replace explicit includes.

### Build Launcher

These are the **current baseline commands**, retained until the Clang/Ninja migration is qualified; they are not the selected future workflow. Use a short checkout path. Run them from the repository root with your Qt path. If a command fails, skip commands that need its outputs, record the affected baseline check and continue independent work.

```powershell
cmake -S Tools/Launcher -B build/private/tools/SparkleLauncher -G "Visual Studio 18 2026" -A x64 -DCMAKE_PREFIX_PATH=C:/Qt/6.11.1/msvc2022_64
cmake --build build/private/tools/SparkleLauncher --config DevelopmentEditor --target SparkleLauncher --parallel 4
& ./artifacts/dev/Tools/SparkleLauncher/Binaries/DevelopmentEditor/SparkleLauncher.exe
```

Launcher selects content and builds, cooks and runs Editor or Game. Select scenes before cooking. Empty requires no example download.

### Command-line example

With only Empty selected in `Projects/Showcase/Levels.catalog`, prepare and run an Empty Game. A failure leaves the dependent steps in this example open.

```powershell
$launcher = './artifacts/dev/Tools/SparkleLauncher/Binaries/DevelopmentEditor/SparkleLauncher.exe'
$profiles = '--editor-profile', 'ShippingEditor', '--game-profile', 'ShippingGame'
& $launcher @profiles --run workspace.sync-code
& $launcher @profiles --run workspace.build.game
& $launcher @profiles --run cook.tools.prepare
& $launcher @profiles --run cook.all
& $launcher @profiles --level Empty --product game --graphics-api d3d12 --run levels.run
```

`--level` selects sync/run, not cook scope. Only selected assets download. Offline use requires completed preparation.

Build and dependency files are under `build/`; binaries and cooked content are under `artifacts/dev/`. [SparkleArtifactContract.cmake](../../../CMake/SparkleArtifactContract.cmake) defines the paths. Source and extracted products use the same workspace layout.

The root [CMakeLists.txt](../../../CMakeLists.txt) composes the project. Shared policy lives under `CMake/`; [EngineModule.cmake](../../../Engine/CMake/EngineModule.cmake) owns module linkage/exports. Modules declare sources, dependencies and SDK/deployment rules. Runtime inventories follow linked targets, including private transitive dependencies; owners explicitly stage dynamic plugins/data. Keep one artifact layout and dependency inventory.

Cook cleanup affects the current project's selected output categories. Scenes And Meshes includes dependent scene assets and the registry; textures and shaders have separate scopes. Clean Cook All and Cooked Outputs remove the project's entire cooked tree.

### Build-selection sources

The current [build-stack decision](../PortfolioScopeDecisions.md#recommended-windows-build-stack) applies these precedents to the installed Windows machine; they are not a measured Sparkle speedup or a company-wide NVIDIA tool mandate.

| Primary source | Decision relevance |
| --- | --- |
| [Rider 2026.1 CMake support](https://www.jetbrains.com/rider/whatsnew/2026-1/) | Direct CMake opening, editing and building became available as Beta. The isolated candidate used Rider 2026.1.2 to navigate, build and hit source breakpoints in Launcher, Editor and Game. The candidate's native build covered all six profiles. |
| [CMake Ninja Multi-Config](https://cmake.org/cmake/help/v4.3/generator/Ninja%20Multi-Config.html), [Ninja execution/pools](https://ninja-build.org/manual.html) | Keep one tree with explicit --config selection and bounded native scheduling. Plain Ninja uses one build type per tree. Actual elapsed time and memory remain local measurements. |
| [Falcor pinned Windows presets](https://github.com/NVIDIAGameWorks/Falcor/blob/759aad033ff610fb0d82c74f7e0a508d0096d5f2/CMakePresets.json) | NVIDIA graphics-project precedent for Ninja Multi-Config on Windows, alongside a VS preset. The Windows Ninja preset uses MSVC; it does not justify claiming an internal clang-cl standard. |
| [clang-cl configuration](https://clang.llvm.org/docs/UsersManual.html#clang-cl), [Windows ABI compatibility](https://clang.llvm.org/docs/MSVCCompatibility.html), [lld-link DLL/PDB support](https://lld.llvm.org/windows_support.html) | Native Clang can retain Microsoft-compatible libraries/runtime/SDK. Ninja needs explicit compiler/environment selection. DLL exports, PDB/source debugging and crash identity must be verified for the selected stack. |

## Existing packaging and publication constraints

1. Configure and build the source workspace through Launcher. Prepare the ShippingEditor Launcher and Editor, the ShippingGame executable, and the workspace cook tools.
2. Select the reviewed Showcase content, sync its required sources, and cook it with `--shader-symbols`. Keep the final export beside the matching shader publication. `ShaderCompilerCliValidation` uses private build output for iteration checks.
3. Run `release_package` using the checkout's canonical `build/` and reviewed `SPARKLE_RELEASE_INPUTS`. The reviewed inputs bind the three Shipping products, cooked content, `README.md`, notices, and the expected system imports. The unsigned internal archive contains one inventory. Its sibling `qualification.json` records source and reviewed input digests, the archive digest, matched executable/PDB identities, and the shader export.
4. Verify the archive hash, extract it, and follow its `README.md` to `LaunchSparkle.cmd`. The source and cook steps belong to the maintainer. Record the extracted run separately from the build. Signing and public-release qualification remain open. [Product declarations](../../../CMake/Packaging/ReleaseProducts.cmake), [stager](../../../CMake/Packaging/Package.ps1), [bundle guide](../../../CMake/Packaging/README.md), [Roadmap](../../Roadmap.md#before-the-first-release).

The combined package requires **both ShippingEditor and ShippingGame inventories**. Multi-config builds produce both; a single Shipping configuration supplies only its own inventory.

The existing [SyncProducts.ps1](../../../CMake/Packaging/SyncProducts.ps1) imports prepared products for a maintainer workspace. General cross-workspace product import is a removal recommendation under BU-05, with its answer still pending; it is not a reviewer delivery requirement. Your source/dependency/content sync remains distinct and retained. Installer/updater, contributor onboarding, old-store migration and a freshness service are outside scope.

Cookers stage complete validated output before publication. Core owns containment, locks, incomplete markers and in-process rollback. Readers retain guards through their final filesystem access, including worker reads; decoding may continue from owned bytes afterward. Interrupted publication or failed rollback requires cleanup and recook, with source/settings outside disposable output. Persisted journal replay and power-loss recovery are unsupported.

## Local style-check workflow

Check every added/modified source, header and shader after the responsibility review:

```powershell
CMake\CodeStyle.ps1 -Mode Check -Path "<repo-relative-file>"
git diff --check
```

Repeat per file. Use `-Staged` only when it covers the whole change; it checks working-tree content, so inspect the actual index for partial staging.

Record the tool, coverage, mechanical result and manual layout review. Repeat affected checks after edits and identify unchecked files. Documentation changes use documentation checks.

## Product qualification stage

### Stage 0: Finish the native build timing baseline

The [Stage 0 design record](../../../build/validation/portfolio-reduction/buildpackaging-stage0/20261128-de3d090/README.md) includes the [configure, build, deployment and packaging owners, output paths and route checks](../../../build/validation/portfolio-reduction/buildpackaging-stage0/20261128-de3d090/20261203-b23be53/reference-and-checks.md).

Freeze matching MSVC and clang-cl control inputs from the submission changelist. Carry over eligible measurements after checking source and target identities. Complete the open cold, no-op and one-file cells in the [matched timing matrix for `973ffd4e6`](../../../build/validation/portfolio-reduction/buildpackaging-stage1/973ffd4/matched-dec06/timing-matrix.json) on isolated roots when other native work settles. The [earlier baseline matrix](../../../build/validation/portfolio-reduction/buildpackaging-stage0/20261128-de3d090/20261203-b23be53/timing-matrix.json) retains its original source identity. Apply the [matched protocol and existing bounds](../../../build/validation/portfolio-reduction/buildpackaging-stage0/20261128-de3d090/20261203-b23be53/protocol.md). Each open timing cell holds its comparison and the matching route adoption decision. Use the recorded 16 compile and two link slots for the matched comparison. After the candidate meets its timing and retained DLL/Rider checks, apply the accepted candidate. Run Native Clean for the incompatible canonical suite and standalone Launcher build trees, preserve the source caches and cooked outputs, and exercise the replacement trees through Launcher.

### Stage 4: Close the inspection bundle and maintainer iteration loop

Decisions: BU-04.

The [Stage 4 receipt](../../../build/validation/portfolio-reduction/buildpackaging-stage4/973ffd4/REPORT.md) records the package guide, isolated shader validation, the recovered ten-scene internal archive, and its separate package checks. Product import remains available to maintainers. The frozen shader tooling comparison records performance, deployment and package checks. [Qualification handoff](../../../build/validation/shadermake/closeout-20261122/qualification-handoff.md) · [Bound result](../../../build/validation/shadermake/stage-2/20261122-next/qualification.json)

- Reconcile the final package with the adopted build route and runtime outputs after the remaining owner changes. Generate the inventory and source, executable, PDB, and shader identities from the final reviewed inputs. Verify the final archive against that inventory and dependency closure.
- Run every promised scene in Editor and Game on D3D12 and Vulkan from that exact archive on a disconnected clean Windows machine with a standard-user token. Observe English keyboard and mouse controls, basic animation, state writes and explicit failure reporting. Keep the matching source-build and cook receipt separate from package observations. Reuse matching development observations from the [ten-scene smoke matrix](../../../build/validation/portfolio-reduction/showcase-stage-3/REPORT.md#prepared-runtime-matrix).
- Rehearse cold source sync/build/cook/run and warm no-change iteration through the adopted Launcher route. Check the Roadmap limits and the final package byte totals. Keep relocation, publication interruption and recovery, and maintained product import tied to the final artifact identity.
- Resolve the D3D12 Empty Game close failure and the Vulkan Cornell Box Editor queue device loss observed in the internal replay. Close the existing Vulkan startup and image gates with matched native evidence. Review per-file rights, notices and signing for the actual published payload. Clear rights for Modern Sponza before publishing its sources, derivatives or previews. [Showcase rights](../../../Projects/Showcase/README.md#preparation-and-notices) · [Observed runtime failures and publication limits](../../../build/validation/portfolio-reduction/buildpackaging-stage4/973ffd4/REPORT.md#package-verification)
