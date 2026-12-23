<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 24e4af629caf -->

# Slot::kurtosis

[Back to Slot API Reference](../../slot_api_reference)

## Signature

```cpp
pluss::scribble::SlotValue pluss::scribble::Slot::kurtosis(std::int64_t min_count = 4) const
pluss::scribble::SlotValue pluss::scribble::Slot::kurtosis(std::int64_t min_count, const pluss::scribble::Policy::Kinds& kinds) const
```

## What It Does

How heavy the tails of the present values are compared with a bell-shaped distribution, which gives 0. Positive means heavier tails, negative means lighter ones. The estimate is corrected for the size of the sample. A slot that mixes numbers with other cells is refused unless a `Policy` names the number cells.

## Parameters

| Parameter | Meaning |
|---|---|
| `min_count` | The fewest present values that give a result. Values below 4 act as 4. |
| `kinds` | Which cells of a mixed slot take part: `pluss::scribble::Policy::series_only`, `pluss::scribble::Policy::note_only`, `pluss::scribble::Policy::timeline_only` or `pluss::scribble::Policy::duration_only`. The other cells are left out. `pluss::scribble::Policy::strict`, the behaviour without this argument, refuses a mixed slot. |

## Returns

`SlotValue`, a single value. Read it with `to_dbl()`, `to_int()` or `to_str()`, or take the Pluss value with `as_series()`, `as_note()`, `as_timeline()` or `as_duration()`. Too few values give a missing value: is_null() is true.

## Errors

Raises `pluss::Error` when the slot holds text, times or durations and when the slot was declared without a value.

## Practical Examples

### Example 1

A set with one large value, and a symmetric one.

<!-- example: scribble/reference/slot/kurtosis_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto tail = Slot(pluss::make_series({1.0, 1.0, 2.0, 2.0, 12.0}));
  const auto even = Slot(pluss::make_series({1.0, 2.0, 3.0, 4.0, 5.0}));
  std::cout << "long tail: " << tail.kurtosis().to_dbl() << "\n";
  std::cout << "symmetric: " << even.kurtosis().to_dbl() << "\n";
  return 0;
}
```

Output

```text
long tail: 4.77729
symmetric: -1.2
```
<!-- /example -->

### Example 2

`min_count` asks for more values than the 4 the formula needs.

<!-- example: scribble/reference/slot/kurtosis_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  const auto enough = data.kurtosis(5);
  const auto short_of_values = data.kurtosis(6);
  std::cout << "5 of 5: " << enough.to_dbl() << "\n";
  std::cout << "6 asked: " << (short_of_values.is_null() ? "NULL" : "a value") << "\n";
  return 0;
}
```

Output

```text
5 of 5: -2.32422
6 asked: NULL
```
<!-- /example -->

### Example 3

With fewer than 4 values there is no result, and equal values give 0.

<!-- example: scribble/reference/slot/kurtosis_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto two = Slot(pluss::make_series({2.0, 3.0}));
  const auto flat = Slot(pluss::make_series({2.0, 2.0, 2.0, 2.0}));
  const auto result = two.kurtosis();
  std::cout << "two values: " << (result.is_null() ? "NULL" : "a value") << "\n";
  std::cout << "equal values: " << flat.kurtosis().to_dbl() << "\n";
  return 0;
}
```

Output

```text
two values: NULL
equal values: 0
```
<!-- /example -->

### Example 4

Missing values are skipped, and text is refused.

<!-- example: scribble/reference/slot/kurtosis_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto gaps = Slot(pluss::make_series({1.0, 2.0, 9.0, 2.0, 1.0, 7.0}), pluss::make_series({true, true, true, true, true, false}));
  const auto words = Slot(pluss::make_note({"pear", "apple", "fig"}));
  std::cout << "with gaps: " << gaps.kurtosis().to_dbl() << "\n";
  try {
    std::cout << "kurtosis: " << words.kurtosis().to_dbl() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "text: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
with gaps: 4.57089
kurtosis: text: Slot::kurtosis: every non-null cell must be numeric Series
```
<!-- /example -->

### Example 5

On a mixed slot, `pluss::scribble::Policy::series_only` uses the number cells and leaves the text out. Without it the call is refused.

<!-- example: scribble/reference/slot/kurtosis_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto mixed = Slot::mix({3.0, "pear", 4.0, pluss::series::null, "apple", 5.0});
  std::cout << "kurtosis: " << mixed.kurtosis(3, pluss::scribble::Policy::series_only).is_null() << "\n";
  try {
    std::cout << "kurtosis: " << mixed.kurtosis(3).is_null() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "without a policy: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
kurtosis: 1
kurtosis: without a policy: Slot::kurtosis: every non-null cell must be numeric Series (pass pluss::scribble::Policy::series_only to use only the number cells of a mixed Slot)
```
<!-- /example -->

### Example 6

An error: a slot declared without a value has nothing to work on.

<!-- example: scribble/reference/slot/kurtosis_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  Slot nothing;
  try {
    std::cout << "kurtosis: " << nothing.kurtosis().to_dbl() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "kurtosis: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
kurtosis: kurtosis: Slot: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`skew`](skew.md): another shape measure
- [`var`](var.md): spread
- [`std`](std.md): spread
- [`mean`](mean.md): centre
- [`percentiles`](percentiles.md): points of the distribution

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="kindelize.html">
    <span class="label">Previous</span>
    <span class="title">kindelize</span>
  </a>
  <a class="next-link" href="land.html">
    <span class="label">Next</span>
    <span class="title">land</span>
  </a>
</div>
