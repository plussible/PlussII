# `pluss::ai::procedure::link`

Builds a `Link` between two step names, with optional named output/input
endpoints for multi-artifact steps.

## Signature

```cpp
pluss::ai::Link pluss::ai::procedure::link(std::string from, std::string to, std::string from_output = {}, std::string to_input = {});
```

## What It Does

Builds a [`Link`](../core/Link.md). `from_output`/`to_input` disambiguate
which of a step's several declared ports a link addresses; left empty,
they are irrelevant for a step with a single (or no) declared port on
that side. [`Procedure::check`](../core/Procedure/check.md) validates
every link's endpoints -- and, where given, its named ports -- before a
[`Procedure`](../core/Procedure.md) value exists.

## Parameters

`std::string from`
: The upstream step's name. Must be non-empty.
`std::string to`
: The downstream step's name. Must be non-empty.
`std::string from_output`
: Which of `from`'s declared outputs to read. Defaults to empty
  (unambiguous for a single-output step).
`std::string to_input`
: Which of `to`'s declared inputs to feed. Defaults to empty the same
  way.

## Returns

A [`Link`](../core/Link.md) value.

## Errors

- Throws if `from` or `to` is empty.

## Practical Examples

### Example 1

The simplest link -- two single-port steps, no named ports needed.

```cpp
#include <pluss/ai/procedure.h>

#include <iostream>

int main() {
  namespace ai = pluss::ai;

  const ai::Link l = ai::procedure::link("scale", "shift");
  std::cout << "from=" << l.from << " to=" << l.to << "\n";
  return 0;
}
```

Output

```text
from=scale to=shift
```

### Example 2

A link with named ports, for connecting one specific output to one
specific input.

```cpp
#include <pluss/ai/procedure.h>

#include <iostream>

int main() {
  namespace ai = pluss::ai;

  const ai::Link l = ai::procedure::link("admit", "store", "raw", "input");
  std::cout << "from_output=" << l.from_output << " to_input=" << l.to_input << "\n";
  return 0;
}
```

Output

```text
from_output=raw to_input=input
```

### Example 3

An empty endpoint name throws immediately.

```cpp
#include <pluss/ai/procedure.h>

#include <iostream>

int main() {
  namespace ai = pluss::ai;

  bool threw = false;
  try {
    ai::procedure::link("", "store");
  } catch (const std::exception&) {
    threw = true;
  }
  std::cout << "threw=" << threw << "\n";
  return 0;
}
```

Output

```text
threw=1
```

## See Also

- [`Link`](../core/Link.md) -- the value this builds.
- [`Procedure::check`](../core/Procedure/check.md) -- where a bad link
  is caught.
