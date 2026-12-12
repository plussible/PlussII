# Native pluss ask blueprint

The [execution roadmap](ROADMAP.md) records the current stage, the next implementation step, exit criteria, and
the path to a CLI release. Keep its status current as work lands.

pluss ask can answer documented PlussII questions and compose programs without a model when it has enough structured
knowledge to prove the requested steps. Search, deterministic composition, and an optional user-configured model are
separate paths. The deterministic path must never silently omit part of a request or claim that code ran when it did not.

## Knowledge contract

The public API references establish method names, signatures, return types, and behavior. User guides establish useful
combinations. Machine-readable knowledge adds aliases and planning facts that prose cannot reliably supply: input and
output kinds, shape effects, null/absent behavior, platform constraints, mutation, required arguments, and preconditions.
Every executable rule points to source pages. A rule is disabled when its recorded signature no longer appears in the
bundled docs. Publishing prose changes updates search after the next revision check; adding a new executable rule also
requires a new CLI download containing its structured knowledge.

The first registry is `series_knowledge.json`. It allows numeric literals and a small set of 1D Series transforms and
reductions. `dataframe_knowledge.json` records the checked calls for a CSV, feature, line chart, and persistence plan.
A new entry can use an existing composer when it has the same input/output contract. A different family needs a planner
that understands its types, arguments, and side effects.

The long-term expansion path is semantic families plus typed program composition, not one hand-written answer or rule
for every task. API discovery can supply names and signatures in bulk; family contracts supply reusable behavior;
small annotations cover exceptions. A goal-directed planner combines those operations into workflows and verifies
the complete program. Count novel tasks solved from existing families as the measure of scaling.

`series_cases.json` records operation traces. The native Series planner allows a goal-first chain only when two
different examples share its operation-family shape, then checks the proposed chain's types and signatures. The
DataFrame composer binds `assign` to its frame and scaled feature and can reuse the resulting frame for plotting and
persistence. Its current scheduler covers this documented CSV family; broader graph inference remains planned.
Future case generalization needs goal-to-input search, algorithm preconditions, and numerical checks before it can
adapt full methods such as option pricing.

The CLI also loads reviewed algorithm contracts from `share/pluss/ask/algorithms/index.json`. A contract binds
intent words, a C++ template, required inputs, preconditions, and reference links. The native matcher accounts for
every word in a request and declines ambiguous or extra work; a new contract can be installed without adding another
algorithm-specific branch to the CLI. This route currently covers one custom American GBM finite-difference solver.
It selects a complete reviewed program, not a general option-pricing planner; numerical inputs are supplied when the
program runs. Each new contract needs an execution check against an independent result before release.

The search path follows the useful parts of classic search engines: gather published pages, build a term catalog,
give exact names and titles greater weight than incidental body mentions, rank rarer matching terms higher, suggest
nearby documented method names without silently correcting the request, and show the signature and a coherent
description with a direct source link. The build writes a compact inverted index for the C++ CLI, which reads term
postings at query time. The live revision is checked periodically and newer indexes are cached in the same binary
format. Search coverage is broad, but a search hit is not
proof that a requested program can be assembled. Generation requires a checked plan.

## Planner contract

1. Extract explicit user inputs; never invent files, columns, numeric values, or target paths.
2. Resolve intent to documented operations and reject ambiguous or unrecognized extra intent.
3. Build a typed plan. Reject combinations whose input/output types, shapes, or policies do not fit.
4. Render a complete C++ program from reviewed code patterns, then provide its documentation sources.
5. Where a usable SDK is available, compile the program. Distinguish syntax checks, link checks, and actual execution.
6. If planning fails, show the most relevant docs or ask for a missing input. Clearly decline unrelated topics.

The current native C++ Series and DataFrame composers implement steps 1–4 for their limited operations. They share
signature and type checks, while their language parsers and C++ renderers remain family-specific. Generated programs
are not compiled inside `pluss ask` yet; the command tells users to run `pluss check` and
`pluss run`. Representative generated programs were syntax-checked against a staged SDK during initial validation.

## Execution order and release gate

The [execution roadmap](ROADMAP.md) is the single source for CLI stage order, the next action, and release criteria.

The website's Plussist is a separate deployment. The SDK bundles only the C++ `pluss ask` executable and its
documentation indexes, rules, and reviewed algorithm contracts; it does not bundle the website service.
Whole-codebase API lookup is a realistic index goal. Reliable task completion is a separate goal that requires typed
planning rules, examples, and tests; it cannot be inferred from the number of indexed pages.
