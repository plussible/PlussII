<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 60e59a981241 -->

# Slot::se

[Back to Slot API Reference](../../slot_api_reference)

## Signature

```cpp
pluss::scribble::SlotValue pluss::scribble::Slot::se(pluss::table::ErrorTarget target = pluss::table::ErrorTarget::Mean, const pluss::table::StatisticOptions& options =
pluss::scribble::SlotValue pluss::scribble::Slot::se(pluss::table::ErrorTarget target, const pluss::table::StatisticOptions& options, const pluss::scribble::Policy::Kinds& kinds) const
```

## What It Does

The standard error of the mean: how precisely the average of the present values is known. It shrinks as the number of values grows, where `std` does not. A slot that mixes numbers with other cells is refused unless a `Policy` names the number cells.

## Parameters

| Parameter | Meaning |
|---|---|
| `target` | Which summary the error belongs to. Only `pluss::table::ErrorTarget::Mean` (the default) is available. |
| `options` | `ddof` (default 1) and `min_count` (default 1), as in `var`. |
| `kinds` | Which cells of a mixed slot take part: `pluss::scribble::Policy::series_only`, `pluss::scribble::Policy::note_only`, `pluss::scribble::Policy::timeline_only` or `pluss::scribble::Policy::duration_only`. The other cells are left out. `pluss::scribble::Policy::strict`, the behaviour without this argument, refuses a mixed slot. |

## Returns

`SlotValue`, a single value. Read it with `to_dbl()`, `to_int()` or `to_str()`, or take the Pluss value with `as_series()`, `as_note()`, `as_timeline()` or `as_duration()`. Too few values give a missing value: is_null() is true.

## Errors

Raises `pluss::Error` for `ErrorTarget::Median`, when the slot holds text, times or durations, when `ddof` or `min_count` is negative, and when the slot was declared without a value.

## Practical Examples

### Example 1

The standard error of the mean, the standard deviation divided by the square root of the number of values.

<!-- example: scribble/reference/slot/se_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  std::cout << "se: " << data.se().to_dbl() << "\n";
  std::cout << "std: " << data.std().to_dbl() << "\n";
  return 0;
}
```

Output

```text
se: 0.8
std: 1.78885
```
<!-- /example -->

### Example 2

`ErrorTarget::Mean` is the only target that is available, and `StatisticOptions` sets the divisor.

<!-- example: scribble/reference/slot/se_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  pluss::table::StatisticOptions options;
  options.ddof = 0;
  std::cout << "ddof 0: " << data.se(pluss::table::ErrorTarget::Mean, options).to_dbl() << "\n";
  return 0;
}
```

Output

```text
ddof 0: 0.715542
```
<!-- /example -->

### Example 3

Missing values are skipped. One value gives NaN, and a `min_count` that is not met gives a missing value.

<!-- example: scribble/reference/slot/se_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto gaps = Slot(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}), pluss::make_series({true, false, true, true, false}));
  const auto one = Slot(pluss::make_series({2.0}));
  std::cout << "with gaps: " << gaps.se().to_dbl() << "\n";
  std::cout << "one value: " << one.se().to_dbl() << "\n";
  pluss::table::StatisticOptions options;
  options.min_count = 2;
  const auto result = one.se(pluss::table::ErrorTarget::Mean, options);
  std::cout << "two values wanted: " << (result.is_null() ? "NULL" : "a value") << "\n";
  return 0;
}
```

Output

```text
with gaps: 0.881917
one value: nan
two values wanted: NULL
```
<!-- /example -->

### Example 4

Errors: the median target is not available, and text has no numbers.

<!-- example: scribble/reference/slot/se_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  const auto words = Slot(pluss::make_note({"pear", "apple", "fig"}));
  try {
    std::cout << "se: " << data.se(pluss::table::ErrorTarget::Median).to_dbl() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "median: " << e.message() << "\n";
  }
  try {
    std::cout << "se: " << words.se().to_dbl() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "text: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
se: median: Slot::se: only ErrorTarget::Mean is implemented in this pass
se: text: Slot::se: every non-null cell must be numeric Series
```
<!-- /example -->

### Example 5

On a mixed slot, `pluss::scribble::Policy::series_only` uses the number cells and leaves the text out. Without it the call is refused.

<!-- example: scribble/reference/slot/se_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto mixed = Slot::mix({3.0, "pear", 4.0, pluss::series::null, "apple", 5.0});
  std::cout << "se: " << mixed.se(pluss::table::ErrorTarget::Mean, pluss::table::StatisticOptions{}, pluss::scribble::Policy::series_only).to_dbl() << "\n";
  try {
    std::cout << "se: " << mixed.se(pluss::table::ErrorTarget::Mean, pluss::table::StatisticOptions{}).to_dbl() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "without a policy: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
se: 0.57735
se: without a policy: Slot::se: every non-null cell must be numeric Series (pass pluss::scribble::Policy::series_only to use only the number cells of a mixed Slot)
```
<!-- /example -->

### Example 6

An error: a slot declared without a value has nothing to work on.

<!-- example: scribble/reference/slot/se_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  Slot nothing;
  try {
    std::cout << "se: " << nothing.se().to_dbl() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "se: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
se: se: Slot: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`std`](std.md): the spread of the values
- [`var`](var.md): its square
- [`mean`](mean.md): the summary the error belongs to
- [`corr`](corr.md): relation between two columns

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="scribbelize.html">
    <span class="label">Previous</span>
    <span class="title">scribbelize</span>
  </a>
  <a class="next-link" href="select.html">
    <span class="label">Next</span>
    <span class="title">select</span>
  </a>
</div>
