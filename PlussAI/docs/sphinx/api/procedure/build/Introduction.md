# `procedure::build` Introduction

## What This Category Owns

`build` owns the five free functions that construct every
[`core`](../core.md) type directly, with no engine attached:
[`step`](step.md)'s four generic overloads, [`sink`](sink.md),
[`link`](link.md), [`input`](input.md), and [`make`](make.md). Every
engine-specific adapter family in this reference
([`callable`](../callable.md)/[`lymph`](../lymph.md)/[`ice`](../ice.md)/
[`nlp`](../nlp.md)/[`module`](../module.md)/[`registry`](../registry.md))
adds its own overload of `step` on top of these -- `build` never
references `lymph::`/`ice::`/`nlp::` types itself.

## Why Four `step` Overloads

The four generic overloads form a progression, not four unrelated ways
to do the same thing: `step(name)`/`step(name, options)` builds a node
with no behavior of its own (a graph-shaping placeholder, or one that
will get a default pass-through at run time);
`step(name, options, runner)` adds real behavior; `step(name, options,
StepPersistSpec, runner)` adds persistence on top of that; `step(name,
SinkSpec)` is the one specialized shortcut, since every sink step shares
the exact same shape (one capability, no runner of its own, persistable
by construction) regardless of its target. A caller reaches for whichever
rung of this progression matches what the step actually needs.

## Reading Order

1. [`step`](step.md) -- the four generic builders.
2. [`sink`](sink.md) -- the one specialized `SinkSpec` factory `step`'s
   fourth overload consumes.
3. [`link`](link.md) -- building the edges between steps.
4. [`input`](input.md) -- seeding a run's initial artifacts.
5. [`make`](make.md) -- the final call that turns a step list and link
   list into a [`Procedure`](../core/Procedure.md).

## Related Pages

- [`core`](../core.md) -- the types these functions build.
- [`callable`](../callable.md) -- the next family, layering a plain
  function/lambda adapter directly on top of `step`'s generic forms.
