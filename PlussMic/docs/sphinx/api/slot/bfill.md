<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: d38613292c75 -->

# Slot::bfill

[Back to Slot API Reference](../../slot_api_reference)

## Signature

```cpp
pluss::scribble::Slot pluss::scribble::Slot::bfill(std::int64_t limit = -1) const
```

## What It Does

Fills each missing value with the nearest value after it, and returns the result. Use it when the last known value stays true until a new one arrives, such as a price or a status. Positions after the last value have no value to copy and stay missing. The values that are copied are the ones already in the slot, so the kind never changes. NaN and the infinities count as values and are carried like any other value.

## Parameters

| Parameter | Meaning |
|---|---|
| `limit` | How many consecutive missing positions of one gap may be filled, counted from the value that is copied. `-1` (the default) has no limit, `0` fills nothing, and a gap longer than `limit` is filled for its first `limit` positions only. Any other negative value raises. |

## Returns

A new `Slot` of the same length and kind.

## Errors

Raises `pluss::Error` when `limit` is below -1, and when the slot was declared without a value.

## Practical Examples

### Example 1

Each missing position takes the nearest value after it. A gap after the last value has nothing to copy and stays missing.

<!-- example: scribble/reference/slot/bfill_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({1.0, 2.0, 3.0, 4.0, 5.0, 6.0}), pluss::make_series({true, false, false, true, false, true}));
  std::cout << data.bfill().tabelize().to_string() << "\n";
  return 0;
}
```

Output

```text
0  1
1  4
2  4
3  4
4  6
5  6
ptype: Series
```
<!-- /example -->

### Example 2

`limit` caps how many positions of one gap are filled; here at most one.

<!-- example: scribble/reference/slot/bfill_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({1.0, 2.0, 3.0, 4.0, 5.0, 6.0}), pluss::make_series({true, false, false, true, false, true}));
  std::cout << data.bfill(1).tabelize().to_string() << "\n";
  return 0;
}
```

Output

```text
0  1
1  NULL
2  4
3  4
4  6
5  6
ptype: Series
```
<!-- /example -->

### Example 3

`limit` of 0 fills nothing.

<!-- example: scribble/reference/slot/bfill_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({1.0, 2.0, 3.0, 4.0, 5.0, 6.0}), pluss::make_series({true, false, false, true, false, true}));
  std::cout << data.bfill(0).tabelize().to_string() << "\n";
  return 0;
}
```

Output

```text
0  1
1  NULL
2  NULL
3  4
4  NULL
5  6
ptype: Series
```
<!-- /example -->

### Example 4

Text, times and durations carry the same way.

<!-- example: scribble/reference/slot/bfill_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto words = Slot(pluss::make_note({"apple", "pear", "fig", "kiwi"}), pluss::make_series({true, false, true, false}));
  const auto times = Slot(pluss::make_timeline({"2025-01-01", "2025-02-01", "2025-03-01"}), pluss::make_series({true, false, true}));
  std::cout << words.bfill().tabelize().to_string() << "\n";
  std::cout << times.bfill().tabelize().to_string() << "\n";
  return 0;
}
```

Output

```text
0  apple
1  fig
2  fig
3  NULL
ptype: Note
0  2025-01-01
1  2025-03-01
2  2025-03-01
ptype: Timeline
```
<!-- /example -->

### Example 5

A slot that mixes kinds carries whatever cell is nearest, whatever its kind.

<!-- example: scribble/reference/slot/bfill_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto mixed = Slot::mix({1.5, "pear", pluss::series::null, 9.0, pluss::series::null});
  std::cout << mixed.bfill();
  return 0;
}
```

Output

```text
0  1.5
1  pear
2  9
3  9
4  NULL
ptype: Mixed (Series, Note)
```
<!-- /example -->

### Example 6

NaN is a value, not a gap: it is carried, never filled.

<!-- example: scribble/reference/slot/bfill_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>
#include <limits>

using pluss::scribble::Slot;

int main() {
  const double nan = std::numeric_limits<double>::quiet_NaN();
  const double inf = std::numeric_limits<double>::infinity();
  const auto data = Slot(pluss::make_series({1.0, nan, 3.0, 4.0}), pluss::make_series({true, true, false, true}));
  std::cout << data.bfill().tabelize().to_string() << "\n";
  return 0;
}
```

Output

```text
0  1
1  NaN
2  4
3  4
ptype: Series
```
<!-- /example -->

### Example 7

An error: `limit` below -1 is not a count.

<!-- example: scribble/reference/slot/bfill_7.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({1.0, 2.0, 3.0, 4.0, 5.0, 6.0}), pluss::make_series({true, false, false, true, false, true}));
  try {
    std::cout << data.bfill(-5).tabelize().to_string() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "bfill: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
bfill: Slot::bfill: limit must be -1 or >= 0
```
<!-- /example -->

## See Also

- [`ffill`](ffill.md): the same, in the other direction
- [`interp`](interp.md): interpolate numbers between neighbours
- [`fillnull`](fillnull.md): fill with one fixed value
- [`dropnull`](dropnull.md): remove the gaps

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="between.html">
    <span class="label">Previous</span>
    <span class="title">between</span>
  </a>
  <a class="next-link" href="bottom.html">
    <span class="label">Next</span>
    <span class="title">bottom</span>
  </a>
</div>
