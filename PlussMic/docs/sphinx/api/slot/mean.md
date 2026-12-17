<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: ee7684612221 -->

# Slot::mean

[Back to Slot API Reference](../../slot_api_reference)

## Signature

```cpp
pluss::scribble::SlotValue pluss::scribble::Slot::mean() const
pluss::scribble::SlotValue pluss::scribble::Slot::mean(const pluss::scribble::Policy::Kinds& kinds) const
```

## What It Does

The average of the present values: their sum divided by how many are present. Missing values do not count in either. A slot that mixes numbers with other cells is refused unless a `Policy` names the number cells.

## Parameters

| Parameter | Meaning |
|---|---|
| `kinds` | Which cells of a mixed slot take part: `pluss::scribble::Policy::series_only`, `pluss::scribble::Policy::note_only`, `pluss::scribble::Policy::timeline_only` or `pluss::scribble::Policy::duration_only`. The other cells are left out. `pluss::scribble::Policy::strict`, the behaviour without this argument, refuses a mixed slot. |

## Returns

`SlotValue`, a single value. Read it with `to_dbl()`, `to_int()` or `to_str()`, or take the Pluss value with `as_series()`, `as_note()`, `as_timeline()` or `as_duration()`. Missing values are skipped. The result is a floating number, also for integers and for true and false values, where it is the share of true values. A NaN makes the mean NaN.

## Errors

Raises `pluss::Error` when the slot holds text, times or durations, when there is no present value to work on, and when the slot was declared without a value.

## Practical Examples

### Example 1

A number column, then one with missing positions, which are skipped.

<!-- example: scribble/reference/slot/mean_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  const auto gaps = Slot(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}), pluss::make_series({true, false, true, true, false}));
  std::cout << "mean: " << data.mean().to_dbl() << "\n";
  std::cout << "with gaps: " << gaps.mean().to_dbl() << "\n";
  return 0;
}
```

Output

```text
mean: 2.8
with gaps: 2.66667
```
<!-- /example -->

### Example 2

Integers, and true and false values.

<!-- example: scribble/reference/slot/mean_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto counts = Slot(pluss::make_series(std::vector<std::int64_t>{3, 1, 4}, {3}));
  const auto flags = Slot(pluss::make_series({true, false, true}));
  std::cout << "integers: " << counts.mean().to_dbl() << "\n";
  std::cout << "true and false: " << flags.mean().to_dbl() << "\n";
  return 0;
}
```

Output

```text
integers: 2.66667
true and false: 0.666667
```
<!-- /example -->

### Example 3

A NaN is a value, not a missing one, so it carries into the result. `dropnan` removes it first.

<!-- example: scribble/reference/slot/mean_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>
#include <limits>

using pluss::scribble::Slot;

int main() {
  const double nan = std::numeric_limits<double>::quiet_NaN();
  const auto data = Slot(pluss::make_series({3.0, nan, 4.0}));
  std::cout << "mean: " << data.mean().to_dbl() << "\n";
  std::cout << "without NaN: " << data.dropnan().mean().to_dbl() << "\n";
  return 0;
}
```

Output

```text
mean: nan
without NaN: 3.5
```
<!-- /example -->

### Example 4

Errors: text has no numbers, and a column of only missing values has nothing to work on.

<!-- example: scribble/reference/slot/mean_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto words = Slot(pluss::make_note({"pear", "apple", "fig"}));
  const auto none = Slot(pluss::make_series({3.0, 1.0}), pluss::make_series({false, false}));
  try {
    std::cout << "mean: " << words.mean().to_dbl() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "text: " << e.message() << "\n";
  }
  try {
    std::cout << "mean: " << none.mean().to_dbl() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "all missing: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
mean: text: Slot::mean: every non-null cell must be numeric Series
mean: all missing: Slot::mean on an empty (all-null) selection
```
<!-- /example -->

### Example 5

On a mixed slot, `pluss::scribble::Policy::series_only` uses the number cells and leaves the text out. Without it the call is refused.

<!-- example: scribble/reference/slot/mean_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto mixed = Slot::mix({3.0, "pear", 4.0, pluss::series::null, "apple", 5.0});
  std::cout << "mean: " << mixed.mean(pluss::scribble::Policy::series_only).to_dbl() << "\n";
  try {
    std::cout << "mean: " << mixed.mean().to_dbl() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "without a policy: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
mean: 4
mean: without a policy: Slot::mean: every non-null cell must be numeric Series (pass pluss::scribble::Policy::series_only to use only the number cells of a mixed Slot)
```
<!-- /example -->

### Example 6

An error: a slot declared without a value has nothing to work on.

<!-- example: scribble/reference/slot/mean_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  Slot nothing;
  try {
    std::cout << "mean: " << nothing.mean().to_dbl() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "mean: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
mean: mean: Slot: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`sum`](sum.md): another summary of the same values
- [`prod`](prod.md): another summary of the same values
- [`median`](median.md): another summary of the same values
- [`cumsum`](cumsum.md): running totals
- [`percentiles`](percentiles.md): several points at once
- [`std`](std.md): spread around the mean

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="max.html">
    <span class="label">Previous</span>
    <span class="title">max</span>
  </a>
  <a class="next-link" href="median.html">
    <span class="label">Next</span>
    <span class="title">median</span>
  </a>
</div>
