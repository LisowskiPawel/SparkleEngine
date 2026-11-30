# Showcase content and conversion scripts: staged reduction plan

[Execution order and shared delivery rules](README.md) | [Closed scope record](../PortfolioScopeDecisions.md) | [Engineering](../../Engineering.md)

Status: Stages 2?3 remain. The [shared stage protocol](README.md#stage-protocol) applies.

**Execution order: 04 of 21.** Run Stage 2 within SceneCooker Stage 2 and Stage 3 in Wave 5. Follow the [stage queue](README.md#suggested-execution-order).

## Outcome and ownership

Keep ten deliberate portfolio scenes and reproducible preparation, with only the Knight Modern Sponza variant and no general runtime content composition.

**Retain:** Empty, CornellBox, classic Sponza, BistroExterior, BistroInteriorWine, ModernSponzaKnight, CesiumMan, LPSHead, DamagedHelmet and ABeautifulGame; Cornell/LPS conversions and required attribution. Retain base/Curtains/Knight source dependencies.

**Target flow:** Pinned source/rights and fixed conversion/preparation -> explicit level scene reference -> cooked bundle -> Launcher scene selection -> Editor/Game and bounded regression examples.

Dominant execution owner for: PR-01, PR-02, PR-03, PR-04, PR-05, PR-07, PR-08, PR-11, PR-12, PR-15, PR-16. Cross-module deletion/refactoring is authorized for this owner's complete system; keep touched module dependency/lifetime rules.

## Adapt the surviving design

- **Ten explicit scene entries:** each nonempty level declares one prepared scene. The selected maps retain their source and rights dependencies. The Knight source recipe is maintained in the project catalog.
- **Preparation is concrete:** keep Cornell/LPS conversion and the fixed Knight source recipe with checked units/identity. Source dependencies may be plural even though the runtime product is one scene. Do not replace retired composition with a generic converter framework, or require reviewers to acquire/cook content.

**Structural acceptance:** reproduce all selected scene references from the narrowed catalog and launch prepared Editor/Game maps; confirm Knight animation and required source attribution. Check active products/previews for retired entries. Removing Base/Curtains data still needed by Knight or booking raw-asset bytes as authored-code reduction fails.

**References used in the stages.** [Scene sources](../../References.md#scene-sources), [Integration precedents](../../References.md#integration-precedents), [Build and automation examples](../../References.md#pipeline-automation), [Documentation examples](../../References.md#documentation-examples). Each prompt identifies the counterpart and the local source shape to accept.

Apply the [shared before/after design gate](README.md#reshape-the-surviving-design) within the existing owning stages; these requirements do not authorize additional feature cuts.

## Footprint and reduction obligation

Containing module baseline: **15 files / 762 physical code/script lines**. No assigned whole-file or shared-span source retirement remains. Budget the fixed preparation and all changed callers in the SceneCooker stage 2 vertical change; count moved/replacement code and report asset bytes separately from native code savings.

## Stage 2: Reproduce one prepared Knight product and explicit scene paths

The structural migration is implemented. Base, Curtains and the acquired Knight geometry cook into one product. The controlled cook preserves the constituent records and identities and emits nine manifests for ten selected levels. Knight and the CesiumMan control ran through the prepared scene path in Editor and Game on both APIs. The scoped results and shared open qualification are recorded in the [Stage 2 evidence](../../../build/validation/portfolio-reduction/showcase-stage-2/REPORT.md#current-sceneasset-candidate) and the [SceneCooker plan](14_SceneCooker.md#stage-2-deliver-one-prepared-knight-scene-and-remove-runtime-multi-asset-composition).

PR-08 Knight motion remains a separate content qualification below. Knight's release eligibility stays false.

**Reference and shape acceptance.** Study [Intel Sponza and the scene source records](../../References.md#scene-sources) and [Donut dependency composition and NVRHI build](../../References.md#integration-precedents). Trace explicit Base, Curtains and Knight source inputs to the one prepared product. Source declarations own selection, cooker operations own merging, and runtime levels name only the prepared scene. Verify the boundary through the linked SceneCooker stage if the candidate changes. Delete this stage section when the linked qualification closes its remaining required checks.

## Deferred Knight motion qualification

PR-08 retains the animated Knight requirement. The skin/bind recovery produced skinned meshes with zero clips. The animation-only FBX maps to 37 of 67 weighted drivers, and the retarget missed the rotation bound by 1.12 degrees. The USD and Alembic are geometry references. The tested geometry reconstruction missed the positional bound by 1.146 mm. The matched Maya skin clusters use dual-quaternion skinning.

Resume when an offline method or source provides complete deformation-joint tracks and binding for this take. Use the existing files and freeze their hashes. Check bind pose, duration, sampled positions/rotations, props, skinning and RT geometry on both APIs against the acquired references. Keep the current acceptance bounds. Use the single prepared-scene path and qualify Knight's release status only after this work passes. Keep current importer and skinning support while the required inputs and equivalence remain unverified.

**Reference and shape acceptance.** Study the Intel source record in [Scene sources](../../References.md#scene-sources) and Ozz offline preparation and sampling in [Integration precedents](../../References.md#integration-precedents). When complete inputs are available, keep source matching and any offline conversion separate from the existing runtime sampling path. Accept only the existing motion and binding bounds.

## Stage 3: Close selected-scene walkthrough and acquisition boundaries

Decisions: PR-01, PR-02, PR-03, PR-04, PR-05, PR-11, PR-12, PR-15, PR-16.

**Implementation prompt:**

```text
Implement Stage 3 of Docs/Implementation/PortfolioReduction/04_Showcase.md: Close selected-scene walkthrough and acquisition boundaries.
Use the Stage protocol in Docs/Implementation/PortfolioReduction/README.md. Read this module plan and its relevant guides and receipts, refresh actual callers and preserve concurrent work.

If policy denies an action, skip it without retrying or bypassing the denial. If a prerequisite or check is unavailable, leave only the dependent change or qualification open. Record the specific blocker and resume condition in the existing plan, then deliver the next independent item in scope from the stage queue during this session.

Required delivery:
Remove unused script/catalog helpers exposed by the smaller set; retain the existing CornellBox/LPSHead reproducibility routes and source-authored camera/light/tangent semantics. Set intentional defaults and explain each selected scene purpose, controls and limits without adding new demos or features.

Implementation rules
- Follow the surviving-design and retirement closure in this plan through real producers, consumers, build and active outputs. Preserve retained behavior, concurrency, lifetimes and external ABI. Retire replaced internal paths with their consumers.
- Apply this plan's cleanup stage to the affected code. Remove noncritical logs, diagnostics, throws, catches, error handling, checks, asserts and UI copy. Keep critical behavior at its owner and add no clutter. Follow the shared NVIDIA-backed protection rules. Add no diagnostics, logs, assertions or validation checks in Renderer or RHI.

Acceptance criteria
- Reference shape. Study Intel Sponza and the scene source records in Docs/References.md#scene-sources and RTXPT scene runner in Docs/References.md#pipeline-automation. Read the selected catalog and each conversion entry point as named inputs, preparation and outputs. Conversion helpers own format mechanics and the walkthrough exercises existing scenes directly without auxiliary orchestration or duplicate catalog text.
- Low-complexity acceptance. Read the affected call path at the owning boundary. Intent names and explicit inputs and results show orchestration as ordered steps. Each function has one responsibility and each file groups one cohesive capability or lifetime. Split long mixed-level functions and god files by responsibility. Remove forwarding-only splits and duplicated state. Apply Docs/CodeStyle.md#templates. Avoid new Sparkle-owned templates and replace avoidable existing ones in the affected path with concrete types and named operations.
- All promised map/product/API combinations load from prepared output and source preparation remains reproducible for the maintainer. Rights/notice review is explicit and public export restrictions remain until resolved. Existing runtime/image defects are tracked separately from source-route success.

Failure modes to reject
- A selected source/converter/default is removed merely to reduce bytes.
- A map runs only with raw source/cook tools, or source-route success is misreported as image/redistribution qualification.

Run focused checks through the changed owners and real retained callers using the shared protocol. Record the observed results, source and input identity, net footprint including added and moved code, and unmet acceptance.

Once this stage's deliverables and required acceptance checks are complete, delete the entire stage section from the plan in the same change, including this prompt. Deletion marks completion. Remove its completed queue and closure entries, repair links and keep the remaining stage numbers. For partial delivery, keep only the unmet work and checks.
```

## Cleanup stage

**Implementation prompt:**

```text
Implement the cleanup stage in Docs/Implementation/PortfolioReduction/04_Showcase.md. Review Projects/Showcase across the whole owner and its real callers. Ship ready deletions in the current session.

Follow the shared cleanup rules in Docs/Implementation/PortfolioReduction/README.md. Remove noncritical diagnostics, logs, throws, catches, error handling, checks, asserts and unnecessary UI copy, including exclusive support code. Preserve critical failures and protected graphics evidence. Add no diagnostics, logs, assertions or validation checks in Renderer or RHI.

Start with the scene catalog, selected scene descriptions and preparation/conversion scripts. Cut repetitive scene text, unused hidden metadata, success banners and exception wrappers that only repeat a tool failure. Keep the scene identity, download or preparation action the user needs, deterministic output, required attribution and release eligibility.

Run an affected preparation path or catalog consumer with existing inputs. Confirm that selection and acquisition still work and that a missing constituent is reported once.

Skip any policy-denied action. If evidence or a prerequisite is unavailable, defer only the affected removal and deliver the next independent cut. Run the focused checks through existing tools, record the net removal.

Acceptance criteria
- Reference shape. Study RTXPT scene runner in Docs/References.md#pipeline-automation and RTXPT, NVRHI and SHaRC documentation examples in Docs/References.md#documentation-examples. Keep catalog labels and reacquisition actions with selected content. Scripts name the intended conversion and call the existing format owners. Remove report-only plumbing and keep required notices and useful failure context.
- Low-complexity acceptance. Read the affected call path at the owning boundary. Intent names and explicit inputs and results show orchestration as ordered steps. Each function has one responsibility and each file groups one cohesive capability or lifetime. Split long mixed-level functions and god files by responsibility. Remove forwarding-only splits and duplicated state. Review existing Sparkle-owned templates across the module and replace avoidable ones with concrete types and named operations. Keep only the narrow generic boundary justified by its actual callers.

Once this stage's deliverables and required acceptance checks are complete, delete the entire stage section from the plan in the same change, including this prompt. Deletion marks completion. Remove its completed queue and closure entries, repair links and keep the remaining stage numbers. For partial delivery, keep only the unmet work and checks.
```

## Ownership handover

Before closing the last stage, read the surviving implementation with its callers and explain its data flow, invariants, threading, failures and destruction in plain source-oriented terms. Remove newly unused state/types/files/build membership, temporary validation code and duplicated comments/docs. Keep evidence outside active plans and current architecture guidance with its proper owner. The shared completion gate applies even to an all-retained module; do not invent deletions to satisfy a line quota.

Take the next ready implementation prompt. Prune verified actions and continue independent work while any checks stay open.
