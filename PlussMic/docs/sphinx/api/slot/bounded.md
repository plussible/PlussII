<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: e0de59823a19 -->

# Slot::bounded

[Back to Slot API Reference](../../slot_api_reference)

## Signature

```cpp
pluss::scribble::Slot pluss::scribble::Slot::bounded(const pluss::table::WindowBoundsFn& bounds, pluss::table::WindowStatistic statistic = pluss::table::WindowStatistic::Mean, const pluss::table::WindowOptions& options =
pluss::scribble::Slot pluss::scribble::Slot::bounded(const pluss::table::WindowBoundsFn& bounds, pluss::table::WindowStatistic statistic, const pluss::table::WindowOptions& options, const pluss::scribble::Policy::Kinds& kinds) const
```

## What It Does

Computes a statistic over windows whose limits you supply: a function gives, for every position, where its window starts and where it stops.

## Parameters

| Parameter | Meaning |
|---|---|
| `bounds` | Returns two lists, the first position and one past the last position of each window. |
| `statistic` | What to compute; `Mean` by default. |
| `options` | `pluss::table::WindowOptions`; `min_count` is the number of values a window needs. |
| `kinds` | Which cells of a mixed slot to work on, for example `pluss::scribble::Policy::series_only`. Without it a mixed slot raises. |

## Returns

A new `Slot`. The original is unchanged.

## Errors

Raises `pluss::Error` when the function is empty or its windows are impossible.

## Practical Examples

### Example 1

A window of the current value and the one before; the mean is the default.

<!-- example: scribble/reference/slot/bounded_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  const pluss::table::WindowBoundsFn last_two = [](std::int64_t size, const pluss::table::WindowOptions&) {
    std::vector<std::int64_t> starts, ends;
    for (std::int64_t i = 0; i < size; ++i) {
      starts.push_back(i > 0 ? i - 1 : 0);
      ends.push_back(i + 1);
    }
    return std::make_pair(starts, ends);
  };
  std::cout << data.bounded(last_two) << "\n";
  return 0;
}
```

Output

```text
0  3
1  2
2  2.5
3  2.5
4  3
ptype: Series
```
<!-- /example -->

### Example 2

Another statistic.

<!-- example: scribble/reference/slot/bounded_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  const pluss::table::WindowBoundsFn last_two = [](std::int64_t size, const pluss::table::WindowOptions&) {
    std::vector<std::int64_t> starts, ends;
    for (std::int64_t i = 0; i < size; ++i) {
      starts.push_back(i > 0 ? i - 1 : 0);
      ends.push_back(i + 1);
    }
    return std::make_pair(starts, ends);
  };
  std::cout << data.bounded(last_two, pluss::table::WindowStatistic::Maximum) << "\n";
  return 0;
}
```

Output

```text
0  3
1  3
2  4
3  4
4  5
ptype: Series
```
<!-- /example -->

### Example 3

Require two values before answering.

<!-- example: scribble/reference/slot/bounded_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  const pluss::table::WindowBoundsFn last_two = [](std::int64_t size, const pluss::table::WindowOptions&) {
    std::vector<std::int64_t> starts, ends;
    for (std::int64_t i = 0; i < size; ++i) {
      starts.push_back(i > 0 ? i - 1 : 0);
      ends.push_back(i + 1);
    }
    return std::make_pair(starts, ends);
  };
  pluss::table::WindowOptions options;
  options.min_count = 2;
  std::cout << data.bounded(last_two, pluss::table::WindowStatistic::Sum, options) << "\n";
  return 0;
}
```

Output

```text
0  NULL
1  4
2  5
3  5
4  6
ptype: Series
```
<!-- /example -->

### Example 4

An error: the function was never set.

<!-- example: scribble/reference/slot/bounded_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  const pluss::table::WindowBoundsFn none;
  try {
    std::cout << data.bounded(none) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "bounded: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
bounded: Slot::bounded: bounds callback is empty. Pass a function here, such as a lambda: [](const auto& x) { return ...; }.
```
<!-- /example -->

### Example 5

On a mixed slot, say which kind to work on; the other cells stay.

<!-- example: scribble/reference/slot/bounded_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot::mix({1.5, "fig", 2.5});
  const pluss::table::WindowBoundsFn last_two = [](std::int64_t size, const pluss::table::WindowOptions&) {
    std::vector<std::int64_t> starts, ends;
    for (std::int64_t i = 0; i < size; ++i) {
      starts.push_back(i > 0 ? i - 1 : 0);
      ends.push_back(i + 1);
    }
    return std::make_pair(starts, ends);
  };
  std::cout << data.bounded(last_two, pluss::table::WindowStatistic::Mean, pluss::table::WindowOptions{}, pluss::scribble::Policy::series_only) << "\n";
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

- [`window`](window.md): fixed windows
- [`weigh`](weigh.md): weighted windows

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="bottom.html">
    <span class="label">Previous</span>
    <span class="title">bottom</span>
  </a>
  <a class="next-link" href="bucketize.html">
    <span class="label">Next</span>
    <span class="title">bucketize</span>
  </a>
</div>
