<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 0ef31927287b -->

# Slot::covar

[Back to Slot API Reference](../../slot_api_reference)

## Signature

```cpp
pluss::scribble::SlotValue pluss::scribble::Slot::covar(const pluss::scribble::Slot& other, const pluss::table::StatisticOptions& options =
pluss::scribble::SlotValue pluss::scribble::Slot::covar(const pluss::scribble::Slot& other, const pluss::table::StatisticOptions& options, const pluss::scribble::Policy::Kinds& kinds) const
```

## What It Does

The covariance of two slots of numbers: the average product of how far each pair is from its means. It grows with the scale of the data; `corr` is the scale-free form. A slot that mixes numbers with other cells is refused unless a `Policy` names the number cells.

## Parameters

| Parameter | Meaning |
|---|---|
| `other` | The second slot. Positions are paired by label. |
| `options` | `ddof` (default 1) and `min_count` (default 1), as in `var`. |
| `kinds` | Which cells of a mixed slot take part: `pluss::scribble::Policy::series_only`, `pluss::scribble::Policy::note_only`, `pluss::scribble::Policy::timeline_only` or `pluss::scribble::Policy::duration_only`. The other cells are left out. `pluss::scribble::Policy::strict`, the behaviour without this argument, refuses a mixed slot. |

## Returns

`SlotValue`, a single value. Read it with `to_dbl()`, `to_int()` or `to_str()`, or take the Pluss value with `as_series()`, `as_note()`, `as_timeline()` or `as_duration()`. Too few pairs give a missing value: is_null() is true.

## Errors

Raises `pluss::Error` when either side is not numbers, when `ddof` or `min_count` is negative, and when either slot was declared without a value.

## Practical Examples

### Example 1

The covariance divides by one less than the number of pairs.

<!-- example: scribble/reference/slot/covar_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto x = Slot(pluss::make_series({1.0, 2.0, 3.0, 4.0, 5.0}));
  const auto y = Slot(pluss::make_series({2.0, 4.0, 5.0, 4.0, 9.0}));
  std::cout << "covar: " << x.covar(y).to_dbl() << "\n";
  std::cout << "of x with itself: " << x.covar(x).to_dbl() << "\n";
  std::cout << "var of x: " << x.var().to_dbl() << "\n";
  return 0;
}
```

Output

```text
covar: 3.5
of x with itself: 2.5
var of x: 2.5
```
<!-- /example -->

### Example 2

`ddof` 0 divides by the number of pairs, and `min_count` asks for a fewest number.

<!-- example: scribble/reference/slot/covar_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto x = Slot(pluss::make_series({1.0, 2.0, 3.0, 4.0, 5.0}));
  const auto y = Slot(pluss::make_series({2.0, 4.0, 5.0, 4.0, 9.0}));
  pluss::table::StatisticOptions options;
  options.ddof = 0;
  std::cout << "ddof 0: " << x.covar(y, options).to_dbl() << "\n";
  options.min_count = 6;
  const auto short_of_pairs = x.covar(y, options);
  std::cout << "6 asked: " << (short_of_pairs.is_null() ? "NULL" : "a value") << "\n";
  return 0;
}
```

Output

```text
ddof 0: 2.8
6 asked: NULL
```
<!-- /example -->

### Example 3

A position missing on either side is left out.

<!-- example: scribble/reference/slot/covar_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto gaps = Slot(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}), pluss::make_series({true, false, true, true, false}));
  const auto y = Slot(pluss::make_series({2.0, 4.0, 5.0, 4.0, 9.0}));
  std::cout << "covar: " << gaps.covar(y).to_dbl() << "\n";
  return 0;
}
```

Output

```text
covar: 0.333333
```
<!-- /example -->

### Example 4

The two are paired by position label.

<!-- example: scribble/reference/slot/covar_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto x = Slot(pluss::make_series({1.0, 2.0, 3.0, 4.0, 5.0}));
  const auto y = Slot(pluss::make_series({2.0, 4.0, 5.0}));
  std::cout << "covar: " << x.covar(y).to_dbl() << "\n";
  return 0;
}
```

Output

```text
covar: 1.5
```
<!-- /example -->

### Example 5

Errors: text has no numbers, and `ddof` cannot be negative.

<!-- example: scribble/reference/slot/covar_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto x = Slot(pluss::make_series({1.0, 2.0, 3.0, 4.0, 5.0}));
  const auto y = Slot(pluss::make_series({2.0, 4.0, 5.0, 4.0, 9.0}));
  const auto words = Slot(pluss::make_note({"pear", "apple", "fig"}));
  pluss::table::StatisticOptions options;
  options.ddof = -1;
  try {
    std::cout << "covar: " << words.covar(words).to_dbl() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "text: " << e.message() << "\n";
  }
  try {
    std::cout << "covar: " << x.covar(y, options).to_dbl() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "ddof: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
covar: text: Slot::covar: every non-null cell must be numeric Series
covar: ddof: Slot::covar: ddof and min_count must be >= 0
```
<!-- /example -->

### Example 6

Mixed slots pair their number cells.

<!-- example: scribble/reference/slot/covar_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto x = Slot::mix({1.0, "a", 2.0, 3.0, 4.0});
  const auto y = Slot::mix({2.0, "b", 4.0, 5.0, 4.0});
  std::cout << "covar: " << x.covar(y, pluss::table::StatisticOptions{}, pluss::scribble::Policy::series_only).to_dbl() << "\n";
  try {
    std::cout << "covar: " << x.covar(y).to_dbl() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "without a policy: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
covar: 1.16667
covar: without a policy: Slot::covar: every non-null cell must be numeric Series (pass pluss::scribble::Policy::series_only to use only the number cells of a mixed Slot)
```
<!-- /example -->

### Example 7

An error: a slot declared without a value has nothing to work on.

<!-- example: scribble/reference/slot/covar_7.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  Slot nothing;
  try {
    std::cout << "covar: " << nothing.covar(nothing).to_dbl() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "covar: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
covar: covar: Slot: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`corr`](corr.md): scale-free form
- [`corr_with`](corr_with.md): as a value
- [`var`](var.md): covariance of a column with itself

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="count.html">
    <span class="label">Previous</span>
    <span class="title">count</span>
  </a>
  <a class="next-link" href="csmax.html">
    <span class="label">Next</span>
    <span class="title">csmax</span>
  </a>
</div>
