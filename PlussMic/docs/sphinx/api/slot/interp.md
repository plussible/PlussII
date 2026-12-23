<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 9bc67ad7cc19 -->

# Slot::interp

[Back to Slot API Reference](../../slot_api_reference)

## Signature

```cpp
pluss::scribble::Slot pluss::scribble::Slot::interp(std::int64_t limit = -1) const
pluss::scribble::Slot pluss::scribble::Slot::interp(std::int64_t limit, const pluss::scribble::Policy::Kinds& kinds) const
```

## What It Does

Fills each run of missing numbers with values on a straight line between the number before the run and the number after it, and returns the result. Use it for measurements that change smoothly. The line is drawn by position, one step per position, whatever the numbers are. A run at the start or the end of the slot has a number on one side only and stays missing. NaN and the infinities are values and are not filled. A slot that mixes kinds is refused unless `pluss::scribble::Policy::series_only` names the number cells.

## Parameters

| Parameter | Meaning |
|---|---|
| `limit` | How many consecutive missing positions of one gap may be filled, counted from the start of the gap. `-1` (the default) has no limit and `0` fills nothing. Any other negative value raises. |
| `kinds` | Which cells of a mixed slot are interpolated: `pluss::scribble::Policy::series_only` for the numbers. |

## Returns

A new `Slot` of the same length.

## Errors

Raises `pluss::Error` when the slot holds text, times or durations, when `limit` is below -1, and when the slot was declared without a value. It also raises when a slot mixes numbers with other cells and no `Policy` names the number cells.

## Practical Examples

### Example 1

The gaps between two numbers are filled on a straight line by position; a gap at the start or the end has no second number to aim at and stays missing.

<!-- example: scribble/reference/slot/interp_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({1.0, 2.0, 3.0, 4.0, 5.0, 6.0}), pluss::make_series({false, true, false, false, true, false}));
  std::cout << data.interp().tabelize().to_string() << "\n";
  return 0;
}
```

Output

```text
0  NULL
1  2
2  3
3  4
4  5
5  NULL
ptype: Series
```
<!-- /example -->

### Example 2

`limit` caps how many positions of one gap are filled, counted from its start; here two of the three.

<!-- example: scribble/reference/slot/interp_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({1.0, 2.0, 3.0, 4.0, 5.0}), pluss::make_series({true, false, false, false, true}));
  std::cout << data.interp(2).tabelize().to_string() << "\n";
  return 0;
}
```

Output

```text
0  1
1  2
2  3
3  NULL
4  5
ptype: Series
```
<!-- /example -->

### Example 3

Whatever the two numbers are, the gap between them is divided into equal steps.

<!-- example: scribble/reference/slot/interp_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({10.0, 0.0, 0.0, 40.0}), pluss::make_series({true, false, false, true}));
  std::cout << data.interp().tabelize().to_string() << "\n";
  return 0;
}
```

Output

```text
0  10
1  20
2  30
3  40
ptype: Series
```
<!-- /example -->

### Example 4

Nothing missing gives the same values back.

<!-- example: scribble/reference/slot/interp_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({1.0, 2.0, 3.0}));
  std::cout << data.interp().tabelize().to_string() << "\n";
  return 0;
}
```

Output

```text
0  1
1  2
2  3
ptype: Series
```
<!-- /example -->

### Example 5

An error: only numbers can be interpolated.

<!-- example: scribble/reference/slot/interp_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto words = Slot(pluss::make_note({"apple", "pear", "fig", "kiwi"}), pluss::make_series({true, false, true, false}));
  try {
    std::cout << words.interp().tabelize().to_string() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "interp: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
interp: Slot::interp: every non-null cell must be numeric Series
```
<!-- /example -->

### Example 6

An error: `limit` below -1 is not a count.

<!-- example: scribble/reference/slot/interp_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({1.0, 2.0, 3.0}), pluss::make_series({true, false, true}));
  try {
    std::cout << data.interp(-5).tabelize().to_string() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "interp: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
interp: Slot::interp: limit must be -1 or >= 0
```
<!-- /example -->

### Example 7

`Policy::series_only` interpolates the number cells of a mixed slot. The text cell is skipped, so the steps are counted among the number cells only.

<!-- example: scribble/reference/slot/interp_7.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto mixed = Slot::mix({1.0, pluss::series::null, 3.0, "pear", pluss::series::null, 9.0});
  std::cout << mixed.interp(-1, pluss::scribble::Policy::series_only);
  return 0;
}
```

Output

```text
0  1
1  2
2  3
3  pear
4  6
5  9
ptype: Mixed (Series, Note)
```
<!-- /example -->

### Example 8

A mixed slot without a choice of cells is refused.

<!-- example: scribble/reference/slot/interp_8.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto mixed = Slot::mix({1.5, "pear", 9.0});
  try {
    std::cout << mixed.interp().tabelize().to_string() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "interp: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
interp: Slot::interp: every non-null cell must be numeric Series (pass pluss::scribble::Policy::series_only to use only the number cells of a mixed Slot)
```
<!-- /example -->

## See Also

- [`ffill`](ffill.md): carry the previous value forward
- [`bfill`](bfill.md): carry the next value backward
- [`fillnull`](fillnull.md): fill with one fixed value
- [`dropnull`](dropnull.md): remove the gaps

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="info_string.html">
    <span class="label">Previous</span>
    <span class="title">info_string</span>
  </a>
  <a class="next-link" href="invalid.html">
    <span class="label">Next</span>
    <span class="title">invalid</span>
  </a>
</div>
