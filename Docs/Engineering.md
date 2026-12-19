# Developer guide

[Goals](Goals.md) | [Code style](CodeStyle.md) | [Roadmap](Roadmap.md) | [Scope decisions](Implementation/PortfolioScopeDecisions.md)

Durable engineering principles for a small, understandable graphics portfolio. Module plans own current commands, environment requirements, implementation choices and qualification records.

## Build and run

Keep one documented maintainer workflow with reproducible dependencies, efficient incremental builds and useful native debugging. Build, cook and source acquisition serve the maintainer.

Keep workspace, generated products and authored inputs distinct. Runtime discovery follows one explicit layout and dependency authority. Exact setup commands and supported tool versions belong with the workflow that uses them.

### Rider on Windows

Open the repository [CMakeLists.txt](../CMakeLists.txt) in Rider. In CMake profiles, disable the generic `Debug` profile and enable the imported `rider - editor`, `rider - game`, and `rider - launcher` profiles. Select `ShowcaseEditor`, `ShowcaseGame`, or `SparkleLauncher` from the shared [.run configurations](../.run/) to build before running or debugging. The imported `debug-editor` and `debug-game` presets select Debug. Use `shipping-editor` or `shipping-game` for local performance builds. Launcher offers all three configurations. The `cook-tools` preset builds the development cook pipeline.

Launch Rider and Launcher from an initialized x64 Windows SDK and Microsoft C++ tools environment. Set `VCToolsInstallDir`, `VCToolsRedistDir`, `WindowsSdkDir`, `WindowsSDKVersion`, `UniversalCRTSdkDir`, `UCRTVersion`, `INCLUDE` and `LIB` in that environment. Point `VCToolsRedistDir` at the versioned redistributable root with an `x64` directory. The standalone Microsoft C++ Build Tools provide the STL, CRT and x64 assembler. Put LLVM and Ninja on `PATH` and install the Qt 6 x64 MSVC ABI kit, Vulkan SDK and shader compiler SDKs. Set `SPARKLE_CLANG_CL_EXE` to select an LLVM installation explicitly or `SPARKLE_QT_ROOT` to select a Qt kit outside `C:/Qt`.

[CMakePresets.json](../CMakePresets.json) owns the shared Ninja Multi-Config, clang-cl and LLD route. The `rider` preset generates into `build/variants/rider-clang/` and publishes products and symbols under `artifacts/rider-clang/`. Rider builds the suite directly. Launcher reads the staged products for its variant. The canonical Launcher uses `build/` and `artifacts/` for the suite, and its standalone product build uses `build/private/tools/SparkleLauncher/`. These routes share the [third-party layout and cleanup contract](../ThirdParty/README.md).

Use an ignored `CMakeUserPresets.json` inheriting `rider` for machine-specific paths when needed. Enable only one configure-preset family per build directory. For an additional build tree, set `binaryDir` to `${sourceDir}/build/variants/<name>` and `SPARKLE_ARTIFACT_VARIANT` to the same name. Any local build preset can inherit its shared counterpart and select the local configure preset through `configurePreset`.

Rider keeps its project settings in `.idea/`, and Ruff keeps its cache in `build/cache/ruff/`. Keep the workspace's `.sparkle-source-cache.lock` in place so configure, build, dependency Sync and Clean coordinate access to source dependencies. Use the repository root as the Git directory mapping and sign in under **Version Control → GitHub** for pull requests.

From the initialized x64 shell, run [SyncThirdParty.bat](../SyncThirdParty.bat) for a fresh checkout or after dependency
pins change. Configure with `cmake --preset rider`, then build with `cmake --build --preset editor` or
`cmake --build --preset game`. Use `cmake --build --list-presets` to list the other targets. Start with a fresh tree
when switching generators. See the [workspace maintenance commands](../ThirdParty/README.md) for the cache and cleanup
layout.

Build the Launcher and cook tools through Rider. Follow [Showcase preparation](../Projects/Showcase/README.md#preparation-and-notices) to cook selected content for Editor and Game.

## Making a change

Understand the affected owner, callers, data flow and existing equivalents before editing. Preserve unrelated work. State the intended result, constraints and useful validation before implementation; work in reviewable batches.

Read complete changed functions and their neighbors, repair callers and build membership, and remove replaced code as the change lands. Record what was checked, the observed result and remaining limits. Reuse earlier evidence only while its relevant inputs still match.

## Module boundaries

A system owns its algorithms, mutable state, validation, cancellation and lifetime. Callers use narrow contracts; composition connects concrete owners. Orchestration expresses intent at one useful abstraction level, while cohesive operations own implementation mechanics.

Put cross-module contracts in Public and implementation in Private. New public APIs need two real consumers or one necessary host/module boundary; existing foundation contracts are judged by purpose and semantics. Dependencies follow actual use, not convenient transitive includes.

Core is product-independent. GameFramework does not depend on Renderer or RHI; RHI does not depend on Renderer. Native types remain within a backend or an explicit interop boundary. Keep platform, world, frontend, rendering and graphics-API responsibilities distinct.

Prefer direct code over speculative extensibility. New caches, queues, layers, modes and APIs need a current consumer and a real invariant or lifetime. Avoid god classes, forwarding-only collaborators, generic state bags and duplicate authorities.

After a scope cut, reshape surviving contracts and control flow around the remaining requirements. Retire unused callers, state, dependencies and products together. Measure the complete replacement, including moved code and adapters; relocation alone is not simplification.

Reuse supported library mechanisms where appropriate. Own integration, source identity, failure handling and resource lifetime; external examples do not override local contracts or demonstrate a local performance improvement.

### Execution ownership

Preserve distinct game and render threads, explicit immutable handoff and bounded frame lead. Keep dependency-correct parallel world, loading, cooking, compilation and recording work. Removing multithreading or serializing independent work is prohibited as a simplification strategy.

GameFramework owns the mutable world and publishes immutable read snapshots for game-side readers. Renderer owns its own
scene and applies ordered, owned frame submissions. A submission carries render values and may retain immutable assets
through owning handles. GPU resource retirement follows completion on the queues that used the
resource. [Scene ownership and resource lifetime precedents](References.md#integration-precedents)

Respect UI/native thread affinity, game-owned mutation, per-worker recording ownership and queue-specific submission. Use explicit dependencies and fence-governed retirement across GPU queues. Composition supplies execution resources; domain owners control admission, cancellation and settlement.

Published results and cancellation are not physical completion. Keep inputs, callbacks and reservations alive until all readers settle; do not invoke reentrant callbacks under locks they can reacquire. Shutdown must settle owned work and required native diagnostics safely within declared bounds.

### File placement

Group implementation by responsibility, shared invariant, lifetime or backend. Public exposes contracts; Private contains mechanisms. Keep dependency recipes and required patches with their library, and native integration with its consumer.

Create files and folders for independent responsibilities, not file counts. Small cohesive surfaces may stay together. Avoid generic helper directories, forwarding namespaces and fragmentation that hides a shared invariant. Names should let a reader find the actual owner.

## Data and lifetime

Borrow or move before copying. Extra storage needs an authority, lifetime and invalidation rule. Choose data-oriented layout from access patterns and size; define CPU/GPU representations, bounds and arithmetic explicitly.

Prefer values and sole ownership; use shared ownership only for a real shared lifetime. Views and callback captures do not extend their inputs' lifetime. CPU settlement and GPU completion are separate obligations.

Validate immutable input at admission and express guaranteed presence through construction or references. Check changing identity, capacity, thread ownership and retirement at consumption. Report useful errors at their owner instead of duplicating checks and logs.

Publish complete immutable results. Failed edits and saves preserve accepted authored output; incomplete generated output is rejected and regenerated. Scene replacement has its declared failure policy and safe partial-construction cleanup, without implying a rollback guarantee. Navigation and explicit authoring edits remain distinct.

### Compatibility

There is no supported internal legacy format or public plugin ABI. Change owned representations in place, update all producers and consumers, remove replaced paths and regenerate disposable output. Do not add internal schema/ABI versions, migrations, aliases, disabled legacy modes or parallel implementations.

Required external versions, provenance and stale-handle/lifetime counters are different contracts. Persisted user data or installed external consumers require an explicit product decision.

## Verification

Review behavior, ownership and function responsibility as well as style. Start with the smallest check that can falsify the claim; broaden to native execution, image and performance checks when the changed contract requires them. Record compile and runtime results independently.

Exercise relevant failure, cancellation, bounds, concurrency, publication and delayed-retirement paths through actual consumers. Shared-library changes need a real consumer; source moves need correct build membership. Keep executable checks with their invariant, not in a separate source-text policy framework.

Bind observations to relevant source, inputs, configuration and environment. Record the method, expected result or tolerance, observation and exclusions. An unobserved gate stays open; later changed inputs require affected checks again.

Permanent test-only additions require explicit project approval. Remove temporary probes before submission and preserve existing tests unless their retirement is agreed. Keep raw evidence outside active guides.

### Script ownership

Every script needs an actual workflow, caller and useful result. Prefer supported build/compiler/formatter tools and retain project-specific rules where needed. Entry points validate inputs and compose subject-owned operations; supervision, rollback and cleanup stay with the owner.

Update callers when moving a script and remove unused workflows with their exclusive helpers. Check the affected success and failure paths.

### Performance and images

Fix workload, settings, reference domain, uncertainty and acceptance bounds before measuring. Separate correctness, image quality and cost; use analytic or independent comparisons with stated limits. A second internal renderer is not a validation requirement.

Report stable per-run distributions, memory and overhead. Preserve useful parallelism and compare equivalent quality and work. Account for correlated frames and equal sampling; inconclusive results stay inconclusive.

Separate instrumented captures from optimized timing. Distinguish CPU time, GPU intervals and presentation latency, and distinguish logical bytes, allocator storage, device budgets and memory high-water.

## Writing documentation

Keep the five guides durable and high-level: Goals owns purpose and product boundaries; Engineering owns engineering principles; CodeStyle owns coding conventions; References owns source material and lessons; Roadmap owns outcome priorities and product limits.

Current commands, installed versions, source/API inventories, module-specific designs, stage prompts, checklists, bugs and qualification receipts belong with the relevant implementation or study. Link to the owner rather than copying the detail into a guide. A completed stage should not add a progress paragraph to these five documents.

Add a rule only for a recurring need that survives the current implementation. Search the existing owner, remove repetition and update the guide only when a lasting principle or requirement changes. Preserve useful numerical requirements and dated source evidence without embedding their execution history in the guides.

Prune verified completed work from active plans, keep only unmet actions for partial work and preserve evidence separately. Keep stable stage/decision numbers and repair links; remove an exhausted plan while retaining durable requirements with their owner. Check documentation links, text integrity and whitespace after edits.
