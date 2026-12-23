<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 36aab4387c37 -->

# Registry::corr_with

[Back to Registry API Reference](../../registry_api_reference)

## Signature

```cpp
pluss::scribble::Slot pluss::scribble::Registry::corr_with(const pluss::scribble::Registry& other, pluss::table::ShelfCorrMethod method = pluss::table::ShelfCorrMethod::Pearson, std::int64_t min_count = 1) const
pluss::scribble::Slot pluss::scribble::Registry::corr_with(const pluss::scribble::Registry& other, pluss::table::ShelfCorrMethod method, std::int64_t min_count, const pluss::scribble::Policy::Kinds& kinds) const
pluss::scribble::Registry pluss::scribble::Registry::corr_with(pluss::msharp::RangeView::Of<pluss::scribble::Registry> others, pluss::table::ShelfCorrMethod method = pluss::table::ShelfCorrMethod::Pearson, std::int64_t min_count = 1) const
```

## What It Does

Correlates each track with the track of the same name in another registry, or in several.

## Parameters

| Parameter | Meaning |
|---|---|
| `other, others` | The registry, or registries, to correlate with; tracks are paired by name. |
| `method` | `Pearson` (default), `Spearman` or `KendallTau`. |
| `min_count` | How many pairs a correlation needs; fewer gives a missing value. Default 1. |

## Returns

A `Slot` with one correlation per shared track for one registry; for several, a `Registry` with one slot per other registry, named `frame_0`, `frame_1` and so on in the order given, as `DataFrame` names them.

## Errors

Raises `pluss::Error` when the registry was declared without a value.

## Practical Examples

### Example 1

Each track of this registry against the track of the same name in the other.

<!-- example: scribble/reference/registry/corr_with_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"a", Slot(pluss::make_series({1.0, 2.0, 3.0, 4.0, 5.0}))},
      {"b", Slot(pluss::make_series({2.0, 4.0, 5.0, 4.0, 5.0}))},
      {"c", Slot(pluss::make_series({5.0, 4.0, 3.0, 2.0, 1.0}))},
  });
  const auto other = Registry({
      {"a", Slot(pluss::make_series({1.0, 2.0, 3.0, 4.0, 5.0}))},
      {"b", Slot(pluss::make_series({5.0, 3.0, 4.0, 1.0, 2.0}))},
  });
  std::cout << data.corr_with(other) << "\n";
  return 0;
}
```

Output

```text
0  1
1  -0.5163977795
ptype: Series
```
<!-- /example -->

### Example 2

Rank correlation.

<!-- example: scribble/reference/registry/corr_with_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"a", Slot(pluss::make_series({1.0, 2.0, 3.0, 4.0, 5.0}))},
      {"b", Slot(pluss::make_series({2.0, 4.0, 5.0, 4.0, 5.0}))},
      {"c", Slot(pluss::make_series({5.0, 4.0, 3.0, 2.0, 1.0}))},
  });
  const auto other = Registry({
      {"a", Slot(pluss::make_series({1.0, 2.0, 3.0, 4.0, 5.0}))},
      {"b", Slot(pluss::make_series({5.0, 3.0, 4.0, 1.0, 2.0}))},
  });
  std::cout << data.corr_with(other, pluss::table::ShelfCorrMethod::Spearman) << "\n";
  return 0;
}
```

Output

```text
0  1
1  -0.316227766
ptype: Series
```
<!-- /example -->

### Example 3

`min_count` is how many pairs are needed for a result.

<!-- example: scribble/reference/registry/corr_with_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"a", Slot(pluss::make_series({1.0, 2.0, 3.0, 4.0, 5.0}))},
      {"b", Slot(pluss::make_series({2.0, 4.0, 5.0, 4.0, 5.0}))},
      {"c", Slot(pluss::make_series({5.0, 4.0, 3.0, 2.0, 1.0}))},
  });
  const auto other = Registry({
      {"a", Slot(pluss::make_series({1.0, 2.0, 3.0, 4.0, 5.0}))},
      {"b", Slot(pluss::make_series({5.0, 3.0, 4.0, 1.0, 2.0}))},
  });
  std::cout << data.corr_with(other, pluss::table::ShelfCorrMethod::Pearson, 6) << "\n";
  return 0;
}
```

Output

```text
0  NULL
1  NULL
ptype: Null
```
<!-- /example -->

### Example 4

Against several registries at once.

<!-- example: scribble/reference/registry/corr_with_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"a", Slot(pluss::make_series({1.0, 2.0, 3.0, 4.0, 5.0}))},
      {"b", Slot(pluss::make_series({2.0, 4.0, 5.0, 4.0, 5.0}))},
      {"c", Slot(pluss::make_series({5.0, 4.0, 3.0, 2.0, 1.0}))},
  });
  const auto other = Registry({
      {"a", Slot(pluss::make_series({1.0, 2.0, 3.0, 4.0, 5.0}))},
      {"b", Slot(pluss::make_series({5.0, 3.0, 4.0, 1.0, 2.0}))},
  });
  const std::vector<Registry> others = {other, other};
  std::cout << data.corr_with(others) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=2
states=2
------------------------------------------------------------------------------------------------------------------------
track   | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
frame_0 | Series | 2      | [1, -0.5163977795]
frame_1 | Series | 2      | [1, -0.5163977795]
========================================================================================================================
```
<!-- /example -->

### Example 5

An error: a registry declared without a value cannot be used.

<!-- example: scribble/reference/registry/corr_with_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;

int main() {
  const Registry data;
  try {
    std::cout << data.corr_with(data) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "corr_with: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
corr_with: Registry::corr_with: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`corr`](corr.md): within one registry
- [`covar`](covar.md): covariance

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="corr.html">
    <span class="label">Previous</span>
    <span class="title">corr</span>
  </a>
  <a class="next-link" href="count.html">
    <span class="label">Next</span>
    <span class="title">count</span>
  </a>
</div>
