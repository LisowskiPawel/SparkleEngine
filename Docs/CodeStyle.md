# Code style

[Goals](Goals.md) | [Developer guide](Engineering.md)

These conventions apply to every project file: C++, shaders, CMake and scripts. The rules on responsibility, orchestration, state, naming, comments and footprint are language-independent; the syntax rules are stated for C++ and apply to shaders where the construct exists. [.clang-format](../.clang-format), [.clang-tidy](../.clang-tidy) and
module CMake define the mechanical settings. [CodeStyle.ps1](../Tools/Support/CodeStyle/CodeStyle.ps1) runs the
formatter; naming, decision complexity, braces and logical paragraphs are reviewed with the code.

Run the local check from the repository root with
`powershell.exe -NoProfile -File Tools\Support\CodeStyle\CodeStyle.ps1 -Mode Check`. For a Rider external tool, set the
program to `powershell.exe`, the arguments to
`-NoProfile -File "$ProjectFileDir$\Tools\Support\CodeStyle\CodeStyle.ps1" -Mode Check`, and the working directory to
`$ProjectFileDir$` in the suite project. Use `-Mode Format` to apply the formatter or `-Path` to select a
repository-relative file.

## Formatting and paragraphs

Use clang-format **22.1.3**, C++20, Allman braces, tabs at width four, a 200-column limit and left-bound pointers/references. Control flow uses braces and multiline bodies. Wrapped lists use one item per line.

Preserve authored include and `using` order. Do not align consecutive declarations/assignments/comments by padding. C++ comments receive indentation only; shader comments are not reflowed.

Use one blank line between logical paragraphs, none within a cohesive group and no stacked blank lines.

| Context | Spacing |
| --- | --- |
| Function/type definitions | One blank line between definition blocks |
| Wrapped call, assignment, return or aggregate | A separate paragraph; keep continuation lines together |
| Workflow phases | Separate a change of purpose; keep preparation with its immediate use |
| Guards | Group related entry checks; separate normal work and independent recovery/terminal work |
| Declarations/record fields | Group one operation's inputs or one record's fields; declare near use |
| Header APIs | Separate types, lifecycle, API groups and data; no blank immediately after an access label |
| Includes/comments | Keep authored include groups; attach explanations to their operation |
| Blocks/lists | No interior padding or arbitrary gaps inside one expression |

Order declarations and calls by data flow: a value is declared where it is first needed, and unrelated statements are not interleaved. A blank line separates each unrelated step, such as a guard from the work it protects or the creation of a value from an independent call.

Keep `else`, `catch` and trailing `do/while` attached. Enclosing braces supply a wrapped statement's outer boundary. A wrapped record field still follows the wrapped-statement rule. Use the same spacing in shaders; review logical grouping after formatting.

## Expressions and decisions

Keep readable statements and signatures on one line when they fit. For a wrapped call initializer, keep the declaration, `=` and call head through `(` together, then put each argument on its own line:

```cpp
const auto captureRequest = BuildCaptureRequest(
	provider,
	viewportIdentity,
	presentationGeneration,
	outputDirectory);
```

Shorten or name an expression if its head alone exceeds 200 columns. Prepare meaningful inputs/results before consuming calls; a `return` names a value or a short expression, not a multi-line computation. Simple member access, inexpensive `data()/size()`, casts and `std::move` may remain inline when clear.

Prefer one meaningfully named `const bool` per independent check in a compound condition. Compose those booleans in the final `if`, such as `if (bHasPendingSave && bCanWrite)`. Name an intermediate decision when the composition needs more than two terms. A simple single predicate, handle check or scalar comparison can stay in the `if`.

**A boolean initializer/assignment has at most two atomic checks**, including nested groups. Name intermediate facts with small `const bool` expressions and remove redundant gates. A predicate call counts as one check; a variadic fold is one typed producer.

Preserve evaluation order, pointer and bounds guards, short-circuiting and temporary lifetime. Keep a dependent check guarded in its initializer or run it inside the branch that makes it safe. A condition containing a call still requires named local results if it spans lines or exceeds 120 characters after whitespace normalization. This includes accessors, constructors and macro-shaped calls. The general line limit remains 200.

Separate substantial I/O, decoding, allocation, setup, submission and UI work into named steps. Keep simple access/casts/ternaries readable rather than fragmenting them. Apply these rules in changed code without unrelated whitespace churn.

Use typed settings as supplied. State their units and supported ranges at the control. Avoid silent clamping, replacement defaults and repeated checks for ordinary user values. Keep validation that protects parsing, capacities, native calls, publication or lifetime. Report actionable failures once at their owner and keep routine success paths quiet.

## C++ structure

Use `nullptr`, scoped enums, explicit constructors, domain values and designated initialization where clear. Use `final` for concrete classes and `noexcept` only for a real no-throw contract. Prefer direct typed code over unnecessary macros, reflection, type erasure or metaprogramming. Use a domain enum/value instead of boolean mode combinations. A flag is a `bool`; an integer flag exists only in a byte layout shared with a shader or a file and is converted at that boundary. Classes/structs have at most one direct base.

Use `auto` when the type is stated or evident on the same line (a cast, `std::make_unique`, an iterator, a lambda, a structured binding) or cannot be spelled. Spell the type when the reader would otherwise have to open another file to learn what a call returns.

Do not discard a value with a `(void)` cast. Use the result, mark a conditionally unused parameter `[[maybe_unused]]`, or remove the parameter.

Use a short local lambda when clearer; name substantial validation, conversion or control flow. Prefer direct value bindings; keep cohesive initialization with its owner instead of adding factory/getter pairs or forwarding functions.

### Function responsibility and orchestration

Each function owns one cohesive responsibility or invariant, expressed by an intent-based name. Its operations belong at one useful level of abstraction. A workflow function shows the ordered domain steps and their explicit inputs/results; substantial I/O, decoding, algorithms, native calls and UI mechanics belong to cohesive operations with their actual owner. Do not mix workflow selection with the detailed implementation of each step in a large function.

A file follows the same rule as a function. A file that orchestrates contains orchestration; a mechanism it needs lives in its own file beside its owner. An entry point (`main`, a product's run function, a frame function) reads as the ordered product steps in domain words and holds no input collection, parsing, file writing or native calls. Place each call with the owner whose responsibility it is, at the level of the call chain where its inputs exist, instead of threading work through whichever function happened to run first.

A function body is always its own `{}` block. Write `try`/`catch` inside that block; function-try-blocks are not used.

Keep parameter lists minimal. When several arguments always travel together from one owner, pass the owner. Remove a parameter that every caller supplies with the same value.

Extract by responsibility and shared lifetime, not by arbitrary line count. Keep small related work together; do not replace a large function with numbered fragments, forwarding-only helpers, one-method classes or generic context/service bags. Inspect callers and neighboring implementations to remove duplicate policy, derived state and representations with the refactor.

Finish each change by removing what it made redundant: duplicated state, forwarding wrappers, unused parameters, stale comments and files with nothing left to own. The delivered change is the smallest footprint that expresses the design.

Every file, type, function, member, parameter, constant and line earns its place. Review from the assumption that it is unnecessary or wrongly shaped: name the observable behaviour of the retained product that would break without it, and compare at least one other shape (inline at its single caller, merged with its only collaborator, a library facility, the shape a reference repository uses) before keeping it. Code kept for a hypothetical future is removed.

Review every changed function manually for purpose, abstraction level, ownership, naming, data flow and failure behavior before running mechanical checks. Formatting success does not establish single responsibility or correct separation of orchestration and mechanisms.

### Generalization and content

Own a mechanism once for consumers that share its invariants, validation and lifetime. Use concrete domain types and
direct calls. Pass the properties the operation actually needs, such as format, color space, extent, buffer usage,
capacity or required device features. Keep the caller's role with the caller. A texture selected for sky lighting uses
the same cooking and residency mechanisms as another compatible texture.

Put authored values and selections in the existing content or settings owner. Derive counts from the admitted collection
and name actual algorithm, capacity, platform or ABI limits beside their owner. Avoid special cases keyed by individual
assets, scene names, passes or current callers in shared mechanisms. Prefer one existing typed descriptor or checked
mapping over repeated flags, hardcoded cases or duplicated policy. Keep small closed domains explicit.

Verify generalization through real consumers. Adding another compatible asset, property value or usage should normally
change its declaration or composition only. If a new value needs a different invariant, validation rule or lifetime,
give that behavior an explicit owner. Use concrete implementations and existing contracts to grow the system without a
speculative extension framework.

### Templates

Use concrete domain types, named operations and ordinary overloads. New Sparkle code uses direct calls and concrete
implementations. Do not introduce project-owned template dispatch, policy types, generic storage or other templated
abstractions. Use standard-library and dependency templates through their supported APIs.

When refactoring an existing owner, replace its templates with concrete code wherever the same contract can be expressed
once and kept readable. Keep an existing compile-time boundary only while a concrete replacement would lose a required
type or layout guarantee, break an external contract or duplicate a substantial invariant. Name the affected caller and
invariant in the review. Put ordinary mechanics in the owning source file.

### Macros

A macro serves a build, export or preprocessor requirement, or declares a shader or shader-parameter block at its use site in the Unreal style (`IMPLEMENT_GLOBAL_SHADER`, the shader parameter struct macros). A project macro does not expand another project macro, and a macro does not hide control flow, ownership or a type hierarchy. Prefer a function, constant or type.

### System boundaries and state

A system lives in one folder with a thin `Public` surface and its implementation in `Private`; removing the system means deleting that folder and the calls into it. Adding one more asset kind, pass, setting or client declares it in its own folder and edits no shared list, so the structure holds as the engine grows. A system does one job. A class that collects unrelated services because several callers need them is split by owner, and its name states the one thing it owns.

Shared services expose only what is common. A general getter returns a high-level root, such as the per-user state root; each system names its own files, folders and settings beneath it in its own code. A record that lists every client's path, option or dependency couples those clients and is not used.

Every piece of state has one owner. Do not add a struct or members that copy values another owner already holds, such as console variables, a description or a neighbour's result; read the owner where the decision is made. A member belongs to the class whose responsibility it serves and is declared in dependency order, so construction and destruction order follow from the declaration.

Each third-party library has one owning system that creates and configures its objects. Clients receive that owner instead of constructing or validating the library object themselves.

A feature keeps what it declares in its own files: console variables in `<Feature>Settings`, the declaration and clearing of its graph resources and its history in `<Feature>Resources`, and each pass in one file. No file collects the variables, resources, shaders or passes of unrelated features; one orchestration file calls each feature in order.

Describe sibling kinds of object the same way: one `Desc` per kind that carries its own name and identity, not a description for one kind and a wrapping entry for another. One type represents a piece of data through loading and use; a second representation needs a different invariant, layout or lifetime.

A structural pattern (entry sequence, loop, registry, dispatcher, command queue, render graph, device interface) is adopted from a repository in [References](References.md) and keeps that repository's shape and vocabulary. An algorithm, formula or constant cites its paper, specification or reference implementation beside it. The repository implements and integrates established techniques and develops none of its own: prefer a paper or code published by NVIDIA, AMD or Epic Games, and read the source instead of recalling it. Code that cannot name its source is replaced by the established shape.

A system is separate from the clients that drive it. The system is the reusable mechanism and names none of its users; a client (a feature, a pass, a panel, a tool command) lives in its own file and does not re-implement part of the system. Structure repeated across clients becomes one operation of the system.

### Comments

Express routine intent with names, domain types, function boundaries and control flow. Omit comments that restate the
code, label obvious steps or compensate for unclear orchestration. Improve the code when an ordinary operation needs a
prose explanation.

Start each source, header, shader, CMake file and script with one sentence that names the file's responsibility. State the lasting intent: what the file owns and answers for, in domain words that tell a reader why they would open it. Do not describe the current implementation, such as the calls it makes, the members it holds, the steps it runs or the library it uses, because that sentence goes stale with the next change. It is the only routine comment a file needs; a file whose responsibility does not fit one sentence is split.

Reserve comments for critical constraints the code cannot fully express, such as a queue or thread lifetime, a required
API ordering, a host/shader ABI assumption, or units and numerical assumptions that affect correctness. Explain the
constraint beside the operation it governs. Preserve required license and attribution notices.

### Enums

Declare an explicit underlying type. Use `std::uint8_t` for bounded internal sets that fit. Wider storage needs a current flags, cooked, shader, native or serialized requirement; review callers/layouts and regenerate changed output. Do not rely on default `int` or hypothetical future values.

### Headers and namespaces

Headers contain declarations, trivial direct accessors and template definitions that require visibility at instantiation. Put constructors/destructors, algorithms, transforms, validation, orchestration, factories, non-template operators, nontrivial `constexpr` and policy-bearing convenience functions in the matching `.cpp`. Deleted special-member declarations stay. Do not define classes, structs or enum-like implementation records inside functions.

Anonymous namespaces are forbidden. Use an established domain namespace or the actual owner; do not substitute `Detail/Internal/Private/Local/Implementation/Helpers/Common/Misc`. Indent named namespaces and omit namespace-end comments.

A namespace groups several related declarations. Do not open one for a single function, constant or type, and do not open one only to forward-declare a type: include the owning header, or depend on the engine type that owns the object. A qualified name contains at most one `::`. Namespaces are not nested, and a nested class does not have out-of-line members; give that type its own name and file.

Match the filename to its primary type or operation. Independent state/lifetime/responsibility may justify a file pair; small records can stay with their sole owner. Folders express ownership, lifetime, capability or backend: a module's tree reads as its systems and, beneath them, their features. Backends of one interface mirror each other folder for folder and file for file wherever the concept exists in both, with the same function order, so that two implementations can be compared side by side and a further backend has a checklist to follow.

### Helper placement

Put neutral format, descriptor, resource and stage validity with the neutral contract. Keep native conversion, device queries and backend workarounds in the backend. Search sibling implementations before adding another predicate, switch, record or derived field.

Portable byte, hashing, UTF-8, JSON, identifier and path mechanisms extend Core. Product schemas and feature policy stay with their module. Avoid forwarding namespaces, helper bags and one-method collaborators. When fixing a shared rule, inspect siblings and remove replaced helpers/records/conversions together.

### One-field types

Use the value or existing owner directly when every caller immediately unwraps a record. A one-field type is justified by:

- A strong ID, handle, unit or index with meaningful validity, identity or ownership.
- RAII/PIMPL lifetime, move behavior or an incomplete-type boundary.
- A tagged command, variant or ECS type used by dispatch/schema.
- A required external, cooked, platform, reflection or CPU/shader ABI.
- A fixed mathematical object or generic storage preserving type, lifetime or type erasure.

Future fields, naming symmetry and member-access appearance are insufficient. Remove wrappers that no longer satisfy a real contract and update their callers.

## Naming and vocabulary

Types, functions, methods and enum values use `UpperCamelCase`; parameters/locals use `lowerCamelCase`; private members use `m_`. **All boolean variables, fields, constants and atomics use `bUpperCamelCase`**, preserving existing scope prefixes such as `m_bReady` and `s_bReady`. External serialized/native names remain exact.

Use the surrounding context without repeating an operation's entire name. Acronyms use `Rhi/Gpu/Io`; macros serve build/export/preprocessor requirements. Preserve standard technical acronyms in prose; apply the project casing convention in code.

Avoid vague `Manager/Helper/Util/Data/Info`, unsupported `ThreadSafe/LockFree/Async` claims and replacement `New/*2/Legacy` names. A name is understood without opening the implementation. Name a variable, member or parameter for its role at the use site, not for the module its type comes from, and name a type for the one thing it owns; a prefix such as `Rhi` marks only hardware-interface concepts. A pipeline-stage word such as `Cooked` names only that stage's own files and formats; the object a system loads and uses carries its domain name.

| Term | Meaning |
| --- | --- |
| Handle | Identity |
| Token | Completion or authority |
| Lease | Exclusive borrow |
| Scope | Lifetime and settlement |
| Context | Bounded call state |
| Lane | Scheduling policy |
| Graph / Execution / Desc | Reusable topology / one run / immutable description |
| Build or Compile | Create a plan/product |
| Record / Submit / Execute | Write commands / transfer work / perform work |
| Commit / Publish / Apply | Mutate authoritative state / expose immutable results / consume an accepted change |
| Extract / Retire | Derive a representation / delay reuse until completion |
| Find / Resolve | Search for an existing match / determine a canonical value; neither implies load/open/acquire |

Distinguish authored identity, source identity, runtime identity, contiguous storage indices and content hashes. Names must expose the difference.

Make physical units, coordinate spaces, temporal direction and CPU/shader vocabulary explicit and consistent. Storage slots are not identity. Rename producers and consumers together and verify the affected layouts and compilation targets.

## Coordinates and units

World coordinates are left-handed: +X right, +Y up, +Z forward. Use metres, seconds and radians. Degree-valued UI/source fields say `Degrees` and convert once. Positions, light ranges, animation translations and camera clip distances use the same units.

Positions multiply matrices as row vectors: `point * matrix`. Compose local transforms as scale * rotation * translation; a child's world transform is local * parent world. Normals use the inverse transpose.

Mathematical convention and byte layout are different contracts. Pack or transpose once at the shader/native boundary and check a nontrivial known transform. Importers normalize source axes/units once, including winding, tangent signs, camera/light directions, animation and bind transforms. Cooked/runtime data stays canonical. State space and unit when the type/name cannot carry them.

## Runtime CVars and shader rules

Read a runtime CVar where its subsystem decides policy. Do not forward the CVar or values copied solely from it through application-defined parameters, settings/context records or helpers. Standard-library calls and immediate output construction are ordinary value use.

Console variables are the only source of truth for settings. Do not mirror them in a settings struct, a draft or a cache. A variable declared with `ConsoleVariableScope::UserSetting` is a saved user preference: declaring it is all that is needed for the console, the command line, the settings UI and the saved user config to reach it. UI reads the variable by name and edits it through the console-variable control path.

Do not keep a copy of another owner's value to detect that it changed (`built`, `last`, `cached`, a compared generation). Work that depends on current values is redone from them each frame, as the render graph is; work that is expensive to redo is invalidated by the owner that makes the change.

A frontend must not mutate Renderer CVars across threads. Global changes use the sequenced owner-thread control path. Per-view choices use one `RenderViewMode` stored in the viewport/View, without mirrored Editor enums, show flags, RHI fields or UI metadata.

Organize view modes into categories in the UI. In Renderer and shader code, select behavior by the individual
`RenderViewMode` values. List each applicable value explicitly in the switch, with adjacent case labels when modes
perform the same operation. Use enum order for enumeration and domain validation only.

Shaders follow the same readability and responsibility rules. Put attributes on their own line before the governed declaration/control statement. Separate input checks/output from shared mathematics and feature policy.

A pass is one source file in the [Unreal RDG style](https://dev.epicgames.com/documentation/en-us/unreal-engine/render-dependency-graph-in-unreal-engine): the shader class with its parameter struct, its `IMPLEMENT_GLOBAL_SHADER` line and the `Add...Pass` function that allocates the parameters, binds resources and values and adds the pass. Its header declares only the pass function and the records it takes or returns. The render graph is built every frame. A pass creates or registers the resources it needs where it needs them, a clear directly follows the declaration or import it belongs to, and a texture that must reach the next frame is queued for extraction right after the pass that writes it. A resource is passed from the feature that produces it to the features that consume it; apart from the scene textures (colour, depth, GBuffer) no record groups the resources of unrelated features. Do not combine unrelated passes into aggregate files.

Validate domains at construction, publication or dispatch. Avoid repeated `IsValid/IsSupported/Try*`, range/finite checks, sentinels and validity plumbing inside BSDF, lighting, sampling, traversal and accumulation. Keep mathematical support, sidedness, visibility, random outcomes and required terminal branches, plus checks for values that can actually change after input validation. Fix missing guarantees at the input boundary.

Document shader differences required by syntax, ABI, waves, resources or measured GPU behavior. Shader-style changes need representative DXIL/SPIR-V compilation, reflection/layout and affected cooked-package checks. Scripts and build files use their own language tools for formatting.

## Includes and enforcement

Include direct dependencies and forward-declare when valid. Keep PCH assumptions, private headers and native backend headers private. Public out-of-line functions use the module export macro.

Use `Windows.h` or the project wrapper instead of SDK implementation headers. Preserve include groups/order; detailed ordering remains open. Remove unused includes and update CMake, source groups, exports, package rules and callers when moving files.

Enforce the rules for every added or modified source, header and shader. Review responsibility and logical grouping as well as mechanical formatting; repeat affected checks after edits and identify unchecked files. Use the repository style tooling, and keep its exact invocation with the build workflow. Documentation changes use documentation checks.

Follow the [responsibility review](Engineering.md#module-boundaries) as well as mechanical checks. External examples do not override these conventions; update the guide and executable checks together when accepting a rule.
