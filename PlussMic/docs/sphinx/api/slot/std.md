<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: dfdb204f982a -->

# Slot::std

[Back to Slot API Reference](../../slot_api_reference)

## Signature

```cpp
pluss::scribble::SlotValue pluss::scribble::Slot::std(bool unbiased = true) const
pluss::scribble::SlotValue pluss::scribble::Slot::std(const pluss::table::StatisticOptions& options) const
pluss::scribble::SlotValue pluss::scribble::Slot::std(bool unbiased, const pluss::scribble::Policy::Kinds& kinds) const
pluss::scribble::SlotValue pluss::scribble::Slot::std(const pluss::table::StatisticOptions& options, const pluss::scribble::Policy::Kinds& kinds) const
```

## What It Does

The standard deviation, the square root of the variance of the present values: how far they spread around their mean. Use `se` for how precisely the mean is known, and `var` for the same spread on the other scale. A slot that mixes numbers with other cells is refused unless a `Policy` names the number cells.

## Parameters

| Parameter | Meaning |
|---|---|
| `unbiased` | True (the default) divides by one less than the number of values, the usual estimate from a sample. False divides by the number of values. |
| `options` | `ddof` is what is subtracted from the number of values before dividing (default 1; 0 is the same as `unbiased` false). `min_count` is the fewest present values that give a result (default 1). More than one value but no more than `ddof` also gives no result. |
| `kinds` | Which cells of a mixed slot take part: `pluss::scribble::Policy::series_only`, `pluss::scribble::Policy::note_only`, `pluss::scribble::Policy::timeline_only` or `pluss::scribble::Policy::duration_only`. The other cells are left out. `pluss::scribble::Policy::strict`, the behaviour without this argument, refuses a mixed slot. |

## Returns

`SlotValue`, a single value. Read it with `to_dbl()`, `to_int()` or `to_str()`, or take the Pluss value with `as_series()`, `as_note()`, `as_timeline()` or `as_duration()`. With `options`, too few values give a missing value: is_null() is true.

## Errors

Raises `pluss::Error` when the slot holds text, times or durations, when the plain form finds no present value, when `ddof` or `min_count` is negative, and when the slot was declared without a value.

## Practical Examples

### Example 1

The default divides by one less than the number of values; `false` divides by the number of values.

<!-- example: scribble/reference/slot/std_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  std::cout << "sample: " << data.std().to_dbl() << "\n";
  std::cout << "population: " << data.std(false).to_dbl() << "\n";
  return 0;
}
```

Output

```text
sample: 1.78885
population: 1.6
```
<!-- /example -->

### Example 2

Missing values are skipped, and integers give a floating result.

<!-- example: scribble/reference/slot/std_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto gaps = Slot(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}), pluss::make_series({true, false, true, true, false}));
  const auto counts = Slot(pluss::make_series(std::vector<std::int64_t>{3, 1, 4}, {3}));
  std::cout << "with gaps: " << gaps.std().to_dbl() << "\n";
  std::cout << "integers: " << counts.std().to_dbl() << "\n";
  return 0;
}
```

Output

```text
with gaps: 1.52753
integers: 1.52753
```
<!-- /example -->

### Example 3

`StatisticOptions` sets the divisor, and a fewest number of values below which there is no result.

<!-- example: scribble/reference/slot/std_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  pluss::table::StatisticOptions options;
  options.ddof = 0;
  std::cout << "ddof 0: " << data.std(options).to_dbl() << "\n";
  options.min_count = 10;
  const auto short_of_values = data.std(options);
  std::cout << "fewer than 10 values: " << (short_of_values.is_null() ? "NULL" : "a value") << "\n";
  return 0;
}
```

Output

```text
ddof 0: 1.6
fewer than 10 values: NULL
```
<!-- /example -->

### Example 4

One value has no sample spread: the formula is 0 divided by (1 - 1), so the answer is NaN. Dividing by the number of values gives 0, and a `min_count` of 2 asks for a missing value instead.

<!-- example: scribble/reference/slot/std_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto one = Slot(pluss::make_series({2.0}));
  std::cout << "plain: " << one.std().to_dbl() << "\n";
  std::cout << "with options: " << one.std(pluss::table::StatisticOptions{}).to_dbl() << "\n";
  std::cout << "divided by n: " << one.std(false).to_dbl() << "\n";
  pluss::table::StatisticOptions options;
  options.min_count = 2;
  const auto result = one.std(options);
  std::cout << "two values wanted: " << (result.is_null() ? "NULL" : "a value") << "\n";
  return 0;
}
```

Output

```text
plain: nan
with options: nan
divided by n: 0
two values wanted: NULL
```
<!-- /example -->

### Example 5

Errors: text has no numbers, and a column of only missing values has nothing to measure with the plain form.

<!-- example: scribble/reference/slot/std_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto words = Slot(pluss::make_note({"pear", "apple", "fig"}));
  const auto none = Slot(pluss::make_series({3.0, 1.0}), pluss::make_series({false, false}));
  try {
    std::cout << "std: " << words.std().to_dbl() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "text: " << e.message() << "\n";
  }
  try {
    std::cout << "std: " << none.std().to_dbl() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "all missing: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
std: text: Slot::std: every non-null cell must be numeric Series
std: all missing: Slot::std on an empty (all-null) selection
```
<!-- /example -->

### Example 6

An error: a slot declared without a value has nothing to work on.

<!-- example: scribble/reference/slot/std_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  Slot nothing;
  try {
    std::cout << "std: " << nothing.std().to_dbl() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "std: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
std: std: Slot: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

### Example 7

On a mixed slot, `pluss::scribble::Policy::series_only` uses the number cells and leaves the text out. Without it the call is refused.

<!-- example: scribble/reference/slot/std_7.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto mixed = Slot::mix({3.0, "pear", 4.0, pluss::series::null, "apple", 5.0});
  std::cout << "plain: " << mixed.std(true, pluss::scribble::Policy::series_only).to_dbl() << "\n";
  pluss::table::StatisticOptions options;
  std::cout << "options: " << mixed.std(options, pluss::scribble::Policy::series_only).to_dbl() << "\n";
  try {
    std::cout << "std: " << mixed.std(true).to_dbl() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "without a policy: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
plain: 1
options: 1
std: without a policy: Slot::std: every non-null cell must be numeric Series (pass pluss::scribble::Policy::series_only to use only the number cells of a mixed Slot)
```
<!-- /example -->

## See Also

- [`var`](var.md): the same spread on the other scale
- [`se`](se.md): precision of the mean
- [`mean`](mean.md): the centre
- [`skew`](skew.md): lopsidedness
- [`covar`](covar.md): spread shared by two columns

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="stamp.html">
    <span class="label">Previous</span>
    <span class="title">stamp</span>
  </a>
  <a class="next-link" href="sub.html">
    <span class="label">Next</span>
    <span class="title">sub</span>
  </a>
</div>
