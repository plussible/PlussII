<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: ca1a71295d90 -->

# Slot::bucketize

[Back to Slot API Reference](../../slot_api_reference)

## Signature

```cpp
pluss::scribble::Slot pluss::scribble::Slot::bucketize(pluss::msharp::RangeView::Double bins, pluss::msharp::RangeView::Int labels =
pluss::scribble::Slot pluss::scribble::Slot::bucketize(pluss::msharp::RangeView::Double bins, pluss::msharp::RangeView::Int labels, bool right, bool include_lowest, const pluss::scribble::Policy::Kinds& kinds) const
```

## What It Does

Sorts numbers into intervals given by their edges. A value outside every interval is missing.

## Parameters

| Parameter | Meaning |
|---|---|
| `bins` | At least two edges, strictly increasing. |
| `labels` | One number per interval; without them 0, 1, 2 and so on. |
| `right` | True (default): each interval includes its right edge. False: its left edge. |
| `include_lowest` | True: the first interval also includes the first edge. |
| `kinds` | Which cells of a mixed slot to work on, for example `pluss::scribble::Policy::series_only`. Without it a mixed slot raises. |

## Returns

A new `Slot`. The original is unchanged.

## Errors

Raises `pluss::Error` for unusable edges or labels, and for values that are not numbers.

## Practical Examples

### Example 1

Which interval each value falls in, numbered from 0.

<!-- example: scribble/reference/slot/bucketize_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  std::cout << data.bucketize({0.0, 2.0, 4.0, 6.0}) << "\n";
  return 0;
}
```

Output

```text
0  1
1  0
2  1
3  0
4  2
ptype: Series
```
<!-- /example -->

### Example 2

Choose the numbers given to the intervals.

<!-- example: scribble/reference/slot/bucketize_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  std::cout << data.bucketize({0.0, 2.0, 4.0, 6.0}, {10, 20, 30}) << "\n";
  return 0;
}
```

Output

```text
0  20
1  10
2  20
3  10
4  30
ptype: Series
```
<!-- /example -->

### Example 3

Whether the right edge belongs to an interval, and whether the first edge is included.

<!-- example: scribble/reference/slot/bucketize_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({0.0, 2.0}));
  std::cout << data.bucketize({0.0, 2.0, 4.0, 6.0}, {}, false) << "\n";
  std::cout << data.bucketize({0.0, 2.0, 4.0, 6.0}, {}, true, true) << "\n";
  return 0;
}
```

Output

```text
0  0
1  1
ptype: Series

0  0
1  0
ptype: Series
```
<!-- /example -->

### Example 4

An error: the edges must increase.

<!-- example: scribble/reference/slot/bucketize_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  try {
    std::cout << data.bucketize({2.0, 1.0}) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "bucketize: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
bucketize: Slot::bucketize: bin edges must be strictly increasing
```
<!-- /example -->

### Example 5

On a mixed slot, say which kind to work on; the other cells stay.

<!-- example: scribble/reference/slot/bucketize_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot::mix({1.5, "fig", 2.5});
  std::cout << data.bucketize({0.0, 2.0, 4.0, 6.0}, {}, true, false, pluss::scribble::Policy::series_only) << "\n";
  return 0;
}
```

Output

```text
0  0
1  NULL
2  1
ptype: Series
```
<!-- /example -->

## See Also

- [`cast`](cast.md): change the kind
- [`select`](select.md): choose by condition

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="bounded.html">
    <span class="label">Previous</span>
    <span class="title">bounded</span>
  </a>
  <a class="next-link" href="cast.html">
    <span class="label">Next</span>
    <span class="title">cast</span>
  </a>
</div>
