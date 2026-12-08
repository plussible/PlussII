# `pluss::ai::procedure::input`

Wraps any `Artifact::Value`-compatible value as a named `Artifact`, for
seeding [`Procedure::run`](../core/Procedure/run.md)'s initial input
list.

## Signature

```cpp
template <typename T>
pluss::ai::Artifact pluss::ai::procedure::input(std::string name, T value);
```

## What It Does

Builds a named [`Artifact`](../core/Artifact.md) directly from `value`.
This is the normal way a caller seeds a run -- equivalent to, but
shorter than, writing out `Artifact(name, Artifact::Value(std::move(value)))`
by hand.

## Parameters

`std::string name`
: The artifact's name -- what a step's declared
  [`inputs`](../core/StepOptions.md) or a [`Link`](../core/Link.md)'s
  `to_input` addresses it by.
`T value`
: The value to wrap. Must be one of
  [`Artifact::Value`](../core/Artifact/Introduction.md)'s listed
  alternatives.

## Returns

A named, non-empty [`Artifact`](../core/Artifact.md).

## Errors

- Throws if `name` is empty.

## Practical Examples

### Example 1

Wrapping a scalar.

```cpp
#include <pluss/ai/procedure.h>

#include <cstdint>
#include <iostream>

int main() {
  namespace ai = pluss::ai;

  const ai::Artifact a = ai::procedure::input("x", std::int64_t{42});
  std::cout << "value=" << a.get<std::int64_t>() << "\n";
  return 0;
}
```

Output

```text
value=42
```

### Example 2

Wrapping a `Series` -- the most common case in practice.

```cpp
#include <pluss/ai/procedure.h>
#include <pluss/pluss.h>

#include <iostream>

int main() {
  namespace ai = pluss::ai;

  const auto cfg = pluss::Config{}.with_dtype(pluss::ScalarType::Float64).with_platform(pluss::pCPU);
  const pluss::Series x = pluss::make_series(std::vector<double>{1.0, 2.0}, {2}, cfg);
  const ai::Artifact a = ai::procedure::input("x", x);

  std::cout << "elements=" << a.get<pluss::Series>().numel() << "\n";
  return 0;
}
```

Output

```text
elements=2
```

### Example 3

Wrapping a text vector, for a [`callable`](../callable.md)/[`nlp`](../nlp.md)
step that reads one.

```cpp
#include <pluss/ai/procedure.h>

#include <iostream>
#include <string>
#include <vector>

int main() {
  namespace ai = pluss::ai;

  const ai::Artifact a = ai::procedure::input("texts", std::vector<std::string>{"one", "two"});
  std::cout << "count=" << a.get<std::vector<std::string>>().size() << "\n";
  return 0;
}
```

Output

```text
count=2
```

## See Also

- [`Artifact`](../core/Artifact.md) -- the value this builds.
- [`Procedure::run`](../core/Procedure/run.md) -- where the result is
  normally passed.
