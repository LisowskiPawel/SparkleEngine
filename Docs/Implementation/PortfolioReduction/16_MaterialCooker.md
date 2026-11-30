# MaterialCooker: staged reduction plan

[Execution order and shared delivery rules](README.md) | [Closed scope record](../PortfolioScopeDecisions.md) | [Engineering](../../Engineering.md)

Status: planned, source inspected on 25 November 2026 at `039d7b802` with the current documentation working tree. No stage is delivered by writing this plan. The [shared stage protocol](README.md#stage-protocol) applies without duplication here; remove each verified stage in the delivery change.

**Execution order: 16 of 21 (first focused visit).** Start: Stages 0-1 in Wave 5 after MeshCooker. Resume / dependency: No independent return visit; participate earlier in complete-system cuts when needed. Use the [stage queue](README.md#suggested-execution-order) for ready work. Dominant owners can change this module earlier as part of an owned change.

## Outcome and ownership

Keep a small material/texture-request boundary that carries the selected rendering semantics correctly.

**Retain:** Distinct library, source material semantics and texture references, correct color/channel/mip policies, camera/light-independent identity and required subsurface/alpha/two-sided behavior.

**Target flow:** Imported material/texture references -> one cook material representation and texture request set -> TextureCooker -> runtime material/shader parameters.

Dominant execution owner for: MA-01. Cross-module deletion/refactoring is authorized for this owner's complete system; keep touched module dependency/lifetime rules.

## Adapt the surviving design

- **One semantic material/request path:** after embedded-cache and composition retirement, simplify material source references, texture keys and writer/request-builder inputs around the retained external sources and one prepared scene. Remove obsolete aliases/intermediates through TextureCooker and runtime consumers; keep one source-qualified texture identity and stable material associations.
- **Preserve rendering meaning:** maintain channel/color-space/mip policies, UV/address behavior, alpha, two-sided and subsurface semantics. Deduplicate shared material/texture requests without copying per mesh instance or introducing another material model. Keep parallel request admission and publication ownership explicit.

**Structural acceptance:** follow Bistro DDS, glTF textures and retained HDR/EXR requests to runtime/shader parameters; inspect deduplication under parallel callers. Show removal of obsolete cache/composition fields, not a new request schema. A second semantic authority, broken source identity or discarded retained material channel fails.

**References used in the stages.** [glTF and material references](../../References.md#path-transport-and-materials), [Code organization examples](../../References.md#code-style), [Integration precedents](../../References.md#integration-precedents). Each prompt identifies the counterpart and the local source shape to accept.

Apply the [shared before/after design gate](README.md#reshape-the-surviving-design) within the existing owning stages; these requirements do not authorize additional feature cuts.

## Footprint and reduction obligation

Containing module baseline: **8 files / 434 physical code/script lines**. Assigned cross-module whole-file retirement candidates: **0 files / 0 lines**; assigned shared spans: **0 lines in 0 files**. These are unique allocations from the [ledger](README.md#footprint-and-size-targets), not a guaranteed net diff. Required replacements/callers, moved code and new retained behavior are accounted there. Data-only changes do not count as native code savings.

## Retirement participation

No independent system retirement is approved in this owner. Follow the shared last-consumer procedure when a delegated system removes local fields/adapters: delete newly orphaned helpers, exports, source/deployment membership and derived state only after proving there is no retained consumer. Credit the system owner once; retain this module's selected functionality.

## Stage 0: freeze the actual responsibility and smaller target

Trace TextureCookRequestBuilder, source roots/cache resolution and material writing into runtime/shader layout. Separate embedded FBX extraction retirement from external DDS/material handling. Keep HDR/EXR input unrelated to display HDR removal.

Start at these current sources (entry/retirement seeds, not a blind delete list):

- [Tools/Cooking/MaterialCooker/Private/TextureCookRequestBuilder.cpp](../../../Tools/Cooking/MaterialCooker/Private/TextureCookRequestBuilder.cpp)
- [Tools/Cooking/MaterialCooker](../../../Tools/Cooking/MaterialCooker)

**Implementation prompt:**

```text
Prepare Stage 0 of Docs/Implementation/PortfolioReduction/16_MaterialCooker.md: freeze the actual responsibility and smaller target.
Use the Stage protocol in Docs/Implementation/PortfolioReduction/README.md. Read this module plan and its relevant guides and receipts, refresh actual callers and preserve concurrent work.

If policy denies an action, skip it without retrying or bypassing the denial. If a prerequisite or check is unavailable, leave only the dependent change or qualification open. Record the specific blocker and resume condition in the existing plan, then deliver the next independent item in scope from the stage queue during this session.

Apply this plan's cleanup stage to the affected code. Remove noncritical logs, diagnostics, throws, catches, error handling, checks, asserts and UI copy. Keep critical behavior at its owner and add no clutter. Follow the shared NVIDIA-backed protection rules. Add no diagnostics, logs, assertions or validation checks in Renderer or RHI.

Acceptance criteria
- Reference shape. Study glTF 2.0 specification in Docs/References.md#path-transport-and-materials and Epic module organization in Docs/References.md#code-style. Sketch source material and texture references flowing through one named conversion and request generation. Locate encoding with the writer and keep library inputs narrow.
- Low-complexity acceptance. The proposed call path reads as intent-named steps with explicit inputs and results. Give each function one purpose and group mechanics by capability or lifetime. Reject long mixed-level functions, god files and forwarding-only splits in the proposed design. Plan concrete types and named operations under Docs/CodeStyle.md#templates. Trace existing templates to the callers that still need them and identify ones the change can remove.
- Trace the actual source, producer/consumer and lifetime chain. Identify the affected APIs, state, targets and outputs. List what is retired, who still consumes retained pieces and what remains unresolved.
- Specify the smaller survivor contract and footprint budget. Identify the existing owner checks and error reporting to reuse.
- Fix the relevant success, failure and lifetime checks and any comparison bounds needed to judge the candidate. Preserve the recorded concurrency and lifetime contracts.

Failure modes to reject
- Historical MaterialCooker paths, footprint counts or old receipts are treated as current without tracing actual callers/build inputs.

Start the first ready production change in the same session once its callers, required inputs and invariants are understood. Keep only the plan details or evidence needed for decisions that still depend on them.

Once this stage's deliverables and required acceptance checks are complete, delete the entire stage section from the plan in the same change, including this prompt. Deletion marks completion. Remove its completed queue and closure entries, repair links and keep the remaining stage numbers. For partial delivery, keep only the unmet work and checks.
```

## Stage 1: Narrow retained material/request flow after input cuts

Decisions: MA-01.

**Implementation prompt:**

```text
Implement Stage 1 of Docs/Implementation/PortfolioReduction/16_MaterialCooker.md: Narrow retained material/request flow after input cuts.
Use the Stage protocol in Docs/Implementation/PortfolioReduction/README.md. Read this module plan and its relevant guides and receipts, refresh actual callers and preserve concurrent work.

If policy denies an action, skip it without retrying or bypassing the denial. If a prerequisite or check is unavailable, leave only the dependent change or qualification open. Record the specific blocker and resume condition in the existing plan, then deliver the next independent item in scope from the stage queue during this session.

Required delivery:
With SourceImporters and SceneCooker, remove unconsumed embedded-cache/morph/composition adapters and duplicate material/request keys. Keep one source-qualified texture identity and every retained semantic channel; do not duplicate a material/texture per mesh instance or add another request schema. Retain the existing library boundary.

Implementation rules
- Follow the surviving-design and retirement closure in this plan through real producers, consumers, build and active outputs. Preserve retained behavior, concurrency, lifetimes and external ABI. Retire replaced internal paths with their consumers.
- Apply this plan's cleanup stage to the affected code. Remove noncritical logs, diagnostics, throws, catches, error handling, checks, asserts and UI copy. Keep critical behavior at its owner and add no clutter. Follow the shared NVIDIA-backed protection rules. Add no diagnostics, logs, assertions or validation checks in Renderer or RHI.

Acceptance criteria
- Reference shape. Study glTF 2.0 specification in Docs/References.md#path-transport-and-materials and DirectXTex image API in Docs/References.md#integration-precedents. Map explicit source material channels to one cooked record and a separate typed texture request. Keep identity independent of mesh instance, with no second descriptor or combined parser/codec/writer.
- Low-complexity acceptance. Read the affected call path at the owning boundary. Intent names and explicit inputs and results show orchestration as ordered steps. Each function has one responsibility and each file groups one cohesive capability or lifetime. Split long mixed-level functions and god files by responsibility. Remove forwarding-only splits and duplicated state. Apply Docs/CodeStyle.md#templates. Avoid new Sparkle-owned templates and replace avoidable existing ones in the affected path with concrete types and named operations.
- Bistro DDS, glTF PNG/JPEG, default EXR, normal maps and material variants retain valid mappings. Color space, alpha, UV transform/address/occlusion behavior are checked against the retained renderer; existing unresolved parity remains open. Parallel callers do not race request deduplication. No whole-library deletion saving is booked.

Failure modes to reject
- Removing embedded-source plumbing breaks external Bistro DDS or glTF texture/channel references.
- A replacement duplicates material/texture data per instance, races deduplication or loses color/UV/alpha/subsurface semantics.

Run focused checks through the changed owners and real retained callers using the shared protocol. Record the observed results, source and input identity, net footprint including added and moved code, and unmet acceptance.

Once this stage's deliverables and required acceptance checks are complete, delete the entire stage section from the plan in the same change, including this prompt. Deletion marks completion. Remove its completed queue and closure entries, repair links and keep the remaining stage numbers. For partial delivery, keep only the unmet work and checks.
```

## Cleanup stage

**Implementation prompt:**

```text
Implement the cleanup stage in Docs/Implementation/PortfolioReduction/16_MaterialCooker.md. Review Tools/Cooking/MaterialCooker across the whole owner and its real callers. Ship ready deletions in the current session.

Follow the shared cleanup rules in Docs/Implementation/PortfolioReduction/README.md. Remove noncritical diagnostics, logs, throws, catches, error handling, checks, asserts and unnecessary UI copy, including exclusive support code. Preserve critical failures and protected graphics evidence. Add no diagnostics, logs, assertions or validation checks in Renderer or RHI.

Start with material mapping, texture requests and the writer. Remove optional material reports, duplicated input validation and report-only adapters. Keep material and texture identity, input bounds, typed color/channel/mip contracts and an actionable failure through the existing caller.

Exercise the affected material and texture-request path and an invalid input. Check that retained material semantics and valid generated requests survive.

Skip any policy-denied action. If evidence or a prerequisite is unavailable, defer only the affected removal and deliver the next independent cut. Run the focused checks through existing tools, record the net removal.

Acceptance criteria
- Reference shape. Study glTF 2.0 specification in Docs/References.md#path-transport-and-materials and NVIDIA engineering standards in Docs/References.md#code-style. Delete unused material reporting and repeat checks once the typed material and request are admitted. Keep mapping, request creation and writing with their actual owners and preserve one useful failure.
- Low-complexity acceptance. Read the affected call path at the owning boundary. Intent names and explicit inputs and results show orchestration as ordered steps. Each function has one responsibility and each file groups one cohesive capability or lifetime. Split long mixed-level functions and god files by responsibility. Remove forwarding-only splits and duplicated state. Review existing Sparkle-owned templates across the module and replace avoidable ones with concrete types and named operations. Keep only the narrow generic boundary justified by its actual callers.

Once this stage's deliverables and required acceptance checks are complete, delete the entire stage section from the plan in the same change, including this prompt. Deletion marks completion. Remove its completed queue and closure entries, repair links and keep the remaining stage numbers. For partial delivery, keep only the unmet work and checks.
```

## Ownership handover

Before closing the last stage, read the surviving implementation with its callers and explain its data flow, invariants, threading, failures and destruction in plain source-oriented terms. Remove newly unused state/types/files/build membership, temporary validation code and duplicated comments/docs. Keep evidence outside active plans and current architecture guidance with its proper owner. The shared completion gate applies even to an all-retained module; do not invent deletions to satisfy a line quota.

Take the next ready implementation prompt. Prune verified actions and continue independent work while any checks stay open.
