# Plussist without a language model

The [execution roadmap](ROADMAP.md) records the current stage, the next implementation step, exit criteria, and
the path to a public website release. Keep its status current as work lands.

Plussist can answer documented PlussII questions and compose programs without a model when it has enough structured
knowledge to prove the requested steps. Search, deterministic composition, and an optional user-configured model are
separate paths. The deterministic path must never silently omit part of a request or claim that code ran when it did not.

## Knowledge contract

The public API references establish method names, signatures, return types, and behavior. User guides establish useful
combinations. Machine-readable knowledge adds aliases and planning facts that prose cannot reliably supply: input and
output kinds, shape effects, null/absent behavior, platform constraints, mutation, required arguments, and preconditions.
Every executable rule points to source pages. A rule is disabled when its recorded signature no longer appears in the
current docs. Publishing prose changes updates search immediately; adding a new executable rule also requires publishing
its structured knowledge.

The first registry is `series_knowledge.json`. It allows numeric literals and a small set of 1D Series transforms and
reductions. `dataframe_knowledge.json` records the checked calls for a CSV, feature, line chart, and persistence plan.
A new entry can use an existing composer when it has the same input/output contract. A different family needs a planner
that understands its types, arguments, and side effects.

The long-term expansion path is semantic families plus typed program composition, not one hand-written answer or rule
for every task. API discovery can supply names and signatures in bulk; family contracts supply reusable behavior;
small annotations cover exceptions. A goal-directed planner combines those operations into workflows and verifies
the complete program. Count novel tasks solved from existing families as the measure of scaling.

The first case library stores operation traces in `series_cases.json`, validates each step against the public
reference, and generalizes a sequence only after two different checked examples share its operation-family shape.
Series cases currently cover unary chains. DataFrame cases now provide the first checked dataflow graph: the same
assigned frame can feed both plotting and persistence, and the graph planner binds the multi-input `assign` call.
This works for fragments of the documented CSV workflow. Future case generalization needs goal-to-input search,
algorithm preconditions, and numerical checks before it can adapt full methods such as option pricing. DataFrame
programs now render from per-operation expressions and the graph's bound values instead of a fixed program body.

The search path follows the useful parts of classic search engines: gather published pages, build a term catalog,
give exact names and titles greater weight than incidental body mentions, rank rarer matching terms higher, suggest
nearby documented method names without silently correcting the request, and show the signature and a coherent
description with a direct source link. The index is rebuilt from public
docs during packaging; the live revision is checked periodically. Search coverage is broad, but a search hit is not
proof that a requested program can be assembled. Generation requires a checked plan.

## Planner contract

1. Extract explicit user inputs; never invent files, columns, numeric values, or target paths.
2. Resolve intent to documented operations and reject ambiguous or unrecognized extra intent.
3. Build a typed plan. Reject combinations whose input/output types, shapes, or policies do not fit.
4. Render a complete C++ program from reviewed code patterns, then provide its documentation sources.
5. Where a usable SDK is available, compile the program. Distinguish syntax checks, link checks, and actual execution.
6. If planning fails, show the most relevant docs or ask for a missing input. Clearly decline unrelated topics.

The current Series and DataFrame composers implement steps 1–4 for their limited operations. They share a typed plan
and signature-block validator, while their language parsers and C++ renderers remain family-specific. Generated programs
are not compiled inside `pluss ask` yet; the command tells users to run `pluss check` and
`pluss run`. Representative generated programs were syntax-checked against a staged SDK during initial validation.

## Execution order and release gate

The [execution roadmap](ROADMAP.md) is the single source for stage order, the next action, and website release criteria.
Whole-codebase API lookup is a realistic index goal. Reliable task completion is a separate goal that requires typed
planning rules, examples, and tests; it cannot be inferred from the number of indexed pages.
