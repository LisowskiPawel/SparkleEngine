# MeshCooker: staged reduction plan

[Execution order and shared delivery rules](README.md) | [Closed scope record](../PortfolioScopeDecisions.md) | [Engineering](../../Engineering.md)

Status: active. Follow the [shared stage protocol](README.md#stage-protocol).

**Execution order: 15 of 21 (first focused visit).** Start: Stage 1 in Wave 5 after SourceImporters stage 3. Resume / dependency: No independent return visit; participate earlier in complete-system cuts when needed. Use the [stage queue](README.md#suggested-execution-order) for ready work. Dominant owners can change this module earlier as part of an owned change.

[Design and baseline record](../../../build/validation/portfolio-reduction/meshcooker-stage0-20261128/README.md)

## Outcome and ownership

Keep a small checked mesh-writing library; consume removal of obsolete payloads without pretending that merging the library removes mesh preparation.

**Retain:** Distinct cohesive library, geometry/index validation, skeletal data and tangent frames, stable resource reuse and parallel caller preparation.

**Target flow:** Checked imported geometry -> narrow mesh record writer -> cooked resource -> level-owned runtime mesh -> Renderer/RHI.

Dominant execution owner for: MC-01. Cross-module deletion/refactoring is authorized for this owner's complete system; keep touched module dependency/lifetime rules.

## Adapt the surviving design

- **Retained mesh product:** after scene-composition retirement, narrow mesh input/output fields, validation, writer arguments and caller adapters to the retained geometry, skeletal weights/joints and tangent frame. Remove only exclusive composition metadata and remapping; regenerate the owned cooked contract with all consumers updated.
- **Keep a cohesive boundary:** use the existing mesh library for checked geometry writing and reuse shared resources within the prepared level. Avoid alternate mesh records, per-instance copies or a new serializer/geometry framework. Parallel callers must retain stable source bytes and independent outputs.

**Structural acceptance:** verify indexed geometry, animated Knight/Cesium skinning, tangent/material association and repeated authored instances through cooking and both render backends. Show a smaller field/caller contract where changed. Loss of skeletal/previous-frame geometry or apparent savings achieved by moving duplicate records elsewhere fails.

**References used in the stages.** [glTF and material references](../../References.md#path-transport-and-materials), [Code organization examples](../../References.md#code-style). Each prompt identifies the counterpart and the local source shape to accept.

Apply the [shared before/after design gate](README.md#reshape-the-surviving-design) within the existing owning stages; these requirements do not authorize additional feature cuts.

## Footprint and reduction obligation

Containing module baseline: **7 files / 377 physical code/script lines**. Assigned cross-module whole-file retirement candidates: **0 files / 0 lines**; assigned shared spans: **0 lines in 0 files**. These are unique allocations from the [ledger](README.md#footprint-and-size-targets), not a guaranteed net diff. Required replacements/callers, moved code and new retained behavior are accounted there. Data-only changes do not count as native code savings.

## Retirement participation

No independent system retirement is approved in this owner. Follow the shared last-consumer procedure when a delegated system removes local fields/adapters: delete newly orphaned helpers, exports, source/deployment membership and derived state only after proving there is no retained consumer. Credit the system owner once; retain this module's selected functionality.

## Stage 1: Reconcile retained mesh contract with vertical removals

Decisions: MC-01.

**Implementation prompt:**

```text
Implement Stage 1 of Docs/Implementation/PortfolioReduction/15_MeshCooker.md: Reconcile retained mesh contract with vertical removals.

Apply the shared Stage protocol in Docs/Implementation/PortfolioReduction/README.md#stage-protocol.

Required delivery:
Participate in the SceneCooker single-product and animation stages. Remove exclusive duplicate record fields and adapters when that owner migrates all readers. Keep direct checked writing, required skin/previous-frame inputs and resource sharing. Collapse forwarding copies only where it removes an actual representation; do not merge the selected library for cosmetic file savings.

Acceptance criteria
- Reference shape. Study glTF 2.0 specification in Docs/References.md#path-transport-and-materials. Follow explicit primitive topology, attributes and skin records to one checked mesh writer. Keep source conversion separate from cooked layout mechanics. Avoid merging independent cooker files.
- Static and skinned retained meshes preserve indices, tangent frames, joint weights and resource identity. Invalid input leaves accepted products unchanged. Multiple independent meshes still prepare in parallel. No independent net saving is promised; any deleted mesh payload is credited once to its system owner.

Failure modes to reject
- A cleanup removes skinning weights or tangents, or changes the checked runtime mesh layout without updating all readers.
- A library merge/wrapper move is counted as a reduction, or independent mesh preparation becomes serial.
```

## Cleanup stage

**Implementation prompt:**

```text
Implement the cleanup stage in Docs/Implementation/PortfolioReduction/15_MeshCooker.md. Review Tools/Cooking/MeshCooker across the whole owner and its real callers. Ship ready deletions in the current session.

Apply the shared Stage protocol in Docs/Implementation/PortfolioReduction/README.md#stage-protocol.

Start with mesh conversion, checked layout and the writer. Remove operation chatter, repeated validation of already admitted geometry and log/exception translation used only for presentation. Keep index, range and layout checks at their owner, tangent and skinning invariants, and one result when mesh preparation or writing fails.

Cook an affected mesh through the caller and use a local mesh fixture to check rejection of malformed data or data outside the cooked format limits. Check that the retained mesh can still be decoded.

Acceptance criteria
- Reference shape. Study glTF 2.0 specification in Docs/References.md#path-transport-and-materials and NVIDIA engineering standards in Docs/References.md#code-style. Remove redundant geometry logs and rechecks after admission. The writer owns representation bounds and failure, while input conversion and skin/tangent semantics retain their own cohesive operations.
```

## Ownership handover

Before closing the last stage, read the surviving implementation with its callers and explain its data flow, invariants, threading, failures and destruction in plain source-oriented terms. Remove newly unused state/types/files/build membership, temporary validation code and duplicated comments/docs. Keep evidence outside active plans and current architecture guidance with its proper owner. The shared completion gate applies even to an all-retained module; do not invent deletions to satisfy a line quota.

Take the next ready implementation prompt. Prune verified actions and continue independent work while any checks stay open.
