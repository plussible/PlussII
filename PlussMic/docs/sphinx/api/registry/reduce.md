<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 39f903a90f9a -->

# Registry::reduce

[Back to Registry API Reference](../../registry_api_reference)

## Signature

```cpp
pluss::scribble::Registry pluss::scribble::Registry::reduce(std::initializer_list<std::string_view> ops) const
pluss::scribble::Registry pluss::scribble::Registry::reduce(std::initializer_list<std::string_view> ops, const pluss::kindle::CatalogReduceOptions& options) const
pluss::scribble::Registry pluss::scribble::Registry::reduce(const std::vector<std::string>& ops) const
pluss::scribble::Registry pluss::scribble::Registry::reduce(const std::vector<std::string>& ops, const pluss::kindle::CatalogReduceOptions& options) const
```

## What It Does

Computes several reductions across the tracks in one pass. Each statistic becomes one track of the result, named after it, with one state per position.

## Parameters

| Parameter | Meaning |
|---|---|
| `ops` | The statistics, in order: `sum`, `mean`, `min`, `max`, `var`, `std` or `count`. |
| `options` | The reduction options as for [`Registry::sum`](sum.md); the axis is ignored, since the reduction is always across tracks. |

## Returns

A new `Registry` with one track for each statistic, in the order given.

## Errors

Raises `pluss::Error` for an unknown statistic, and when the registry was declared without a value.

## Practical Examples

### Example 1

Several statistics at once, across the tracks at every state.

<!-- example: scribble/reference/registry/reduce_1.cpp -->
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
  std::cout << data.reduce({"sum", "mean", "max"}) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=3
states=4
------------------------------------------------------------------------------------------------------------------------
track | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
sum   | Series | 4      | [13, 21, 34, 42]
mean  | Series | 4      | [6.5, 10.5, 17, 21]
max   | Series | 4      | [10, 20, 30, 40]
========================================================================================================================
```
<!-- /example -->

### Example 2

The same, with a vector of names.

<!-- example: scribble/reference/registry/reduce_2.cpp -->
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
  const std::vector<std::string> ops = {"min", "std"};
  std::cout << data.reduce(ops) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=2
states=4
------------------------------------------------------------------------------------------------------------------------
track | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
min   | Series | 4      | [3, 1, 4, 2]
std   | Series | 4      | [4.949747468, 13.43502884, 18.38477631, 26.~
========================================================================================================================
```
<!-- /example -->

### Example 3

`count` gives how many tracks contribute at each state.

<!-- example: scribble/reference/registry/reduce_3.cpp -->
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
  std::cout << data.reduce({"count", "sum"}) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=2
states=4
------------------------------------------------------------------------------------------------------------------------
track | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
count | Series | 4      | [2, 2, 1, 1]
sum   | Series | 4      | [13, 21, 4, 2]
========================================================================================================================
```
<!-- /example -->

### Example 4

Options apply to every statistic.

<!-- example: scribble/reference/registry/reduce_4.cpp -->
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
  pluss::kindle::CatalogReduceOptions options;
  options.skipnull = false;
  std::cout << data.reduce({"sum", "count"}, options) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=2
states=4
------------------------------------------------------------------------------------------------------------------------
track | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
sum   | Series | 4      | [13, NULL, 34, 42]
count | Series | 4      | [2, 1, 2, 2]
========================================================================================================================
```
<!-- /example -->

### Example 5

An error: an unknown statistic is refused.

<!-- example: scribble/reference/registry/reduce_5.cpp -->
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
  try {
    std::cout << data.reduce({"mode"}) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "reduce: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
reduce: Registry::reduce: unknown reduction 'mode' (use sum, mean, min, max, var, std, count)
```
<!-- /example -->

### Example 6

An error: a registry declared without a value cannot be used.

<!-- example: scribble/reference/registry/reduce_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;

int main() {
  const Registry data;
  try {
    std::cout << data.reduce({"sum"}) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "reduce: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
reduce: Registry::reduce: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`sum`](sum.md): one statistic
- [`aggregate`](aggregate.md): named summaries of one track each

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="rdiv.html">
    <span class="label">Previous</span>
    <span class="title">rdiv</span>
  </a>
  <a class="next-link" href="rename.html">
    <span class="label">Next</span>
    <span class="title">rename</span>
  </a>
</div>
