<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: cb11b16321d9 -->

# Registry::percentiles

[Back to Registry API Reference](../../registry_api_reference)

## Signature

```cpp
pluss::scribble::Registry pluss::scribble::Registry::percentiles(pluss::msharp::RangeView::Double points = {0.25, 0.5, 0.75}, std::int64_t min_count = 1) const
pluss::scribble::Registry pluss::scribble::Registry::percentiles(pluss::msharp::RangeView::Double points, std::int64_t min_count, const pluss::scribble::Policy::Kinds& kinds) const
```

## What It Does

Gives the values below which given shares of each track fall, interpolating between neighbours. Use it for quartiles, deciles and the like.

## Parameters

| Parameter | Meaning |
|---|---|
| `points` | Fractions from 0 to 1; default 0.25, 0.5 and 0.75. |
| `min_count` | How many values a track needs for a result; default 1. |

## Returns

A new `Registry` with one state per point for each track.

## Errors

Raises `pluss::Error` when the registry was declared without a value.

## Practical Examples

### Example 1

The quartiles of each track.

<!-- example: scribble/reference/registry/percentiles_1.cpp -->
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
  std::cout << data.percentiles() << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=2
states=3
------------------------------------------------------------------------------------------------------------------------
track  | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
score  | Series | 3      | [1.75, 2.5, 3.25]
visits | Series | 3      | [17.5, 25, 32.5]
========================================================================================================================
```
<!-- /example -->

### Example 2

Chosen points, as fractions from 0 to 1.

<!-- example: scribble/reference/registry/percentiles_2.cpp -->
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
  std::cout << data.percentiles({0.1, 0.9}) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=2
states=2
------------------------------------------------------------------------------------------------------------------------
track  | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
score  | Series | 2      | [1.3, 3.7]
visits | Series | 2      | [13, 37]
========================================================================================================================
```
<!-- /example -->

### Example 3

`min_count` is how many values a track needs; with fewer, its results are missing.

<!-- example: scribble/reference/registry/percentiles_3.cpp -->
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
  std::cout << data.percentiles({0.5}, 5) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=2
states=1
------------------------------------------------------------------------------------------------------------------------
track  | ptype | states | preview
------------------------------------------------------------------------------------------------------------------------
score  | Null  | 1      | [NULL]
visits | Null  | 1      | [NULL]
========================================================================================================================
```
<!-- /example -->

### Example 4

A missing value is left out.

<!-- example: scribble/reference/registry/percentiles_4.cpp -->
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
  std::cout << data.percentiles({0.5}) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=2
states=1
------------------------------------------------------------------------------------------------------------------------
track  | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
score  | Series | 1      | [3]
visits | Series | 1      | [25]
========================================================================================================================
```
<!-- /example -->

### Example 5

An error: a point must lie between 0 and 1.

<!-- example: scribble/reference/registry/percentiles_5.cpp -->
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
    std::cout << data.percentiles({1.5}) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "percentiles: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
percentiles: Registry::percentiles: points must be in [0, 1]
```
<!-- /example -->

### Example 6

An error: a registry declared without a value cannot be used.

<!-- example: scribble/reference/registry/percentiles_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;

int main() {
  const Registry data;
  try {
    std::cout << data.percentiles() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "percentiles: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
percentiles: Registry: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`describe`](describe.md): a summary table
- [`median`](median.md): the 50th percentile

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="payloads.html">
    <span class="label">Previous</span>
    <span class="title">payloads</span>
  </a>
  <a class="next-link" href="pivot.html">
    <span class="label">Next</span>
    <span class="title">pivot</span>
  </a>
</div>
