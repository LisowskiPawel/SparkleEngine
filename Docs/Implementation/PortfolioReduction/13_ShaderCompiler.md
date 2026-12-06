# ShaderCompiler: staged reduction plan

[Execution order and shared delivery rules](README.md) | [Closed scope record](../PortfolioScopeDecisions.md) | [Engineering](../../Engineering.md)

Status: active. Follow the [shared stage protocol](README.md#stage-protocol).

**Execution order: 13 of 21.** Resume Stages 2-3 in Wave 7 after the retained shader/pass set settles. Use the [stage queue](README.md#suggested-execution-order) for ready work. Dominant owners can change this module earlier as part of an owned change.

[Design and baseline record](../../../build/validation/portfolio-reduction/shadercompiler-stage-0/REPORT.md)

## Outcome and ownership

Keep one incremental parallel shader tool with DXC and Slang and matched native debug data. Establish equivalence before replacing the first-party preprocessor.

**Retain:** DXC and Slang, target enumeration, shader-id/changed/include closure selection, bounded parallel sessions, runtime reflection/host ABI checks, accepted-output publication, symbols/source identity and required native exports.

**Target flow:** Typed registered shaders + source/include identity -> independent compiler sessions -> checked code/reflection/debug products -> one accepted publication -> runtime reload and native debugging.

Dominant execution owner for: CP-01, CP-02, CP-03, CP-04, CP-05, CP-06, CP-07, CP-08, CP-09, CP-10. Cross-module deletion/refactoring is authorized for this owner's complete system; keep touched module dependency/lifetime rules.

## Adapt the surviving design

- **Runtime-oriented products:** keep the cook request and result focused on code, reflection, debug data and publication. Preserve native symbols and the SPIRV-Tools disassembly used by debug export.
- **Delegate supported mechanics:** keep compiler-specific include/preprocess/compile operations at the actual DXC/Slang boundary. Replace first-party preprocessing only through its qualified smaller path, then remove old intermediates and include-policy mirrors. Registered shader selection, independent sessions, source/include identity, typed ABI checks and accepted-output reload stay explicit and parallel.

**Structural acceptance:** run changed/include invalidation, symbols/source correlation, both target layouts and reload/cancel/failure publication checks on real callers. Show net savings including compiler adapters and debug products. A report-shaped runtime model, lost source identity or a shipped old/new preprocessing path fails; conditional failure leaves the sole authorized path and the stage open.

**References used in the stages.** [Integration precedents](../../References.md#integration-precedents). Each prompt identifies the counterpart and the local source shape to accept.

Apply the [shared before/after design gate](README.md#reshape-the-surviving-design) within the existing owning stages; these requirements do not authorize additional feature cuts.

## Footprint and reduction obligation

Measure the native replacement against the retained source preparation, mount policy and callers. Include the adapter, build and staging changes in the net footprint.

## Named retirement closure

These are source-audit seeds for the owning stages, including indirect code/build/data paths. Follow the shared last-consumer fixed-point procedure; names alone are not a blind delete list. Refresh actual callers before editing. Remove a closure row only when its owning stage is verified complete; split a partially delivered row rather than retain a completed diary. Full third-party runtime/build removals require their own last-consumer proof.

| Decision / owning stage | Direct system and secondary retirement to close | Protected surviving consumers / boundary |
| --- | --- | --- |
| CP-04; stage 2 | Retire the remaining first-party include expansion after the native path can capture the same source and dependency snapshot under Sparkle's mount policy. Recheck callers, validation and SDK staging. | Canonical source containment, include invalidation and diagnostics, private source and debug correlation, and concurrent DXC and Slang sessions. |

## Existing workspace validation entry points

In the configured root workspace, run `code_style_check` or `ShaderCompilerCliValidation` with `cmake --build build --config <Profile> --target <Target>`. Shader validation cooks DXIL and SPIR-V into Shared's cooked shader directory. The target checks full and selective publication, determinism and matched `--debug-info` exports.

## Outstanding shader-tool product qualification

ShaderMake code/build/CLI checks do not qualify development Editor reload/cancel/close, D3D12/Vulkan pipelines or native shader-source correlation; verify retained developer functionality, compiler/SDK delivery for your workflow and the frozen compiler cost cells against the [bound qualification record](../../../build/validation/shadermake/stage-2/20261122-next/qualification.json) and [remaining constraints](../../../build/validation/shadermake/closeout-20261122/qualification-handoff.md). Do not require compiler/SDK setup merely to run the inspection bundle.

The prepared ordinary Slang SDK with both maintained patches publishes a matched DXIL PDB for `ComputeClearCS`. The SDK admitted for GPU crash diagnostics omitted the PDB in the same replay. Qualify an SDK that supplies the full PDB at the final diagnostic product identity.

## Stage 2: Replace first-party preprocessing only through proven compiler reuse

Decisions: CP-04.

Native replacement remains open. DXC and Slang callbacks and dependency files omit inactive literal includes that Sparkle validates. Slang also normalizes traversal segments before its filesystem read callback. Keep the single source preparation path until a smaller native boundary preserves authored-path admission and dependency failures. Verify source correlation with the exact compiler and debugger inputs before retiring the expander.

**Implementation prompt:**

```text
Implement Stage 2 of Docs/Implementation/PortfolioReduction/13_ShaderCompiler.md: Replace first-party preprocessing only through proven compiler reuse.

Apply the shared Stage protocol in Docs/Implementation/PortfolioReduction/README.md#stage-protocol.

Required delivery:
Investigate a smaller ShaderMake/DXC/Slang-owned include path with a minimal virtual-path adapter only if required. Preserve source mount containment/canonicalization, include closure/invalidation, defines/entry identity, diagnostics and debug-source mapping. Keep parallel isolated compiler sessions. Remove the old machinery/callers together after a candidate is both smaller end to end and semantically equivalent; no permanent dual path or speculative include service.

Acceptance criteria
- Reference shape. Study DXC include handler alongside Slang session and reflection APIs in Docs/References.md#integration-precedents. Use the native include handler or session filesystem for compiler reads while Sparkle supplies the minimal mount/identity policy. Track actual dependencies and debug paths without parallel preprocessors or one global mutable session.
- Compile representative shared/nested includes and retained stages for DXIL/SPIR-V through both kept backends where supported. Changed includes select exactly affected shaders; escaping/missing includes fail without replacing accepted outputs. Source correlation/native debugging works at this exact toolchain identity. If the contract is not met, keep the minimum current path and leave conditional retirement open.

Failure modes to reject
- Native includes change containment, include closure/invalidation, diagnostics or source correlation.
- A failed replacement leaves old/new preprocessors or a compatibility filesystem active; a smaller but incorrect candidate is accepted.
```

## Stage 3: Close retained compiler/publication boundaries

Decisions: CP-01, CP-02, CP-05, CP-06, CP-07, CP-10.

- Exercise Editor compile, reload, cancellation and close against the final shader set on D3D12 and Vulkan. Verify session settlement and continued use of the accepted shader files after failure.
- Qualify the exact code, symbols and source lookup on the final GPU diagnostic products. Slang SPIR-V debug data embeds invocation paths, so validate debugger lookup and repeatability with the final SDK and generated paths.
- Recheck the shader registrations after any Reference or PTLAS retirement by its renderer owner.

## Cleanup stage

**Implementation prompt:**

```text
Implement the cleanup stage in Docs/Implementation/PortfolioReduction/13_ShaderCompiler.md. Review Tools/Shaders/ShaderCompiler across the whole owner and its real callers. Ship ready deletions in the current session.

Apply the shared Stage protocol in Docs/Implementation/PortfolioReduction/README.md#stage-protocol.

Start with CLI reports, job dispatch, DXC/Slang failures, reflection and stage publication. Remove nonessential summaries, repeated per-shader logging and catches that only restate native errors. Keep the compiler source location and actionable error, host/shader ABI and checks on the accepted output, and existing symbols and source correlation used by graphics tools.

Use existing project inputs to check the affected compile or reload path. For a compile-error case, confirm the expected compiler result and that the accepted shaders remain usable.

Acceptance criteria
- Reference shape. Study ShaderMake frontend alongside Slang session and reflection APIs in Docs/References.md#integration-precedents. Keep compiler failure and source location at the native adapter's result boundary. Remove optional reports and repeated translation while compile, reflect and publish remain distinct named operations.
```

## Ownership handover

Before closing the last stage, read the surviving implementation with its callers and explain its data flow, invariants, threading, failures and destruction in plain source-oriented terms. Remove newly unused state/types/files/build membership, temporary validation code and duplicated comments/docs. Keep evidence outside active plans and current architecture guidance with its proper owner. The shared completion gate applies even to an all-retained module; do not invent deletions to satisfy a line quota.

Take the next ready implementation prompt. Prune verified actions and continue independent work while any checks stay open.
