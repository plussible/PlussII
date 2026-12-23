<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 9d03a2e433a2 -->

# Slot::percentiles

[Back to Slot API Reference](../../slot_api_reference)

## Signature

```cpp
pluss::scribble::Slot pluss::scribble::Slot::percentiles(pluss::msharp::RangeView::Double points =
pluss::scribble::Slot pluss::scribble::Slot::percentiles(pluss::msharp::RangeView::Double points, std::int64_t min_count, const pluss::scribble::Policy::Kinds& kinds) const
```

## What It Does

The values below which a given share of the present values lie, found by interpolating between the two nearest. 0.5 is the median. A slot that mixes numbers with other cells is refused unless a `Policy` names the number cells.

## Parameters

| Parameter | Meaning |
|---|---|
| `points` | The shares wanted, each from 0 to 1. The default is 0.25, 0.5 and 0.75. |
| `min_count` | The fewest present values that give answers; with fewer, every answer is missing. The default is 0. |
| `kinds` | Which cells of a mixed slot take part: `pluss::scribble::Policy::series_only`, `pluss::scribble::Policy::note_only`, `pluss::scribble::Policy::timeline_only` or `pluss::scribble::Policy::duration_only`. The other cells are left out. `pluss::scribble::Policy::strict`, the behaviour without this argument, refuses a mixed slot. |

## Returns

A new `Slot` of floating numbers, one for each point, in the order of the points.

## Errors

Raises `pluss::Error` for a point outside 0 to 1, for no points, for a negative `min_count`, when the slot holds text, times or durations, and when the slot was declared without a value.

## Practical Examples

### Example 1

The quartiles are the default.

<!-- example: scribble/reference/slot/percentiles_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  std::cout << data.percentiles();
  return 0;
}
```

Output

```text
0  1
1  3
2  4
ptype: Series
```
<!-- /example -->

### Example 2

Any points from 0 to 1, in the order given.

<!-- example: scribble/reference/slot/percentiles_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  std::cout << data.percentiles({1.0, 0.0, 0.9});
  return 0;
}
```

Output

```text
0  5
1  1
2  4.6
ptype: Series
```
<!-- /example -->

### Example 3

Missing values are skipped. `min_count` sets the fewest values that give answers.

<!-- example: scribble/reference/slot/percentiles_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto gaps = Slot(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}), pluss::make_series({true, false, true, true, false}));
  std::cout << gaps.percentiles({0.5});
  std::cout << gaps.percentiles({0.5}, 4);
  return 0;
}
```

Output

```text
0  3
ptype: Series
0  NULL
ptype: Null
```
<!-- /example -->

### Example 4

Integers interpolate to fractions.

<!-- example: scribble/reference/slot/percentiles_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto counts = Slot(pluss::make_series(std::vector<std::int64_t>{3, 1, 4}, {3}));
  std::cout << counts.percentiles({0.5, 0.75});
  return 0;
}
```

Output

```text
0  3
1  3.5
ptype: Series
```
<!-- /example -->

### Example 5

Errors: a point outside 0 to 1, no points, and text.

<!-- example: scribble/reference/slot/percentiles_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  const auto words = Slot(pluss::make_note({"pear", "apple", "fig"}));
  try {
    std::cout << data.percentiles({1.5});
  } catch (const pluss::Error& e) {
    std::cout << "point: " << e.message() << "\n";
  }
  try {
    std::cout << data.percentiles({});
  } catch (const pluss::Error& e) {
    std::cout << "no points: " << e.message() << "\n";
  }
  try {
    std::cout << words.percentiles();
  } catch (const pluss::Error& e) {
    std::cout << "text: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
point: Slot::percentiles: points must be in [0, 1]
no points: Slot::percentiles: expected at least one point
text: Slot::percentiles: every non-null cell must be numeric Series
```
<!-- /example -->

### Example 6

A mixed slot uses its number cells with `Policy::series_only`.

<!-- example: scribble/reference/slot/percentiles_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto mixed = Slot::mix({3.0, "pear", 4.0, pluss::series::null, "apple", 5.0});
  std::cout << mixed.percentiles({0.5}, 0, pluss::scribble::Policy::series_only);
  try {
    std::cout << mixed.percentiles();
  } catch (const pluss::Error& e) {
    std::cout << "without a policy: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
0  4
ptype: Series
without a policy: Slot::percentiles: every non-null cell must be numeric Series (pass pluss::scribble::Policy::series_only to use only the number cells of a mixed Slot)
```
<!-- /example -->

### Example 7

An error: a slot declared without a value has nothing to work on.

<!-- example: scribble/reference/slot/percentiles_7.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  Slot nothing;
  try {
    std::cout << nothing.percentiles();
  } catch (const pluss::Error& e) {
    std::cout << "percentiles: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
percentiles: Slot: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`median`](median.md): the 0.5 point
- [`min`](min.md): the 0 point
- [`max`](max.md): the 1 point
- [`describe`](describe.md): a summary table
- [`rank`](rank.md): the place of each value

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="nt.html">
    <span class="label">Previous</span>
    <span class="title">nt</span>
  </a>
  <a class="next-link" href="plot.html">
    <span class="label">Next</span>
    <span class="title">plot</span>
  </a>
</div>
