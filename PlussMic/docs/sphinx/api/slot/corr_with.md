<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 9f5f98aa370b -->

# Slot::corr_with

[Back to Slot API Reference](../../slot_api_reference)

## Signature

```cpp
pluss::scribble::SlotValue pluss::scribble::Slot::corr_with(const pluss::scribble::Slot& other, pluss::table::ShelfCorrMethod method = pluss::table::ShelfCorrMethod::Pearson, std::int64_t min_count = 1) const
pluss::scribble::SlotValue pluss::scribble::Slot::corr_with(const pluss::scribble::Slot& other, pluss::table::ShelfCorrMethod method, std::int64_t min_count, const pluss::scribble::Policy::Kinds& kinds) const
```

## What It Does

The correlation of two slots as a `SlotValue`: the number `corr` computes, with a missing value instead of NaN when there is no answer, and a `min_count` for how many pairs are needed. A slot that mixes numbers with other cells is refused unless a `Policy` names the number cells.

## Parameters

| Parameter | Meaning |
|---|---|
| `other` | The second slot. Positions are paired by label. |
| `method` | `pluss::table::ShelfCorrMethod::Pearson` (the default) measures how close the pairs are to a straight line; `Spearman` does the same on the order of the values; `KendallTau` counts pairs of positions that agree in direction. |
| `min_count` | The fewest pairs that give an answer. The default is 1. |
| `kinds` | Which cells of a mixed slot take part: `pluss::scribble::Policy::series_only`, `pluss::scribble::Policy::note_only`, `pluss::scribble::Policy::timeline_only` or `pluss::scribble::Policy::duration_only`. The other cells are left out. `pluss::scribble::Policy::strict`, the behaviour without this argument, refuses a mixed slot. |

## Returns

`SlotValue`, a single value. Read it with `to_dbl()`, `to_int()` or `to_str()`, or take the Pluss value with `as_series()`, `as_note()`, `as_timeline()` or `as_duration()`. No answer is a missing value: is_null() is true.

## Errors

Raises `pluss::Error` when either side is not numbers, when `min_count` is below 1, and when either slot was declared without a value.

## Practical Examples

### Example 1

The same coefficient as `corr`, held in a value.

<!-- example: scribble/reference/slot/corr_with_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto x = Slot(pluss::make_series({1.0, 2.0, 3.0, 4.0, 5.0}));
  const auto y = Slot(pluss::make_series({2.0, 4.0, 5.0, 4.0, 9.0}));
  std::cout << "Pearson: " << x.corr_with(y).to_dbl() << "\n";
  std::cout << "Spearman: " << x.corr_with(y, pluss::table::ShelfCorrMethod::Spearman).to_dbl() << "\n";
  std::cout << "Kendall: " << x.corr_with(y, pluss::table::ShelfCorrMethod::KendallTau).to_dbl() << "\n";
  return 0;
}
```

Output

```text
Pearson: 0.855186
Spearman: 0.820783
Kendall: 0.737865
```
<!-- /example -->

### Example 2

With fewer pairs than `min_count` there is no answer.

<!-- example: scribble/reference/slot/corr_with_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto x = Slot(pluss::make_series({1.0, 2.0, 3.0, 4.0, 5.0}));
  const auto y = Slot(pluss::make_series({2.0, 4.0, 5.0, 4.0, 9.0}));
  const auto enough = x.corr_with(y, pluss::table::ShelfCorrMethod::Pearson, 5);
  const auto short_of_pairs = x.corr_with(y, pluss::table::ShelfCorrMethod::Pearson, 6);
  std::cout << "5 asked: " << enough.to_dbl() << "\n";
  std::cout << "6 asked: " << (short_of_pairs.is_null() ? "NULL" : "a value") << "\n";
  return 0;
}
```

Output

```text
5 asked: 0.855186
6 asked: NULL
```
<!-- /example -->

### Example 3

A column that does not vary has no correlation, which is a missing value here and NaN in `corr`.

<!-- example: scribble/reference/slot/corr_with_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto x = Slot(pluss::make_series({1.0, 2.0, 3.0, 4.0, 5.0}));
  const auto flat = Slot(pluss::make_series({3.0, 3.0, 3.0, 3.0, 3.0}));
  const auto result = x.corr_with(flat);
  std::cout << "value: " << (result.is_null() ? "NULL" : "a value") << "\n";
  return 0;
}
```

Output

```text
value: NULL
```
<!-- /example -->

### Example 4

Missing values drop the pair.

<!-- example: scribble/reference/slot/corr_with_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto gaps = Slot(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}), pluss::make_series({true, false, true, true, false}));
  const auto y = Slot(pluss::make_series({2.0, 4.0, 5.0, 4.0, 9.0}));
  std::cout << "corr: " << gaps.corr_with(y).to_dbl() << "\n";
  return 0;
}
```

Output

```text
corr: 0.142857
```
<!-- /example -->

### Example 5

Errors: text has no numbers, and `min_count` must be at least 1.

<!-- example: scribble/reference/slot/corr_with_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto x = Slot(pluss::make_series({1.0, 2.0, 3.0, 4.0, 5.0}));
  const auto y = Slot(pluss::make_series({2.0, 4.0, 5.0, 4.0, 9.0}));
  const auto words = Slot(pluss::make_note({"pear", "apple", "fig"}));
  try {
    std::cout << "corr: " << words.corr_with(words).to_dbl() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "text: " << e.message() << "\n";
  }
  try {
    std::cout << "corr: " << x.corr_with(y, pluss::table::ShelfCorrMethod::Pearson, 0).to_dbl() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "min_count: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
corr: text: Slot::corr_with: every non-null cell must be numeric Series
corr: min_count: Slot::corr_with: min_count must be >= 1
```
<!-- /example -->

### Example 6

Mixed slots pair their number cells.

<!-- example: scribble/reference/slot/corr_with_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto x = Slot::mix({1.0, "a", 2.0, 3.0, 4.0});
  const auto y = Slot::mix({2.0, "b", 4.0, 5.0, 4.0});
  std::cout << "corr: " << x.corr_with(y, pluss::table::ShelfCorrMethod::Pearson, 1, pluss::scribble::Policy::series_only).to_dbl() << "\n";
  try {
    std::cout << "corr: " << x.corr_with(y).to_dbl() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "without a policy: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
corr: 0.718185
corr: without a policy: Slot::corr_with: every non-null cell must be numeric Series (pass pluss::scribble::Policy::series_only to use only the number cells of a mixed Slot)
```
<!-- /example -->

### Example 7

An error: a slot declared without a value has nothing to work on.

<!-- example: scribble/reference/slot/corr_with_7.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  Slot nothing;
  try {
    std::cout << "corr: " << nothing.corr_with(nothing).to_dbl() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "corr_with: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
corr: corr_with: Slot: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`corr`](corr.md): the plain number
- [`covar`](covar.md): covariance
- [`var`](var.md): spread of one column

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
