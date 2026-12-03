# Core: staged reduction plan

[Execution order and shared delivery rules](README.md) | [Closed scope record](../PortfolioScopeDecisions.md) | [Engineering](../../Engineering.md)

Remaining work covers the final Core caller checks. Use the [shared stage protocol](README.md#stage-protocol).

**Execution order: 11 of 21.** Resume Stage 3 in Wave 7 after Application and final DLL consumers. Use the [stage queue](README.md#suggested-execution-order) for ready work. Dominant owners can change this module earlier as part of an owned change.

[Design and baseline record](../../../build/validation/portfolio-reduction/core-stage-0/20261128-de3d090/README.md)

## Outcome and ownership

Keep neutral mechanisms and make product layout authority small and explicit.

**Retain:** CVar execution, category logging, events/subscriptions, child-process supervision, path containment/publication, UTF-8/JSON/hash mechanisms and their concurrency/lifetime contracts.

**Target flow:** Hosts admit one layout and initialize its content paths once. Domain consumers use the resulting paths and Core filesystem mechanisms.

Dominant execution owner for: CO-01, CO-02, CO-03, CO-04, CO-05, CO-06. Cross-module deletion/refactoring is authorized for this owner's complete system; keep touched module dependency/lifetime rules.

## Adapt the surviving design

- **Content path ownership:** Core resolves the fixed Showcase layout and holds immutable process paths. Hosts supply explicit overrides at startup. Keep containment, file publication, and process supervision independent of the Showcase layout.
- **Narrow actual mechanisms:** reshape callers around explicit inputs and results and existing retained library facilities. Keep logging/CVar/event/process ownership and concurrency boundaries cohesive; remove a wrapper or duplicate store only when the full caller chain no longer needs its invariant. No broad rewrite of retained foundation contracts is authorized by this stage.

**Structural acceptance:** trace real DLL callers through the public contracts and private implementations. Verify containment, publication, and process lifetime independently of the fixed content layout.

**References used in the stages.** [Code organization examples](../../References.md#code-style), [Integration precedents](../../References.md#integration-precedents). Each prompt identifies the counterpart and the local source shape to accept.

Apply the [shared before/after design gate](README.md#reshape-the-surviving-design) within the existing owning stages; these requirements do not authorize additional feature cuts.

## Footprint and reduction obligation

The [frozen baseline](README.md#footprint-and-size-targets) counted **127 files / 7,278 physical code/script lines**.

## Stage 3: Close neutral contract and DLL caller checks

Decisions: CO-01, CO-02, CO-03, CO-04.

**Implementation prompt:**

```text
Implement Stage 3 of Docs/Implementation/PortfolioReduction/11_Core.md: Close neutral contract and DLL caller checks.

Apply the shared Stage protocol in Docs/Implementation/PortfolioReduction/README.md#stage-protocol.

Required delivery:
Apply Editor console-completion and Launcher history/incident removals only through their owning stages. Remove genuinely unconsumed helpers and keep readable neutral contracts; preserve process cancellation/settlement, file publication guards and category logger behavior across DLL boundaries.

Acceptance criteria
- Reference shape. Study Epic module organization in Docs/References.md#code-style. Keep the public value or operation needed by each real DLL caller and the implementation under its invariant owner. Trace process and publication failure behavior without spanning unrelated mechanisms in one file.
- Exercise a real DLL consumer, UTF-8/error paths and child failure/cancellation/output draining. Failed cooker publication preserves accepted files. No duplicate roots/event/log/process infrastructure survives under new names.

Failure modes to reject
- A real DLL consumer loses exports, logger state or process completion/error behavior.
- Readers release publication guards too early, or cancellation frees process/worker arguments before settlement.
```

## Cleanup stage

**Implementation prompt:**

```text
Implement the cleanup stage in Docs/Implementation/PortfolioReduction/11_Core.md. Review Engine/Core across the whole owner and its real callers. Ship ready deletions in the current session.

Apply the shared Stage protocol in Docs/Implementation/PortfolioReduction/README.md#stage-protocol.

Start with logger bootstrap and sinks, process/output ownership, paths, files and public error helpers. Remove dead log categories and formatters, duplicate path/input checks and catch-and-rethrow wrappers. Keep the shared sink and result mechanisms needed by retained consumers, real native failure context, containment, cancellation and atomic publication.

Run the affected Core owner through an actual consumer. Confirm the changed failure and lifetime or publication behavior, including a DLL consumer when the changed interface requires one.

Acceptance criteria
- Reference shape. Study NVIDIA engineering standards and Epic module organization in Docs/References.md#code-style. Route errors through the process/file/path owner and retain sink ownership. Cut dead categories or redundant wrappers while keeping synchronization, lifetime and error ownership clear from narrow signatures.
- Start with numeric parsing, JSON admission and binary I/O helpers. Trace real instantiations and preserve event lifetime and checked I/O while narrowing the generic surface.
```

## Ownership handover

Before closing the last stage, read the surviving implementation with its callers and explain its data flow, invariants, threading, failures and destruction in plain source-oriented terms. Remove newly unused state/types/files/build membership, temporary validation code and duplicated comments/docs. Keep evidence outside active plans and current architecture guidance with its proper owner. The shared completion gate applies even to an all-retained module; do not invent deletions to satisfy a line quota.

Take the next ready implementation prompt. Prune verified actions and continue independent work while any checks stay open.
