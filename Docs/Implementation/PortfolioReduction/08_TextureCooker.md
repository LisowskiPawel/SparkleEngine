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

## Stage 0: Freeze retained texture admission controls

Reuse the [design and checks record](../../../build/validation/portfolio-texturecooker-stage0-20261128/report.md).

**Implementation prompt:**

```text
Finish Stage 0 of Docs/Implementation/PortfolioReduction/08_TextureCooker.md. Use the existing design record.

Apply the shared Stage protocol in Docs/Implementation/PortfolioReduction/README.md#stage-protocol.

Update the native Bistro and Knight image and request inventory after the owning importer decision. Establish the affected retained codec and request controls, including PNG/TGA through stb, JPEG through WIC, manual BC6H versus automatic RGBA32F and the unsigned BC6H negative-HDR expectation. Carry these controls into stages 1 and 2.

Acceptance criteria
- Reference shape. Study DirectXTex image API in Docs/References.md#integration-precedents. Sketch a checked request followed by decode, mip/color/channel processing and publication. Isolate input-family dispatch from DirectXTex mechanics and any worker or output-lifetime decision.
```

## Stage 1: Remove unused input admissions

Decisions: TX-05, TX-06.

**Implementation prompt:**

```text
Implement Stage 1 of Docs/Implementation/PortfolioReduction/08_TextureCooker.md: Remove unused input admissions.

Apply the shared Stage protocol in Docs/Implementation/PortfolioReduction/README.md#stage-protocol.

Required delivery:
Remove PSD/PIC/PNM-family and BMP/GIF source admission and exclusive handling. Keep the cook-request-file codec, validation, help and errors. Reject unsupported formats explicitly before publication and preserve BMP screenshots and shared JPEG/stb users.

Acceptance criteria
- Reference shape. Study DirectXTex image API and Assimp build options in Docs/References.md#integration-precedents. Keep one explicit decoder admission decision and leave supported decode/processing in the existing owners. Verify unsupported formats disappear from selection without adding an adapter per format or altering BMP screenshot output.
- Retained PNG/JPEG/DDS/HDR/EXR requests still cook with correct mip/color/channel output. Removed formats are rejected while accepted output stays intact. Measure the actual diff.

Failure modes to reject
- Shared JPEG/PNG/TGA loading or BMP screenshot output is deleted with unsupported texture admissions.
- Removed formats still have a fallback, or invalid input replaces an accepted cooked texture.
```

## Stage 2: Simplify retained parallel processing/request ownership

Decisions: TX-01, TX-02, TX-04, TX-08.

**Implementation prompt:**

```text
Implement Stage 2 of Docs/Implementation/PortfolioReduction/08_TextureCooker.md: Simplify retained parallel processing/request ownership.

Apply the shared Stage protocol in Docs/Implementation/PortfolioReduction/README.md#stage-protocol.

Required delivery:
Remove duplicate format/property/policy state uncovered by stage 1. Keep RGBA32F default and explicit BC6H quality fallback/opt-in, bounded parallel preparation and one request format shared with AssetCooker. No new texture-container/format framework or blanket decoder replacement.

Acceptance criteria
- Reference shape. Study DirectXTex image API and enkiTS C task scheduler API in Docs/References.md#integration-precedents. Read request preparation, parallel processing and publication as distinct steps. Keep DirectXTex mip/compression calls in the processor and one request policy record from producer through consumer.
- Check dimensions, HDR range/non-finite rejection, BC quality, normal orientation and preserved DDS mips with identified controls. Cancellation/child failure preserves accepted products; no-op cook and actual prepared requests agree. Benchmark throughput/peak memory only if this stage changes processing/concurrency.

Failure modes to reject
- RGBA32F/BC6H, HDR range, normal orientation, channel/color policy or DDS mip preservation changes incorrectly.
- A request/policy rewrite leaves duplicate schemas/state, corrupts publication or serializes independent texture work.
```

## Cleanup stage

**Implementation prompt:**

```text
Implement the cleanup stage in Docs/Implementation/PortfolioReduction/08_TextureCooker.md. Review Tools/Cooking/TextureCooker, including TextureCookShared across the whole owner and its real callers. Ship ready deletions in the current session.

Apply the shared Stage protocol in Docs/Implementation/PortfolioReduction/README.md#stage-protocol.

Start with the request codec, decode, worker completion and output publication. Delete remaining report-only data, duplicate input checks and repeated logs or exception wrappers. Keep the single request admission, the failure that identifies the input, supervised progress consumed by Launcher, and the safety of accepted output.

Run the actual cook command with a retained input and an invalid or missing source. Confirm that an unsuccessful cook preserves the accepted textures and that the retained progress stream still parses.

Acceptance criteria
- Reference shape. Study DirectXTex image API in Docs/References.md#integration-precedents. Keep one request/load error at admission and owned failures at processing or publication. Remove reporting-only fields and repeated checks so the cook workflow remains readable without opening codec or compression details.
- Review the texture request codec policy templates. Prefer direct named conversions while preserving the admitted values and file format.
```

## Ownership handover

Before closing the last stage, read the surviving implementation with its callers and explain its data flow, invariants, threading, failures and destruction in plain source-oriented terms. Remove newly unused state/types/files/build membership, temporary validation code and duplicated comments/docs. Keep evidence outside active plans and current architecture guidance with its proper owner. The shared completion gate applies even to an all-retained module; do not invent deletions to satisfy a line quota.

Take the next ready implementation prompt. Prune verified actions and continue independent work while any checks stay open.
