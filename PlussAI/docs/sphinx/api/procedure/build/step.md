# `pluss::ai::procedure::step`

The four generic `Step` builders: name-only, name+runner,
name+runner+`StepPersistSpec`, and name+`SinkSpec` -- every
engine-specific adapter overload (`lymph`/`ice`/`nlp`/`module`/
`callable`/`registry`) ultimately builds a `Step` the same way these do.

## Signature

```cpp
pluss::ai::Step pluss::ai::procedure::step(std::string name, StepOptions options = {});
pluss::ai::Step pluss::ai::procedure::step(std::string name, StepOptions options, Step::Runner runner);
pluss::ai::Step pluss::ai::procedure::step(std::string name, StepOptions options, StepPersistSpec persist, Step::Runner runner);
pluss::ai::Step pluss::ai::procedure::step(std::string name, SinkSpec sink_spec);
```

## What It Does

Builds a [`Step`](../core/Step.md). The first overload builds a node
with no behavior of its own -- a graph-shaping placeholder, or one that
will fall back to [`Step::run`](../core/Step/run.md)'s default
pass-through at run time. The second attaches a real runner closure. The
third attaches both a runner and a [`StepPersistSpec`](../core/StepPersistSpec.md),
making the step persistable with a caller-supplied save/restore story.
The fourth is the one specialized shortcut: every sink step shares the
exact same shape (`Sink` capability, no runner of its own, persistable
by construction, component tagged with its own target) regardless of
what it is conceptually pointed at, so it gets its own overload rather
than requiring the generic form spelled out by hand each time.

## Parameters

`std::string name`
: The step's name, used by [`Link`](../core/Link.md)/
  [`Procedure::get`](../core/Procedure/get.md). Must be non-empty.
`StepOptions options`
: The step's declared contract. Defaults to `StepOptions{}` (capability
  `Map`, no ports) on the first overload.
`Step::Runner runner`
: The closure [`Step::run`](../core/Step/run.md) calls. Must be callable
  on the overloads that take one.
`StepPersistSpec persist`
: The persistence recipe to attach.
`SinkSpec sink_spec`
: The sink's target, built with [`procedure::sink`](sink.md).

## Returns

A [`Step`](../core/Step.md) value.

## Errors

- Throws if `name` is empty.
- Throws if `runner` is not callable, on the overloads that require one.
- Throws (via [`sink`](sink.md), before `step` is even reached) if a
  `SinkSpec`'s `target` was empty.
- Throws if `options.persistable` is set but `persist.key` is empty, on
  the third overload.

## Practical Examples

### Example 1

The bare overload builds a placeholder node -- here one that will carry
a graph's admitted data without any transformation logic of its own.

```cpp
#include <pluss/ai/procedure.h>

#include <iostream>

int main() {
  namespace ai = pluss::ai;

  ai::StepOptions options{};
  options.capabilities = {ai::StepCapability::Admit};
  options.outputs = {"raw"};
  const ai::Step s = ai::procedure::step("admit", options);

  std::cout << "runnable=" << s.runnable() << "\n";
  return 0;
}
```

Output

```text
runnable=0
```

### Example 2

The runner overload attaches real behavior -- here a `Map` step that
reads one scalar input and returns a `bool`.

```cpp
#include <pluss/ai/procedure.h>

#include <cstdint>
#include <iostream>
#include <vector>

int main() {
  namespace ai = pluss::ai;

  ai::StepOptions options{};
  options.capabilities = {ai::StepCapability::Map};
  options.inputs = {"raw"};
  options.outputs = {"flag"};
  const ai::Step s = ai::procedure::step("flag", options,
      [](const std::vector<ai::Artifact>&, const ai::RunOptions&) -> ai::Artifact {
        return ai::Artifact("flag", ai::Artifact::Value(true));
      });

  const ai::Artifact out = s.run({ai::procedure::input("raw", std::int64_t{1})}, ai::RunOptions{});
  std::cout << "flag=" << out.get<bool>() << "\n";
  return 0;
}
```

Output

```text
flag=1
```

### Example 3

The runner+`StepPersistSpec` overload makes a hand-built step
persistable.

```cpp
#include <pluss/ai/procedure.h>

#include <iostream>
#include <vector>

int main() {
  namespace ai = pluss::ai;

  ai::StepOptions options{};
  options.capabilities = {ai::StepCapability::Map};
  options.persistable = true;
  ai::StepPersistSpec persist{};
  persist.key = "my_key";
  const ai::Step s = ai::procedure::step("custom", options, persist,
      [](const std::vector<ai::Artifact>&, const ai::RunOptions&) -> ai::Artifact { return ai::Artifact("out"); });

  std::cout << "persistable=" << s.persistable() << "\n";
  return 0;
}
```

Output

```text
persistable=1
```

### Example 4

The `SinkSpec` overload builds a terminal, persistable step with no
runner of its own.

```cpp
#include <pluss/ai/procedure.h>

#include <iostream>

int main() {
  namespace ai = pluss::ai;

  const ai::Step s = ai::procedure::step("store", ai::procedure::sink("procedure.doc.sink"));
  std::cout << "has_sink=" << s.has(ai::StepCapability::Sink) << "\n";
  return 0;
}
```

Output

```text
has_sink=1
```

## See Also

- [`Step`](../core/Step.md) -- the type every overload here builds.
- [`sink`](sink.md) -- building the fourth overload's `SinkSpec`
  argument.
- [`callable`](../callable.md) -- the next `step` overload family,
  layered on top of these.
