# `pluss::ai::procedure::make`

Builds a `Procedure` from a step list and link list (`vector` or
`initializer_list`), optionally with `ProcedureOptions` -- the one
constructor call every example in this reference ends with.

## Signature

```cpp
pluss::ai::Procedure pluss::ai::procedure::make(std::vector<Step> steps, std::vector<Link> links = {}, ProcedureOptions options = {});
pluss::ai::Procedure pluss::ai::procedure::make(std::initializer_list<Step> steps, std::initializer_list<Link> links = {}, ProcedureOptions options = {});
```

## What It Does

Forwards directly to the [`Procedure`](../core/Procedure.md) constructor
-- the two overloads exist purely so a graph can be written as a brace
list (`make({step(...), step(...)}, {link(...)})`, the form every
example in this reference uses) without a caller needing to spell out
`std::vector<Step>`/`std::vector<Link>` explicitly. Unless
[`ProcedureOptions::validate_on_make`](../core/ProcedureOptions.md) is
`false`, construction validates the graph immediately -- see
[`Procedure::check`](../core/Procedure/check.md).

## Parameters

`std::vector<Step> steps` (or `std::initializer_list<Step>`)
: The procedure's nodes.
`std::vector<Link> links` (or `std::initializer_list<Link>`)
: The procedure's edges. Defaults to empty, for a single-step procedure
  with nothing to connect.
`ProcedureOptions options`
: Construction policy. Defaults to `ProcedureOptions{}`.

## Returns

A [`Procedure`](../core/Procedure.md) value.

## Errors

- Throws whatever [`Procedure::check`](../core/Procedure/check.md)
  would, unless `options.validate_on_make` is `false`.

## Practical Examples

### Example 1

The simplest case: one step, no links.

```cpp
#include <pluss/ai/procedure.h>
#include <pluss/pluss.h>

#include <iostream>

int main() {
  namespace ai = pluss::ai;

  const ai::Procedure proc = ai::procedure::make({
      ai::procedure::step("scale", "x", "scaled", [](const pluss::Series& s) { return s.mul(10.0); }),
  });

  std::cout << "step_count=" << proc.step_count() << "\n";
  return 0;
}
```

Output

```text
step_count=1
```

### Example 2

Two steps joined by one link.

```cpp
#include <pluss/ai/procedure.h>

#include <iostream>

int main() {
  namespace ai = pluss::ai;

  const ai::Procedure proc = ai::procedure::make(
      {ai::procedure::step("a"), ai::procedure::step("b")},
      {ai::procedure::link("a", "b")});

  std::cout << "link_count=" << proc.link_count() << "\n";
  return 0;
}
```

Output

```text
link_count=1
```

### Example 3

Passing `ProcedureOptions` as the third argument.

```cpp
#include <pluss/ai/procedure.h>

#include <iostream>

int main() {
  namespace ai = pluss::ai;

  ai::ProcedureOptions options{};
  options.workers = 2;
  const ai::Procedure proc = ai::procedure::make({ai::procedure::step("solo")}, {}, options);

  std::cout << "workers=" << proc.options().workers << "\n";
  return 0;
}
```

Output

```text
workers=2
```

## See Also

- [`Procedure`](../core/Procedure.md) -- the value this builds, and its
  own constructor this forwards to.
- [`step`](step.md) / [`link`](link.md) -- building the two arguments.
