<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: c20378e6af12 -->

# Slot::weigh

[Back to Slot API Reference](../../slot_api_reference)

## Signature

```cpp
pluss::scribble::Slot pluss::scribble::Slot::weigh(pluss::msharp::RangeView::Double weights, pluss::table::WindowStatistic statistic = pluss::table::WindowStatistic::Mean, std::int64_t min_count = 1) const
pluss::scribble::Slot pluss::scribble::Slot::weigh(pluss::msharp::RangeView::Double weights, pluss::table::WindowStatistic statistic, std::int64_t min_count, const pluss::scribble::Policy::Kinds& kinds) const
```

## What It Does

Moves a window of fixed weights along the values.

## Parameters

| Parameter | Meaning |
|---|---|
| `weights` | One weight per position of the window; the last belongs to the current value. |
| `statistic` | What to compute; `Mean` by default. |
| `min_count` | How many values a window needs before it gives a result. |
| `kinds` | Which cells of a mixed slot to work on, for example `pluss::scribble::Policy::series_only`. Without it a mixed slot raises. |

## Returns

A new `Slot`. The original is unchanged.

## Errors

Raises `pluss::Error` for empty weights, an impossible `min_count`, or values that are not numbers.

## Practical Examples

### Example 1

A weighted average of each value and the one before.

<!-- example: scribble/reference/slot/weigh_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  std::cout << data.weigh({1.0, 3.0}) << "\n";
  return 0;
}
```

Output

```text
0  3
1  1.5
2  3.25
3  1.75
4  4
ptype: Series
```
<!-- /example -->

### Example 2

A weighted sum instead.

<!-- example: scribble/reference/slot/weigh_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  std::cout << data.weigh({1.0, 3.0}, pluss::table::WindowStatistic::Sum) << "\n";
  return 0;
}
```

Output

```text
0  9
1  6
2  13
3  7
4  16
ptype: Series
```
<!-- /example -->

### Example 3

Ask for fewer values than weights at the start.

<!-- example: scribble/reference/slot/weigh_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  std::cout << data.weigh({1.0, 3.0}, pluss::table::WindowStatistic::Mean, 2) << "\n";
  return 0;
}
```

Output

```text
0  NULL
1  1.5
2  3.25
3  1.75
4  4
ptype: Series
```
<!-- /example -->

### Example 4

An error: weights are needed.

<!-- example: scribble/reference/slot/weigh_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  try {
    std::cout << data.weigh({}) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "weigh: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
weigh: Slot::weigh: weights cannot be empty
```
<!-- /example -->

### Example 5

On a mixed slot, say which kind to work on; the other cells stay.

<!-- example: scribble/reference/slot/weigh_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot::mix({1.5, "fig", 2.5});
  std::cout << data.weigh({1.0, 1.0}, pluss::table::WindowStatistic::Mean, 1, pluss::scribble::Policy::series_only) << "\n";
  return 0;
}
```

Output

```text
0  1.5
1  fig
2  2
ptype: Mixed (Series, Note)
```
<!-- /example -->

## See Also

- [`window`](window.md): unweighted windows
- [`bounded`](bounded.md): windows of any shape

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="view.html">
    <span class="label">Previous</span>
    <span class="title">view</span>
  </a>
  <a class="next-link" href="window.html">
    <span class="label">Next</span>
    <span class="title">window</span>
  </a>
</div>
