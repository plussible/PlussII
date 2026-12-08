# `pluss::ai::procedure::sink`

Builds a `SinkSpec` from a target name, for use with the
[`step(name, SinkSpec)`](step.md) overload that terminates a `Procedure`
branch.

## Signature

```cpp
pluss::ai::SinkSpec pluss::ai::procedure::sink(std::string target);
```

## What It Does

Wraps `target` in a [`SinkSpec`](../core/SinkSpec.md). `target` is a
descriptive name, not a live destination -- see
[`SinkSpec`](../core/SinkSpec.md)'s own Guidance for what it actually
affects (the step's recorded [`component`](../core/Step/component.md)
and [`persist_fields`](../core/Step/persist_fields.md) entry).

## Parameters

`std::string target`
: A descriptive name for what this sink conceptually represents. Must
  be non-empty.

## Returns

A [`SinkSpec`](../core/SinkSpec.md) value.

## Errors

- Throws if `target` is empty.

## Practical Examples

### Example 1

Building a `SinkSpec` directly.

```cpp
#include <pluss/ai/procedure.h>

#include <iostream>

int main() {
  namespace ai = pluss::ai;

  const ai::SinkSpec spec = ai::procedure::sink("risk_forecast.out");
  std::cout << "target=" << spec.target << "\n";
  return 0;
}
```

Output

```text
target=risk_forecast.out
```

### Example 2

The target name becomes the resulting step's
[`component`](../core/Step/component.md) tag once passed to
[`step`](step.md).

```cpp
#include <pluss/ai/procedure.h>

#include <iostream>

int main() {
  namespace ai = pluss::ai;

  const ai::Step s = ai::procedure::step("store", ai::procedure::sink("demo.memory"));
  std::cout << "component=" << s.component() << "\n";
  return 0;
}
```

Output

```text
component=demo.memory
```

### Example 3

An empty target throws immediately, before a `Step` is ever built.

```cpp
#include <pluss/ai/procedure.h>

#include <iostream>

int main() {
  namespace ai = pluss::ai;

  bool threw = false;
  try {
    ai::procedure::sink("");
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

- [`SinkSpec`](../core/SinkSpec.md) -- the value this builds.
- [`step`](step.md) -- the fourth overload this feeds.
