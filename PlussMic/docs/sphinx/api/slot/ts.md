<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: e96dd8c3c6de -->

# Slot::ts

[Back to Slot API Reference](../../slot_api_reference)

## Signature

```cpp
SlotTimeSeriesAccessor pluss::scribble::Slot::ts() const
SlotTimeSeriesAccessor pluss::scribble::Slot::ts(const pluss::scribble::Policy::Kinds& kinds) const
```

## What It Does

Opens the time-series accessor: differences, returns, lags and windows that follow the order of the values.

## Parameters

| Parameter | Meaning |
|---|---|
| `kinds` | Which cells of a mixed slot to work on, for example `pluss::scribble::Policy::series_only`. Without it a mixed slot raises. |

## Returns

A `pluss::scribble::SlotTimeSeriesAccessor`.

## Errors

Raises `pluss::Error` when a method is given an unusable argument or values it cannot work on.

## Practical Examples

### Example 1

Change from the value before.

<!-- example: scribble/reference/slot/ts_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  std::cout << data.ts().diff(1) << "\n";
  return 0;
}
```

Output

```text
0  NULL
1  -2
2  3
3  -3
4  4
ptype: Series
```
<!-- /example -->

### Example 2

Earlier and later values.

<!-- example: scribble/reference/slot/ts_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  std::cout << data.ts().lag(1) << "\n";
  std::cout << data.ts().lead(1) << "\n";
  return 0;
}
```

Output

```text
0  NULL
1  3
2  1
3  4
4  1
ptype: Series

0  1
1  4
2  1
3  5
4  NULL
ptype: Series
```
<!-- /example -->

### Example 3

A moving average over two values.

<!-- example: scribble/reference/slot/ts_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  std::cout << data.ts().rolling(2, pluss::table::WindowStatistic::Mean) << "\n";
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

### Example 4

Growth over everything so far.

<!-- example: scribble/reference/slot/ts_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  std::cout << data.ts().expanding(pluss::table::WindowStatistic::Sum) << "\n";
  return 0;
}
```

Output

```text
0  3
1  4
2  8
3  9
4  14
ptype: Series
```
<!-- /example -->

### Example 5

On a mixed slot, say which kind to work on; the other cells stay.

<!-- example: scribble/reference/slot/ts_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot::mix({1.5, "fig", 2.5});
  std::cout << data.ts(pluss::scribble::Policy::series_only).diff(1) << "\n";
  return 0;
}
```

Output

```text
0  NULL
1  fig
2  1
ptype: Mixed (Note, Series)
```
<!-- /example -->

### Example 6

An error: a window must be positive.

<!-- example: scribble/reference/slot/ts_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  try {
    std::cout << data.ts().rolling(0, pluss::table::WindowStatistic::Mean) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "ts: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
ts: Slot::moving: window must be > 0
```
<!-- /example -->

## See Also

- [`window`](window.md): a single window call
- [`shift`](shift.md): move values

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="truediv.html">
    <span class="label">Previous</span>
    <span class="title">truediv</span>
  </a>
  <a class="next-link" href="type_counts.html">
    <span class="label">Next</span>
    <span class="title">type_counts</span>
  </a>
</div>
