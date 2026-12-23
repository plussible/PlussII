<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: d1b46ff9fd4d -->

# Slot::corr

[Back to Slot API Reference](../../slot_api_reference)

## Signature

```cpp
double pluss::scribble::Slot::corr(const pluss::scribble::Slot& other, pluss::table::ShelfCorrMethod method = pluss::table::ShelfCorrMethod::Pearson) const
double pluss::scribble::Slot::corr(const pluss::scribble::Slot& other, pluss::table::ShelfCorrMethod method, const pluss::scribble::Policy::Kinds& kinds) const
```

## What It Does

How strongly two slots of numbers move together, from -1 (one rises as the other falls) to 1 (they rise together). `corr_with` gives the same number as a value that can be missing, and `covar` is the unscaled form. A slot that mixes numbers with other cells is refused unless a `Policy` names the number cells.

## Parameters

| Parameter | Meaning |
|---|---|
| `other` | The second slot. Positions are paired by label. |
| `method` | `pluss::table::ShelfCorrMethod::Pearson` (the default) measures how close the pairs are to a straight line; `Spearman` does the same on the order of the values; `KendallTau` counts pairs of positions that agree in direction. |
| `kinds` | Which cells of a mixed slot take part: `pluss::scribble::Policy::series_only`, `pluss::scribble::Policy::note_only`, `pluss::scribble::Policy::timeline_only` or `pluss::scribble::Policy::duration_only`. The other cells are left out. `pluss::scribble::Policy::strict`, the behaviour without this argument, refuses a mixed slot. |

## Returns

A `double`, or NaN when there are fewer than two pairs or a column does not vary.

## Errors

Raises `pluss::Error` when either side is not numbers and when either slot was declared without a value.

## Practical Examples

### Example 1

Three ways to measure how two columns move together.

<!-- example: scribble/reference/slot/corr_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto x = Slot(pluss::make_series({1.0, 2.0, 3.0, 4.0, 5.0}));
  const auto y = Slot(pluss::make_series({2.0, 4.0, 5.0, 4.0, 9.0}));
  std::cout << "Pearson: " << x.corr(y) << "\n";
  std::cout << "Spearman: " << x.corr(y, pluss::table::ShelfCorrMethod::Spearman) << "\n";
  std::cout << "Kendall: " << x.corr(y, pluss::table::ShelfCorrMethod::KendallTau) << "\n";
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

A position with a missing value or a NaN on either side is left out.

<!-- example: scribble/reference/slot/corr_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>
#include <limits>

using pluss::scribble::Slot;

int main() {
  const double nan = std::numeric_limits<double>::quiet_NaN();
  const auto x = Slot(pluss::make_series({1.0, 2.0, nan, 4.0, 5.0}), pluss::make_series({true, true, true, false, true}));
  const auto y = Slot(pluss::make_series({2.0, 4.0, 5.0, 4.0, 9.0}));
  std::cout << "corr: " << x.corr(y) << "\n";
  return 0;
}
```

Output

```text
corr: 0.99926
```
<!-- /example -->

### Example 3

The two are paired by position label, so a shorter column pairs with the start of a longer one.

<!-- example: scribble/reference/slot/corr_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto x = Slot(pluss::make_series({1.0, 2.0, 3.0, 4.0, 5.0}));
  const auto y = Slot(pluss::make_series({2.0, 4.0, 5.0}));
  std::cout << "corr: " << x.corr(y) << "\n";
  return 0;
}
```

Output

```text
corr: 0.981981
```
<!-- /example -->

### Example 4

Fewer than two pairs give NaN.

<!-- example: scribble/reference/slot/corr_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto x = Slot(pluss::make_series({1.0}));
  std::cout << "corr: " << x.corr(x) << "\n";
  return 0;
}
```

Output

```text
corr: nan
```
<!-- /example -->

### Example 5

An error: text has no numbers.

<!-- example: scribble/reference/slot/corr_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto words = Slot(pluss::make_note({"pear", "apple", "fig"}));
  try {
    std::cout << "corr: " << words.corr(words) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "text: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
corr: text: Slot::corr: every non-null cell must be numeric Series
```
<!-- /example -->

### Example 6

Mixed slots pair their number cells.

<!-- example: scribble/reference/slot/corr_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto x = Slot::mix({1.0, "a", 2.0, 3.0, 4.0});
  const auto y = Slot::mix({2.0, "b", 4.0, 5.0, 4.0});
  std::cout << "corr: " << x.corr(y, pluss::table::ShelfCorrMethod::Pearson, pluss::scribble::Policy::series_only) << "\n";
  try {
    std::cout << "corr: " << x.corr(y) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "without a policy: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
corr: 0.718185
corr: without a policy: Slot::corr: every non-null cell must be numeric Series (pass pluss::scribble::Policy::series_only to use only the number cells of a mixed Slot)
```
<!-- /example -->

### Example 7

An error: a slot declared without a value has nothing to work on.

<!-- example: scribble/reference/slot/corr_7.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  Slot nothing;
  try {
    std::cout << "corr: " << nothing.corr(nothing) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "corr: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
corr: corr: Slot: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`corr_with`](corr_with.md): as a value that can be missing
- [`covar`](covar.md): covariance
- [`var`](var.md): spread of one column
- [`std`](std.md): spread of one column

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="concat.html">
    <span class="label">Previous</span>
    <span class="title">concat</span>
  </a>
  <a class="next-link" href="corr_with.html">
    <span class="label">Next</span>
    <span class="title">corr_with</span>
  </a>
</div>
