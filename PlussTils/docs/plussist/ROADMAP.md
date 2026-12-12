# Plussist execution roadmap

**Updated:** 2026-12-11  
**Current stage:** local CLI with a shared typed-plan foundation  
**Next implementation:** build one revisioned, structured index of public API symbols and documentation passages. Make `pluss ask` use that index, then expand the evaluation set before adding more code generators.

### Immediate work checklist

- [ ] Extend `PlussTils/tools/bundle_docs.py` to emit the structured symbol and passage index alongside `docs.pack`. Include a schema version and docs revision; keep the existing `ask-index.json` readable for older SDKs.
- [ ] Teach `PlussTils/tools/pluss_cli/pluss_ask.py` to prefer that index for exact symbol lookup and passage ranking, then fall back to the current index when it is absent.
- [ ] Publish the same index with the website docs snapshot under one revision. Check that a newly added or changed API page is visible after `pluss ask --refresh` without rebuilding the CLI.
- [ ] Add extraction, stale-signature, revision mismatch, and ranking regression tests. Record corpus size, top-three accuracy, and latency before changing the scorecard.

## The intended product

Plussist helps a user find the right PlussII API, understand it, assemble common workflows, and check generated C++ without requiring a language model or an API bill. Its default route is **search → evidence → typed plan → checked output**. A user-configured model remains optional. `pluss help` lists commands; `pluss ask` interprets a question and searches or composes only what it can account for.

The search route adapts the public ideas behind classic web search: discover new or changed pages, index content, rank relevant matches, handle likely misspellings, and show a useful passage with its source. Google describes [crawling, indexing, and serving](https://developers.google.com/search/docs/fundamentals/how-search-works) and [ranking systems](https://developers.google.com/search/docs/ranking/ranking-systems-guide). Plussist's corpus is controlled, so exact API identity and verified examples matter more than popularity. A link to a method is not proof that the method fits a task.

The assistant can *feel* conversational while using search and checked rules. We will measure how far composition can reach rather than assume a fixed ceiling. If a request exceeds the currently implemented rules, Plussist must identify the unsupported step, ask for a missing input, or show the closest docs. It must never silently omit work, invent an API, or claim code ran when it did not.

## Status now

| Capability | Status | Evidence or limit |
| --- | --- | --- |
| Offline search | Local prototype | The current bundle contains 7,972 public documentation pages. Results show signatures, descriptions, and source links. |
| Published-doc refresh | Implemented in CLI | Checks the site revision at most every six hours. The site does not yet publish a full structured assistant index, so new pages are initially ranked mainly by title and slug. |
| Retrieval | Initial ranking | Exact names, titles, type ownership, term rarity, command intent, and explicit typo suggestions. The 11-case smoke set scored 11/11 in the top three; it is too small for release approval. |
| No-model programs | Two narrow families | Numeric `Series` transforms and reductions; CSV → `DataFrame` feature → line chart → SVG and CSV. Each emitted call is checked against its API page. |
| Typed planning | Unary goal search, dataflow graph, and rule renderer in place | The shared planner checks operation types and documentation signatures. Series cases establish reusable unary families. DataFrame cases supply producer-consumer edges; the graph scheduler binds multi-input `assign` and reuses its result for plotting or saving. A per-operation renderer now emits both unseen DataFrame workflow subsets from their plans. Both programs compiled, linked, and ran with `pluss` against the staged 0.0.6 SDK; one wrote the expected CSV values and the other wrote an SVG. General cross-family search and algorithm contracts remain open. |
| Verification | Representative manual checks | The DataFrame example compiled, linked, and ran against a staged macOS 0.0.6 SDK. `pluss ask` itself does not yet compile its output. |
| Website assistant | Not released | The local CLI prototype is not a public site deployment. |

## Architecture that every stage uses

1. **One source of truth.** Public API references provide symbols, signatures, return types, and behavior. User guides provide combinations. Machine-readable rules provide aliases, argument requirements, type and shape effects, mutation, null/absent and nonfinite handling, platform needs, and preconditions. Each rule links to source pages. If a rule and the selected docs revision disagree, disable the rule. Compare signatures with headers in CI as a second check.
2. **One revisioned corpus.** Generate the SDK bundle and website index from the same public docs. Store slug, namespace/type, method, signatures, section passages, source, revision, and example verification status. Publish the index and content atomically. Cache the release snapshot offline. Exclude local paths, private documents, and unpublished blueprints.
3. **Retrieval before generation.** Resolve qualified names and command intent first. Rank exact symbol > title > heading/signature > body, with rare terms and carefully curated aliases. Offer typo suggestions without silently changing the question. Return coherent passages and links. Measure lookup coverage separately from task completion.
4. **One typed planner.** Parse a request into actions such as construct, transform, reduce, plot, persist, build, test, or inspect. Validate each action's input and output type, dimension, shape, policies, arguments, and side effects. Account for every requested step before rendering a complete program. Reuse real PlussMic policy definitions; do not copy their defaults into Plussist.
5. **Evidence for code.** Label output as documented, syntax checked, compiled and linked, or executed. Include SDK version and docs revision. Cache checks by SDK and program hash. Do not automatically run user code on the website.

### How capability scales beyond adding rules

Adding one rule per method would make Plussist's knowledge larger without making it much better at solving new tasks. The scalable unit is a **semantic family**: a single contract for a class of operations, such as shape-preserving transforms, reductions, filters, joins, plots, or persistence. Method names and signatures can be discovered from the public API and bound to these families. Only unusual preconditions and behavior need method-specific annotations. The Series reference scanner currently proposes family bindings; proposals are not executable until their semantics are checked.

The planner must represent a request as a goal and a set of constraints, not select a canned answer. It should work backward from the desired result, find short paths through typed operations, then check each path forward. Types, dimensions, shapes, dtypes, validity, alignment, mutation, dependencies, required arguments, and side effects constrain the search. A single verified composition mechanism should work across Series, DataFrame, project commands, and later the other spaces. Multi-step programs then arise from combinations of general operations, rather than one template per requested workflow.

Retrieved documentation and verified examples supply evidence and useful patterns. The planner can abstract a repeated pattern into a reusable parameterized workflow with explicit inputs and outputs; it must not silently invent a file, column, value, or policy. A renderer turns a checked plan into C++, while compilation and selected execution tests expose wrong assumptions. Feed those failures into the rule contracts and regression corpus, so each correction improves an entire family of future tasks. Record whether a result was merely documented, compiled, linked, or executed.

Capability should be measured on *unseen, multi-step requests*, not by the number of indexed methods or handwritten templates. Track completed tasks, unsupported-step abstention, compiled-program success, and how often a new request is solved by recombining existing knowledge. This is bounded symbolic program synthesis. It can become substantially more flexible within PlussII, while still needing explicit semantic contracts and verification for genuinely new behavior.

## Ordered milestones

| Stage | Work | Done when |
| --- | --- | --- |
| **1. Structured index — NEXT** | Extract symbols, signatures, headings, passages, and example status from public docs. Add revision and source metadata. Serve the same index with the site and SDK; keep an old-index fallback. | A newly published method is findable without a binary update; index and content revisions agree; no private paths appear. |
| **2. Retrieval quality** | Improve field-aware ranking, overload resolution, aliases, spelling suggestions, and passages. Grow the saved lookup set to at least 100 questions across all six spaces; profile large-index latency. | At least 95% top-three success on the frozen lookup set, with latency reported on a normal laptop and under load. |
| **3. Shared planner** | Typed actions, source validation, unary goal search, a bounded multi-input graph scheduler, and a rule-driven renderer now exist. Next, add type variables, goal-to-input graph search, semantic argument constraints, common missing-input handling, and coverage accounting. | Existing programs remain valid; plans can combine rules without a template for each combination; no unsupported extra step emits partial code. |
| **4. Core workflows** | Expand PlussQit creation, shapes, math, and autodiff; PlussMic 1D/2D/3D loading, validity, alignment, reduction, plotting, and persistence; PlussTils project creation, build, run, test, and error diagnosis. | Representative multi-step programs compile and run; family-specific policy tests pass. |
| **5. Remaining spaces** | Add PlussMa numerical, statistics, finance, and optimization workflows; PlussAI data, model, training, and inference; PlussPl figure creation and export. | Each family has positive, negative, and cross-family cases in the evaluation set. |
| **6. Existing projects** | Add opt-in `pluss ask --project PATH` to read selected local headers, build files, diagnostics, and source. Respect ignore rules and size limits. Keep local code on the machine by default. | Advice names real targets and files, gives reproducible commands, and does not upload local source in no-model mode. |
| **7. Website release** | Reuse the same index and planner in the site assistant. Add revisioned caching, abuse limits, accessibility, and a feedback route. No hosted model is required. | Pass the public gate below; verify the deployed revision and mobile and desktop behavior. |

Search and workflow expansion can proceed together, but stage 1 is the immediate dependency. Without a current structured index, a growing set of executable rules will drift from the live docs.

## Public gate and scorecard

Before a no-model website release, save at least **100 user-worded tasks** spanning all six spaces, including lookup and project work. Require **95% top-three retrieval**, **80% fully completed project tasks**, and **100% abstention on requests outside executable rules** in that set. Every emitted call must match the selected documentation revision. Representative generated programs must compile and run against supported release SDKs. Report retrieval latency and the percentages handled by search, composition, and abstention separately.

The current [lookup cases](../../tests/plussist_search_cases.json) contain 11 questions. [The evaluator](../../tools/evaluate_plussist_search.py) reports top-three success and latency from an `ask-index.json`. This is a smoke check, not the launch decision. Add user-derived questions and failures to a versioned evaluation set. Update **Current stage**, **Next implementation**, and this scorecard whenever a stage closes so the next step is always visible.
