<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 5c3331d3f439 -->

# Registry::describe

[Back to Registry API Reference](../../registry_api_reference)

## Signature

```cpp
pluss::scribble::Registry pluss::scribble::Registry::describe() const
pluss::scribble::Registry pluss::scribble::Registry::describe(const pluss::scribble::Policy::Kinds& kinds) const
```

## What It Does

Summarises every numeric track in one table: the count, mean, spread and quantiles, one state per statistic.

## Parameters

None.

## Returns

A new `Registry` with one state per statistic for each numeric track.

## Errors

Raises `pluss::Error` when the registry was declared without a value.

## Practical Examples

### Example 1

The usual statistics of every numeric track; one track printed whole shows the states.

<!-- example: scribble/reference/registry/describe_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"score", Slot(pluss::make_series({3.0, 1.0, 4.0, 2.0}))},
      {"visits", Slot(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  std::cout << data.describe().tracks("score").to_string() << "\n";
  return 0;
}
```

Output

```text
{
  "_type": "Slot",
  "defined": true,
  "size": 8,
  "values": [
    "Series[float64]",
    "Series[float64]",
    "Series[float64]",
    "Series[float64]",
    "Series[float64]",
    "Series[float64]",
    "Series[float64]",
    "Series[float64]"
  ]
}
```
<!-- /example -->

### Example 2

A track that is not numbers is left out.

<!-- example: scribble/reference/registry/describe_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"city", Slot(pluss::make_note({"Accra", "Tema", "Accra", "Ho"}))},
      {"score", Slot(pluss::make_series({3.0, 1.0, 3.0, 2.0}))},
  });
  std::cout << data.describe() << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=1
states=8
------------------------------------------------------------------------------------------------------------------------
track | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
score | Series | 8      | [4, 2.25, 0.9574271078, ..., 3]
========================================================================================================================
```
<!-- /example -->

### Example 3

Missing values are not counted.

<!-- example: scribble/reference/registry/describe_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"score", Slot(pluss::make_series({3.0, 1.0, 4.0, 2.0}), pluss::make_series({true, false, true, true}))},
      {"visits", Slot(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  std::cout << data.describe() << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=2
states=8
------------------------------------------------------------------------------------------------------------------------
track  | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
score  | Series | 8      | [3, 3, 1, ..., 4]
visits | Series | 8      | [4, 25, 12.90994449, ..., 40]
========================================================================================================================
```
<!-- /example -->

### Example 4

A ragged registry: each track is described from its own values.

<!-- example: scribble/reference/registry/describe_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"score", Slot(pluss::make_series({3.0, 1.0, 4.0, 2.0}))},
      {"visits", Slot(pluss::make_series({10.0, 20.0}))},
  });
  std::cout << data.describe() << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=2
states=8
------------------------------------------------------------------------------------------------------------------------
track  | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
score  | Series | 8      | [4, 2.5, 1.290994449, ..., 4]
visits | Series | 8      | [2, 15, 7.071067812, ..., 20]
========================================================================================================================
```
<!-- /example -->

### Example 5

An error: a registry declared without a value cannot be used.

<!-- example: scribble/reference/registry/describe_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;

int main() {
  const Registry data;
  try {
    std::cout << data.describe() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "describe: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
describe: Registry: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`percentiles`](percentiles.md): chosen quantiles
- [`mean`](mean.md): one statistic

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="derive.html">
    <span class="label">Previous</span>
    <span class="title">derive</span>
  </a>
  <a class="next-link" href="display.html">
    <span class="label">Next</span>
    <span class="title">display</span>
  </a>
</div>
