<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 20dc282a4617 -->

# Registry::bucketize

[Back to Registry API Reference](../../registry_api_reference)

## Signature

```cpp
pluss::scribble::Registry pluss::scribble::Registry::bucketize(pluss::msharp::RangeView::Double bins, pluss::msharp::RangeView::Int labels = {}, bool right = true, bool include_lowest = true, const std::optional<pluss::scribble::Policy::Kinds>& kinds = std::nullopt) const
pluss::scribble::Registry pluss::scribble::Registry::bucketize(std::string_view field, pluss::msharp::RangeView::Double bins, pluss::msharp::RangeView::Int labels = {}, bool right = true, bool include_lowest = true, const std::optional<pluss::scribble::Policy::Kinds>& kinds = std::nullopt) const
pluss::scribble::Registry pluss::scribble::Registry::bucketize(pluss::msharp::RangeView::Of<std::string_view> fields, pluss::msharp::RangeView::Double bins, pluss::msharp::RangeView::Int labels = {}, bool right = true, bool include_lowest = true, const std::optional<pluss::scribble::Policy::Kinds>& kinds = std::nullopt) const
```

## What It Does

Replaces numbers by the index (or the label) of the bin they fall in. Bins are given by their edges.

## Parameters

| Parameter | Meaning |
|---|---|
| `field / fields` | The track or tracks to replace; without it every numeric track. |
| `bins` | The bin edges, in increasing order; `n` edges make `n - 1` bins. |
| `labels` | One label per bin; default the bin numbers from 0. |
| `right` | True (default): a bin includes its right edge; false its left edge. |
| `include_lowest` | True (default): the lowest edge belongs to the first bin. |

## Returns

A new `Registry`. Tracks that are not numbers are left as they are.

## Errors

Raises `pluss::Error` when the registry was declared without a value.

## Practical Examples

### Example 1

Every numeric track is replaced by the number of its bin; the bins are `(0,5]`, `(5,10]` and `(10,15]`.

<!-- example: scribble/reference/registry/bucketize_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"v", Slot(pluss::make_series({1.0, 5.0, 9.0, 12.0}))},
      {"w", Slot(pluss::make_series({2.0, 4.0, 6.0, 8.0}))},
  });
  std::cout << data.bucketize({0.0, 5.0, 10.0, 15.0}) << "\n";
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
v     | Series | 4      | [0, 0, 1, 2]
w     | Series | 4      | [0, 0, 1, 1]
========================================================================================================================
```
<!-- /example -->

### Example 2

Only one track is replaced.

<!-- example: scribble/reference/registry/bucketize_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"v", Slot(pluss::make_series({1.0, 5.0, 9.0, 12.0}))},
      {"w", Slot(pluss::make_series({2.0, 4.0, 6.0, 8.0}))},
  });
  std::cout << data.bucketize("v", {0.0, 5.0, 10.0, 15.0}) << "\n";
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
v     | Series | 4      | [0, 0, 1, 2]
w     | Series | 4      | [2, 4, 6, 8]
========================================================================================================================
```
<!-- /example -->

### Example 3

Several tracks.

<!-- example: scribble/reference/registry/bucketize_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"v", Slot(pluss::make_series({1.0, 5.0, 9.0, 12.0}))},
      {"w", Slot(pluss::make_series({2.0, 4.0, 6.0, 8.0}))},
  });
  const std::vector<std::string_view> chosen = {"v", "w"};
  std::cout << data.bucketize(chosen, {0.0, 5.0, 10.0, 15.0}) << "\n";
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
v     | Series | 4      | [0, 0, 1, 2]
w     | Series | 4      | [0, 0, 1, 1]
========================================================================================================================
```
<!-- /example -->

### Example 4

Give each bin a label instead of its number.

<!-- example: scribble/reference/registry/bucketize_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"v", Slot(pluss::make_series({1.0, 5.0, 9.0, 12.0}))},
      {"w", Slot(pluss::make_series({2.0, 4.0, 6.0, 8.0}))},
  });
  std::cout << data.bucketize("v", {0.0, 5.0, 10.0, 15.0}, {10, 20, 30}) << "\n";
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
v     | Series | 4      | [10, 10, 20, 30]
w     | Series | 4      | [2, 4, 6, 8]
========================================================================================================================
```
<!-- /example -->

### Example 5

With `right` false the bins are closed on the left.

<!-- example: scribble/reference/registry/bucketize_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"v", Slot(pluss::make_series({1.0, 5.0, 9.0, 12.0}))},
      {"w", Slot(pluss::make_series({2.0, 4.0, 6.0, 8.0}))},
  });
  std::cout << data.bucketize("v", {0.0, 5.0, 10.0, 15.0}, {}, false, false) << "\n";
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
v     | Series | 4      | [0, 1, 1, 2]
w     | Series | 4      | [2, 4, 6, 8]
========================================================================================================================
```
<!-- /example -->

### Example 6

With `include_lowest` the first bin also holds its lower edge: 0 falls in the first bin.

<!-- example: scribble/reference/registry/bucketize_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"v", Slot(pluss::make_series({0.0, 5.0, 10.0}))},
  });
  std::cout << data.bucketize("v", {0.0, 5.0, 10.0, 15.0}, {}, true, true) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=1
states=3
------------------------------------------------------------------------------------------------------------------------
track | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
v     | Series | 3      | [0, 0, 1]
========================================================================================================================
```
<!-- /example -->

### Example 7

Values outside every bin become missing.

<!-- example: scribble/reference/registry/bucketize_7.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"v", Slot(pluss::make_series({1.0, 5.0, 9.0, 12.0}))},
      {"w", Slot(pluss::make_series({2.0, 4.0, 6.0, 8.0}))},
  });
  std::cout << data.bucketize("v", {2.0, 6.0}) << "\n";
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
v     | Series | 4      | [NULL, 0, NULL, NULL]
w     | Series | 4      | [2, 4, 6, 8]
========================================================================================================================
```
<!-- /example -->

### Example 8

An error: the labels must number one fewer than the bin edges.

<!-- example: scribble/reference/registry/bucketize_8.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"v", Slot(pluss::make_series({1.0, 5.0, 9.0, 12.0}))},
      {"w", Slot(pluss::make_series({2.0, 4.0, 6.0, 8.0}))},
  });
  try {
    std::cout << data.bucketize({0.0, 5.0, 10.0}, {1}) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "bucketize: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
bucketize: Registry::bucketize: labels size must equal bins.size() - 1
```
<!-- /example -->

### Example 9

An error: a registry declared without a value cannot be used.

<!-- example: scribble/reference/registry/bucketize_9.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;

int main() {
  Registry none;
  try {
    (void)none.bucketize({0.0, 5.0, 10.0, 15.0});
  } catch (const pluss::Error& e) {
    std::cout << "bucketize: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
bucketize: Registry::bucketize: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`freq`](freq.md): count the values of a bin
- [`encode`](encode.md): turn bin labels into indicator tracks

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="bottom.html">
    <span class="label">Previous</span>
    <span class="title">bottom</span>
  </a>
  <a class="next-link" href="cache_stats.html">
    <span class="label">Next</span>
    <span class="title">cache_stats</span>
  </a>
</div>
