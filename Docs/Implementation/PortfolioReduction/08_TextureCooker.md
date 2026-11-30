# TextureCooker: staged reduction plan

[Execution order and shared delivery rules](README.md) | [Closed scope record](../PortfolioScopeDecisions.md) | [Engineering](../../Engineering.md)

Status: planned, source inspected on 25 November 2026 at `039d7b802` with the current documentation working tree. No stage is delivered by writing this plan. The [shared stage protocol](README.md#stage-protocol) applies without duplication here; remove each verified stage in the delivery change.

**Execution order: 08 of 21 (first focused visit).** Start: Stages 0-1 in Wave 2. Resume / dependency: Stage 2 in Wave 5 after MeshCooker/MaterialCooker and SceneCooker stage 3. Use the [stage queue](README.md#suggested-execution-order) for ready work. Dominant owners can change this module earlier as part of an owned change.

## Outcome and ownership

Trim unused input/report support while retaining a correct standalone parallel texture pipeline and its explicit quality policies.

**Retain:** Standalone request-file cooking, validation/failure behavior, GPU BC processing, DDS mip preservation, PNG/JPEG and HDR/EXR inputs, RGBA32F default and BC6H opt-in, native texture dimensions/channel/color contracts.

**Target flow:** Asset/MaterialCooker checked request -> source decode -> parallel processing/mips/compression -> validated complete output -> accepted publication.

Dominant execution owner for: TX-01, TX-02, TX-04, TX-05, TX-06, TX-07, TX-08. Cross-module deletion/refactoring is authorized for this owner's complete system; keep touched module dependency/lifetime rules.

## Adapt the surviving design

- **Narrow admissions:** simplify decoder routing and admitted-extension policy when unused source formats are removed. Retain the shared stb/WIC paths for supported inputs.
- **One processing contract:** checked texture requests flow through owned decode, mip/channel/color processing, BC compression and validated output publication. Reduce duplicate request/source/output state and unnecessary dispatch layers; retain bounded parallel work and independent valid choices such as RGBA32F default versus BC6H opt-in and DDS mip preservation.

**Structural acceptance:** cook the retained PNG/JPEG/DDS/HDR/EXR cases through real asset/material requests, including invalid data, cancellation and HDR/BC outputs. Compare request/state/API surface and retained source uses. A one-branch plugin decoder registry or removal of WIC merely because BMP input is gone fails; screenshot BMP output is a separate consumer.

**References used in the stages.** [Integration precedents](../../References.md#integration-precedents). Each prompt identifies the counterpart and the local source shape to accept.

Apply the [shared before/after design gate](README.md#reshape-the-surviving-design) within the existing owning stages; these requirements do not authorize additional feature cuts.

## Footprint and reduction obligation

The [frozen inventory](README.md#footprint-and-size-targets) counted **30 files / 2,019 physical code/script lines**. Count the net source change across the remaining format cuts and their callers.

Measured containing scopes that need a smaller replacement (overlapping; **not deletable totals**):

| Decision | Existing shared/replacement scope |
| --- | --- |
| TX-05 | 2 files / 200 lines |
| TX-06 | 1 files / 149 lines |

## Named retirement closure

These are source-audit seeds for the owning stages, including indirect code/build/data paths. Follow the shared last-consumer fixed-point procedure; names alone are not a blind delete list. Refresh actual callers before editing. Remove a closure row only when its owning stage is verified complete; split a partially delivered row rather than retain a completed diary. Full third-party runtime/build removals require their own last-consumer proof.

| Decision / owning stage | Direct system and secondary retirement to close | Protected surviving consumers / boundary |
| --- | --- | --- |
| TX-05; stage 1 | Unused PSD/PIC/PNM-family admission. Remove dispatch/extensions/help/validation and format-only helpers that have no selected input; inspect embedded/default/manual requests as well as top-level asset files. | stb remains for PNG/TGA; shared decoder/cooked texture contracts and parallel processing stay. |
| TX-06; stage 1 | BMP/GIF texture admission through WIC. Remove format admission and exclusive multi-frame/probe handling only after verifying remaining JPEG callers; update help/rejection/cook source identity. | WIC/JPEG and ordinary BMP screenshot output; output encoder and input decoder are separate. |

## Stage 0: freeze the actual responsibility and smaller target

Recheck retained external and embedded image references after importer decisions. Identify shared stb/WIC dispatch: PNG/TGA still use stb, JPEG still uses WIC. Do not count those libraries as removable. KTX retirement is already complete and excluded. Inspect manual-request BC6H versus automatic default RGBA32F, not just EXR suffixes.

Start at these current sources (entry/retirement seeds, not a blind delete list):

- [Tools/Cooking/TextureCooker/Private/SourceLoading/TextureSource.cpp](../../../Tools/Cooking/TextureCooker/Private/SourceLoading/TextureSource.cpp)
- [Tools/Cooking/TextureCooker/Private/Processing/TextureProcessor.cpp](../../../Tools/Cooking/TextureCooker/Private/Processing/TextureProcessor.cpp)
- [Tools/Cooking/TextureCooker/Public/TextureCookRequestList.h](../../../Tools/Cooking/TextureCooker/Public/TextureCookRequestList.h)

**Implementation prompt:**

```text
Prepare Stage 0 of Docs/Implementation/PortfolioReduction/08_TextureCooker.md: freeze the actual responsibility and smaller target.
Use the Stage protocol in Docs/Implementation/PortfolioReduction/README.md. Read this module plan and its relevant guides and receipts, refresh actual callers and preserve concurrent work.

If policy denies an action, skip it without retrying or bypassing the denial. If a prerequisite or check is unavailable, leave only the dependent change or qualification open. Record the specific blocker and resume condition in the existing plan, then deliver the next independent item in scope from the stage queue during this session.

Apply this plan's cleanup stage to the affected code. Remove noncritical logs, diagnostics, throws, catches, error handling, checks, asserts and UI copy. Keep critical behavior at its owner and add no clutter. Follow the shared NVIDIA-backed protection rules. Add no diagnostics, logs, assertions or validation checks in Renderer or RHI.

Acceptance criteria
- Reference shape. Study DirectXTex image API in Docs/References.md#integration-precedents. Sketch a checked request followed by decode, mip/color/channel processing and publication. Isolate input-family dispatch from DirectXTex mechanics and any worker or output-lifetime decision.
- Low-complexity acceptance. The proposed call path reads as intent-named steps with explicit inputs and results. Give each function one purpose and group mechanics by capability or lifetime. Reject long mixed-level functions, god files and forwarding-only splits in the proposed design. Plan concrete types and named operations under Docs/CodeStyle.md#templates. Trace existing templates to the callers that still need them and identify ones the change can remove.
- Trace the actual source, producer/consumer and lifetime chain. Identify the affected APIs, state, targets and outputs. List what is retired, who still consumes retained pieces and what remains unresolved.
- Specify the smaller survivor contract and footprint budget. Identify the existing owner checks and error reporting to reuse.
- Fix the relevant success, failure and lifetime checks and any comparison bounds needed to judge the candidate. Preserve the recorded concurrency and lifetime contracts.

Failure modes to reject
- Historical TextureCooker paths, footprint counts or old receipts are treated as current without tracing actual callers/build inputs.

Start the first ready production change in the same session once its callers, required inputs and invariants are understood. Keep only the plan details or evidence needed for decisions that still depend on them.

Once this stage's deliverables and required acceptance checks are complete, delete the entire stage section from the plan in the same change, including this prompt. Deletion marks completion. Remove its completed queue and closure entries, repair links and keep the remaining stage numbers. For partial delivery, keep only the unmet work and checks.
```

## Stage 1: Remove unused input admissions

Decisions: TX-05, TX-06.

**Implementation prompt:**

```text
Implement Stage 1 of Docs/Implementation/PortfolioReduction/08_TextureCooker.md: Remove unused input admissions.
Use the Stage protocol in Docs/Implementation/PortfolioReduction/README.md. Read this module plan and its relevant guides and receipts, refresh actual callers and preserve concurrent work.

If policy denies an action, skip it without retrying or bypassing the denial. If a prerequisite or check is unavailable, leave only the dependent change or qualification open. Record the specific blocker and resume condition in the existing plan, then deliver the next independent item in scope from the stage queue during this session.

Required delivery:
Remove PSD/PIC/PNM-family and BMP/GIF source admission and exclusive handling. Keep the cook-request-file codec, validation, help and errors. Reject unsupported formats explicitly before publication and preserve BMP screenshots and shared JPEG/stb users.

Implementation rules
- Follow the surviving-design and retirement closure in this plan through real producers, consumers, build and active outputs. Preserve retained behavior, concurrency, lifetimes and external ABI. Retire replaced internal paths with their consumers.
- Apply this plan's cleanup stage to the affected code. Remove noncritical logs, diagnostics, throws, catches, error handling, checks, asserts and UI copy. Keep critical behavior at its owner and add no clutter. Follow the shared NVIDIA-backed protection rules. Add no diagnostics, logs, assertions or validation checks in Renderer or RHI.

Acceptance criteria
- Reference shape. Study DirectXTex image API and Assimp build options in Docs/References.md#integration-precedents. Keep one explicit decoder admission decision and leave supported decode/processing in the existing owners. Verify unsupported formats disappear from selection without adding an adapter per format or altering BMP screenshot output.
- Low-complexity acceptance. Read the affected call path at the owning boundary. Intent names and explicit inputs and results show orchestration as ordered steps. Each function has one responsibility and each file groups one cohesive capability or lifetime. Split long mixed-level functions and god files by responsibility. Remove forwarding-only splits and duplicated state. Apply Docs/CodeStyle.md#templates. Avoid new Sparkle-owned templates and replace avoidable existing ones in the affected path with concrete types and named operations.
- Retained PNG/JPEG/DDS/HDR/EXR requests still cook with correct mip/color/channel output. Removed formats are rejected while accepted output stays intact. Measure the actual diff.

Failure modes to reject
- Shared JPEG/PNG/TGA loading or BMP screenshot output is deleted with unsupported texture admissions.
- Removed formats still have a fallback, or invalid input replaces an accepted cooked texture.

Run focused checks through the changed owners and real retained callers using the shared protocol. Record the observed results, source and input identity, net footprint including added and moved code, and unmet acceptance.

Once this stage's deliverables and required acceptance checks are complete, delete the entire stage section from the plan in the same change, including this prompt. Deletion marks completion. Remove its completed queue and closure entries, repair links and keep the remaining stage numbers. For partial delivery, keep only the unmet work and checks.
```

## Stage 2: Simplify retained parallel processing/request ownership

Decisions: TX-01, TX-02, TX-04, TX-08.

**Implementation prompt:**

```text
Implement Stage 2 of Docs/Implementation/PortfolioReduction/08_TextureCooker.md: Simplify retained parallel processing/request ownership.
Use the Stage protocol in Docs/Implementation/PortfolioReduction/README.md. Read this module plan and its relevant guides and receipts, refresh actual callers and preserve concurrent work.

If policy denies an action, skip it without retrying or bypassing the denial. If a prerequisite or check is unavailable, leave only the dependent change or qualification open. Record the specific blocker and resume condition in the existing plan, then deliver the next independent item in scope from the stage queue during this session.

Required delivery:
Remove duplicate format/property/policy state uncovered by stage 1. Keep RGBA32F default and explicit BC6H quality fallback/opt-in, bounded parallel preparation and one request format shared with AssetCooker. No new texture-container/format framework or blanket decoder replacement.

Implementation rules
- Follow the surviving-design and retirement closure in this plan through real producers, consumers, build and active outputs. Preserve retained behavior, concurrency, lifetimes and external ABI. Retire replaced internal paths with their consumers.
- Apply this plan's cleanup stage to the affected code. Remove noncritical logs, diagnostics, throws, catches, error handling, checks, asserts and UI copy. Keep critical behavior at its owner and add no clutter. Follow the shared NVIDIA-backed protection rules. Add no diagnostics, logs, assertions or validation checks in Renderer or RHI.

Acceptance criteria
- Reference shape. Study DirectXTex image API and enkiTS C task scheduler API in Docs/References.md#integration-precedents. Read request preparation, parallel processing and publication as distinct steps. Keep DirectXTex mip/compression calls in the processor and one request policy record from producer through consumer.
- Low-complexity acceptance. Read the affected call path at the owning boundary. Intent names and explicit inputs and results show orchestration as ordered steps. Each function has one responsibility and each file groups one cohesive capability or lifetime. Split long mixed-level functions and god files by responsibility. Remove forwarding-only splits and duplicated state. Apply Docs/CodeStyle.md#templates. Avoid new Sparkle-owned templates and replace avoidable existing ones in the affected path with concrete types and named operations.
- Check dimensions, HDR range/non-finite rejection, BC quality, normal orientation and preserved DDS mips with identified controls. Cancellation/child failure preserves accepted products; no-op cook and actual prepared requests agree. Benchmark throughput/peak memory only if this stage changes processing/concurrency.

Failure modes to reject
- RGBA32F/BC6H, HDR range, normal orientation, channel/color policy or DDS mip preservation changes incorrectly.
- A request/policy rewrite leaves duplicate schemas/state, corrupts publication or serializes independent texture work.

Run focused checks through the changed owners and real retained callers using the shared protocol. Record the observed results, source and input identity, net footprint including added and moved code, and unmet acceptance.

Once this stage's deliverables and required acceptance checks are complete, delete the entire stage section from the plan in the same change, including this prompt. Deletion marks completion. Remove its completed queue and closure entries, repair links and keep the remaining stage numbers. For partial delivery, keep only the unmet work and checks.
```

## Cleanup stage

**Implementation prompt:**

```text
Implement the cleanup stage in Docs/Implementation/PortfolioReduction/08_TextureCooker.md. Review Tools/Cooking/TextureCooker, including TextureCookShared across the whole owner and its real callers. Ship ready deletions in the current session.

Follow the shared cleanup rules in Docs/Implementation/PortfolioReduction/README.md. Remove noncritical diagnostics, logs, throws, catches, error handling, checks, asserts and unnecessary UI copy, including exclusive support code. Preserve critical failures and protected graphics evidence. Add no diagnostics, logs, assertions or validation checks in Renderer or RHI.

Start with the request codec, decode, worker completion and output publication. Delete remaining report-only data, duplicate input checks and repeated logs or exception wrappers. Keep the single request admission, the failure that identifies the input, supervised progress consumed by Launcher, and the safety of accepted output.

Run the actual cook command with a retained input and an invalid or missing source. Confirm that an unsuccessful cook preserves the accepted generation and that the retained progress stream still parses.

Skip any policy-denied action. If evidence or a prerequisite is unavailable, defer only the affected removal and deliver the next independent cut. Run the focused checks through existing tools, record the net removal.

Acceptance criteria
- Reference shape. Study DirectXTex image API in Docs/References.md#integration-precedents. Keep one request/load error at admission and owned failures at processing or publication. Remove reporting-only fields and repeated checks so the cook workflow remains readable without opening codec or compression details.
- Low-complexity acceptance. Read the affected call path at the owning boundary. Intent names and explicit inputs and results show orchestration as ordered steps. Each function has one responsibility and each file groups one cohesive capability or lifetime. Split long mixed-level functions and god files by responsibility. Remove forwarding-only splits and duplicated state. Review existing Sparkle-owned templates across the module and replace avoidable ones with concrete types and named operations. Keep only the narrow generic boundary justified by its actual callers. Review the texture request codec policy templates. Prefer direct named conversions while preserving the admitted values and file format.

Once this stage's deliverables and required acceptance checks are complete, delete the entire stage section from the plan in the same change, including this prompt. Deletion marks completion. Remove its completed queue and closure entries, repair links and keep the remaining stage numbers. For partial delivery, keep only the unmet work and checks.
```

## Ownership handover

Before closing the last stage, read the surviving implementation with its callers and explain its data flow, invariants, threading, failures and destruction in plain source-oriented terms. Remove newly unused state/types/files/build membership, temporary validation code and duplicated comments/docs. Keep evidence outside active plans and current architecture guidance with its proper owner. The shared completion gate applies even to an all-retained module; do not invent deletions to satisfy a line quota.

Take the next ready implementation prompt. Prune verified actions and continue independent work while any checks stay open.
