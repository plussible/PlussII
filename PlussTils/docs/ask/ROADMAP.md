# Native pluss ask execution roadmap

**Updated:** 2026-12-12

**Current stage:** native C++ `pluss ask` with a compact inverted documentation index and two checked code families
**Next implementation:** expand the frozen retrieval and composition evaluation sets across all six spaces, then add typed operations and argument contracts in measured batches.

### Immediate work checklist

- [x] Generate `ask-index.bin` from the public docs alongside `docs.pack`, with signatures, concise passages, and term postings. Keep `ask-index.json` for older SDKs.
- [x] Run search, Series and DataFrame code composition, and optional model requests in the C++ CLI. The installed command has no Python runtime dependency.
- [ ] Publish the same compact index with the website docs snapshot; verify revision matching and a newly added page end to end after `pluss ask --refresh`.
- [ ] Expand the frozen lookup set beyond the current 11 smoke queries; measure top-three accuracy, abstention, and latency before extending more families.

## The intended product

pluss ask helps a user find the right PlussII API, understand it, assemble common workflows, and check generated C++ without requiring a language model or an API bill. Its default route is **search → evidence → typed plan → checked output**. A user-configured model remains optional. `pluss help` lists commands; `pluss ask` interprets a question and searches or composes only what it can account for.

The search route adapts the public ideas behind classic web search: discover new or changed pages, index content, rank relevant matches, handle likely misspellings, and show a useful passage with its source. Google describes [crawling, indexing, and serving](https://developers.google.com/search/docs/fundamentals/how-search-works) and [ranking systems](https://developers.google.com/search/docs/ranking/ranking-systems-guide). pluss ask's corpus is controlled, so exact API identity and verified examples matter more than popularity. A link to a method is not proof that the method fits a task.

The assistant can *feel* conversational while using search and checked rules. We will measure how far composition can reach rather than assume a fixed ceiling. If a request exceeds the currently implemented rules, pluss ask must identify the unsupported step, ask for a missing input, or show the closest docs. It must never silently omit work, invent an API, or claim code ran when it did not.

## Status now

| Capability | Status | Evidence or limit |
| --- | --- | --- |
| Offline search | Implemented in C++ | The current bundle contains 7,973 public documentation pages. Results show signatures, descriptions, and source links. The precomputed postings avoid scanning every page body per query. |
| Published-doc refresh | Implemented in C++ CLI; publication gate open | Checks the site revision at most every six hours, validates the index revision, and caches a compact binary index. The live publishing path still needs an end-to-end check for newly added pages. |
| Retrieval | Initial ranking | Exact names, titles, type ownership, term rarity, command intent, and typo suggestions. The 11-case smoke set scored 11/11 at rank one on the local bundle; it is too small for release approval. |
| No-model programs | Two narrow families and one algorithm contract | Numeric `Series` transforms and reductions; CSV → `DataFrame` feature → line chart → SVG and CSV; a reviewed American GBM finite-difference program selected through a data-driven contract. Each emitted API call is checked against its page. The algorithm contract does not yet generalize to other models or methods. |
| Typed planning | Initial native Series and DataFrame composers | The C++ composers check operation types and bundled signatures. Series goal-first chains require a repeated case family. DataFrame binds `assign` inputs and reuses its result for plotting and saving. Both generated programs compiled and ran with `pluss` against the staged 0.0.6 SDK; the DataFrame program wrote the expected CSV and SVG. General cross-family planning remains open. |
| Verification | Native test plus representative execution | `pluss test pluss_ask_native_tests` checks the index, published-index cache, Series composition, and abstention. The Series and DataFrame programs compiled and ran against a staged macOS 0.0.6 SDK. `pluss ask` itself does not yet compile its output. |

## Architecture that every stage uses

1. **One source of truth.** Public API references provide symbols, signatures, return types, and behavior. User guides provide combinations. Machine-readable rules provide aliases, argument requirements, type and shape effects, mutation, null/absent and nonfinite handling, platform needs, and preconditions. Each rule links to source pages. If a rule and the selected docs revision disagree, disable the rule. Compare signatures with headers in CI as a second check.
2. **One revisioned corpus.** Generate the SDK bundle and website index from the same public docs. Store slug, namespace/type, method, signatures, section passages, source, revision, and example verification status. Publish the index and content atomically. Cache the release snapshot offline. Exclude local paths, private documents, and unpublished blueprints.
3. **Retrieval before generation.** Resolve qualified names and command intent first. Rank exact symbol > title > heading/signature > body, with rare terms and carefully curated aliases. Offer typo suggestions without silently changing the question. Return coherent passages and links. Measure lookup coverage separately from task completion.
4. **One typed planner.** Parse a request into actions such as construct, transform, reduce, plot, persist, build, test, or inspect. Validate each action's input and output type, dimension, shape, policies, arguments, and side effects. Account for every requested step before rendering a complete program. Reuse real PlussMic policy definitions; do not copy their defaults into pluss ask.
5. **Evidence for code.** Label output as documented, syntax checked, compiled and linked, or executed. Include SDK version and docs revision. Cache checks by SDK and program hash. Do not automatically run user code on the website.

### How capability scales beyond adding rules

Adding one rule per method would make pluss ask's knowledge larger without making it much better at solving new tasks. The scalable unit is a **semantic family**: a single contract for a class of operations, such as shape-preserving transforms, reductions, filters, joins, plots, or persistence. Method names and signatures can be discovered from the public API and bound to these families. Only unusual preconditions and behavior need method-specific annotations. The Series reference scanner currently proposes family bindings; proposals are not executable until their semantics are checked.

The planner must represent a request as a goal and a set of constraints, not select a canned answer. It should work backward from the desired result, find short paths through typed operations, then check each path forward. Types, dimensions, shapes, dtypes, validity, alignment, mutation, dependencies, required arguments, and side effects constrain the search. A single verified composition mechanism should work across Series, DataFrame, project commands, and later the other spaces. Multi-step programs then arise from combinations of general operations, rather than one template per requested workflow.

Retrieved documentation and verified examples supply evidence and useful patterns. The planner can abstract a repeated pattern into a reusable parameterized workflow with explicit inputs and outputs; it must not silently invent a file, column, value, or policy. A renderer turns a checked plan into C++, while compilation and selected execution tests expose wrong assumptions. Feed those failures into the rule contracts and regression corpus, so each correction improves an entire family of future tasks. Record whether a result was merely documented, compiled, linked, or executed.

Capability should be measured on *unseen, multi-step requests*, not by the number of indexed methods or handwritten templates. Track completed tasks, unsupported-step abstention, compiled-program success, and how often a new request is solved by recombining existing knowledge. This is bounded symbolic program synthesis. It can become substantially more flexible within PlussII, while still needing explicit semantic contracts and verification for genuinely new behavior.

## Ordered milestones

| Stage | Work | Done when |
| --- | --- | --- |
| **1. Structured index** | The SDK now carries a native compact index. Publishing the matching site snapshot and checking a new page after refresh remain. | A newly published method is findable without a binary update; index and content revisions agree; no private paths appear. |
| **2. Retrieval quality — NEXT** | Improve field-aware ranking, overload resolution, aliases, spelling suggestions, and passages. Grow the saved lookup set to at least 100 questions across all six spaces; profile large-index latency. | At least 95% top-three success on the frozen lookup set, with latency reported on a normal laptop and under load. |
| **3. Shared planner** | Typed actions, source validation, unary goal search, a bounded multi-input graph scheduler, and a rule-driven renderer now exist. Next, add type variables, goal-to-input graph search, semantic argument constraints, common missing-input handling, and coverage accounting. | Existing programs remain valid; plans can combine rules without a template for each combination; no unsupported extra step emits partial code. |
| **4. Core workflows** | Expand PlussQit creation, shapes, math, and autodiff; PlussMic 1D/2D/3D loading, validity, alignment, reduction, plotting, and persistence; PlussTils project creation, build, run, test, and error diagnosis. | Representative multi-step programs compile and run; family-specific policy tests pass. |
| **5. Remaining spaces** | Add PlussMa numerical, statistics, finance, and optimization workflows; PlussAI data, model, training, and inference; PlussPl figure creation and export. | Each family has positive, negative, and cross-family cases in the evaluation set. |
| **6. Existing projects** | Add opt-in `pluss ask --project PATH` to read selected local headers, build files, diagnostics, and source. Respect ignore rules and size limits. Keep local code on the machine by default. | Advice names real targets and files, gives reproducible commands, and does not upload local source in no-model mode. |

Search and workflow expansion can proceed together, but stage 1 is the immediate dependency. Without a current structured index, a growing set of executable rules will drift from the live docs.

## Public gate and scorecard

Before a broad CLI release claim, save at least **100 user-worded tasks** spanning all six spaces, including lookup and project work. Require **95% top-three retrieval**, **80% fully completed project tasks**, and **100% abstention on requests outside executable rules** in that set. Every emitted call must match the selected documentation revision. Representative generated programs must compile and run against supported release SDKs. Report retrieval latency and the percentages handled by search, composition, and abstention separately.

The website's Plussist is developed and deployed separately. A common published documentation source does not make
the website service part of the PlussII SDK download.

The current [lookup cases](../../tests/ask_search_cases.json) contain 11 questions. [The evaluator](../../tools/evaluate_ask_search.py) runs the C++ command and reports top-three success and command latency. This is a smoke check, not the launch decision. Add user-derived questions and failures to a versioned evaluation set. Update **Current stage**, **Next implementation**, and this scorecard whenever a stage closes so the next step is always visible.
