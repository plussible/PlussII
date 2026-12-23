<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: ab61dee257a4 -->

# Slot::cummax

[Back to Slot API Reference](../../slot_api_reference)

## Signature

```cpp
pluss::scribble::Slot pluss::scribble::Slot::cummax(bool skip_nulls = true) const
pluss::scribble::Slot pluss::scribble::Slot::cummax(bool skip_nulls, const pluss::scribble::Policy::Kinds& kinds) const
```

## What It Does

A new slot of the same length in which every position holds the largest value seen up to and including it. Use `scan` to choose the statistic as a value, and `max` for the final result only. A slot that mixes numbers with other cells is refused unless a `Policy` names the number cells.

## Parameters

| Parameter | Meaning |
|---|---|
| `skip_nulls` | True (the default) keeps a missing position missing and continues after it. False makes every position from the first missing one on missing. |
| `kinds` | Which cells of a mixed slot take part: `pluss::scribble::Policy::series_only`, `pluss::scribble::Policy::note_only`, `pluss::scribble::Policy::timeline_only` or `pluss::scribble::Policy::duration_only`. The other cells are left out. `pluss::scribble::Policy::strict`, the behaviour without this argument, refuses a mixed slot. |

## Returns

A new `Slot` of numbers with the same length and labels. Cells that a `Policy` leaves out are unchanged.

## Errors

Raises `pluss::Error` when the slot holds text, times or durations and when the slot was declared without a value.

## Practical Examples

### Example 1

Each position holds the largest so far.

<!-- example: scribble/reference/slot/cummax_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  std::cout << data.cummax();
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

### Example 2

By default a missing position stays missing and the running result carries on after it. With `skip_nulls` false, everything from the first missing position on is missing.

<!-- example: scribble/reference/slot/cummax_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto gaps = Slot(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}), pluss::make_series({true, false, true, true, false}));
  std::cout << gaps.cummax();
  std::cout << gaps.cummax(false);
  return 0;
}
```

Output

```text
0  3
1  NULL
2  4
3  4
4  NULL
ptype: Series
0  3
1  NULL
2  NULL
3  NULL
4  NULL
ptype: Series
```
<!-- /example -->

### Example 3

Integers stay whole numbers, and true and false values count as 1 and 0.

<!-- example: scribble/reference/slot/cummax_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto counts = Slot(pluss::make_series(std::vector<std::int64_t>{3, 1, 4}, {3}));
  const auto flags = Slot(pluss::make_series({true, false, true}));
  std::cout << counts.cummax();
  std::cout << flags.cummax();
  return 0;
}
```

Output

```text
0  3
1  3
2  4
ptype: Series
0  1
1  1
2  1
ptype: Series
```
<!-- /example -->

### Example 4

A NaN is a value and stays in the running result.

<!-- example: scribble/reference/slot/cummax_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>
#include <limits>

using pluss::scribble::Slot;

int main() {
  const double nan = std::numeric_limits<double>::quiet_NaN();
  const auto data = Slot(pluss::make_series({3.0, nan, 4.0}));
  std::cout << data.cummax();
  return 0;
}
```

Output

```text
0  3
1  NaN
2  NaN
ptype: Series
```
<!-- /example -->

### Example 5

An error: text, times and durations have no running result.

<!-- example: scribble/reference/slot/cummax_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto words = Slot(pluss::make_note({"pear", "apple", "fig"}));
  try {
    std::cout << words.cummax();
  } catch (const pluss::Error& e) {
    std::cout << "text: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
text: Slot::cummax: every non-null cell must be numeric Series
```
<!-- /example -->

### Example 6

A mixed slot accumulates its number cells; the other cells stay as they are.

<!-- example: scribble/reference/slot/cummax_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto mixed = Slot::mix({3.0, "pear", 4.0, pluss::series::null, "apple", 5.0});
  std::cout << mixed.cummax(true, pluss::scribble::Policy::series_only);
  try {
    std::cout << mixed.cummax();
  } catch (const pluss::Error& e) {
    std::cout << "without a policy: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
0  3
1  pear
2  4
3  NULL
4  apple
5  5
ptype: Mixed (Series, Note)
without a policy: Slot::cummax: every non-null cell must be numeric Series (pass pluss::scribble::Policy::series_only to use only the number cells of a mixed Slot)
```
<!-- /example -->

### Example 7

An error: a slot declared without a value has nothing to work on.

<!-- example: scribble/reference/slot/cummax_7.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  Slot nothing;
  try {
    std::cout << nothing.cummax();
  } catch (const pluss::Error& e) {
    std::cout << "cummax: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
cummax: Slot: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`cumsum`](cumsum.md): another running result
- [`cumprod`](cumprod.md): another running result
- [`cummin`](cummin.md): another running result
- [`scan`](scan.md): choose the statistic
- [`max`](max.md): the final result only

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="csmin.html">
    <span class="label">Previous</span>
    <span class="title">csmin</span>
  </a>
  <a class="next-link" href="cummin.html">
    <span class="label">Next</span>
    <span class="title">cummin</span>
  </a>
</div>
