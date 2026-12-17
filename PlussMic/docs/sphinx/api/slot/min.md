<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 7cad1b711f5e -->

# Slot::min

[Back to Slot API Reference](../../slot_api_reference)

## Signature

```cpp
pluss::scribble::SlotValue pluss::scribble::Slot::min() const
pluss::scribble::SlotValue pluss::scribble::Slot::min(const pluss::scribble::Policy::Kinds& kinds) const
```

## What It Does

The smallest present value of a slot of any one kind: numbers, true and false values, text, times or durations. Use `csmin` for the position label of that value rather than the value. A mixed slot needs a `Policy`.

## Parameters

| Parameter | Meaning |
|---|---|
| `kinds` | Which cells of a mixed slot take part: `pluss::scribble::Policy::series_only`, `pluss::scribble::Policy::note_only`, `pluss::scribble::Policy::timeline_only` or `pluss::scribble::Policy::duration_only`. The other cells are left out. `pluss::scribble::Policy::strict`, the behaviour without this argument, refuses a mixed slot. |

## Returns

`SlotValue`, a single value. Read it with `to_dbl()`, `to_int()` or `to_str()`, or take the Pluss value with `as_series()`, `as_note()`, `as_timeline()` or `as_duration()`. It has the kind of the input. Missing values are skipped.

## Errors

Raises `pluss::Error` when there is no present value and when the slot was declared without a value. It also raises when a slot mixes kinds and no `Policy` names one.

## Practical Examples

### Example 1

Numbers, with the missing positions skipped.

<!-- example: scribble/reference/slot/min_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  const auto gaps = Slot(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}), pluss::make_series({true, false, true, true, false}));
  std::cout << "min: " << data.min().to_dbl() << "\n";
  std::cout << "with gaps: " << gaps.min().to_dbl() << "\n";
  return 0;
}
```

Output

```text
min: 1
with gaps: 1
```
<!-- /example -->

### Example 2

Text is compared by its characters, times by when they happen and durations by their length.

<!-- example: scribble/reference/slot/min_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto words = Slot(pluss::make_note({"pear", "apple", "fig"}));
  const auto times = Slot(pluss::make_timeline({"2025-03-01", "2025-01-01", "2025-02-01"}));
  const auto spans = Slot(pluss::make_duration({"PT3H", "PT1H", "PT2H"}));
  std::cout << "text: " << words.min().to_str() << "\n";
  std::cout << "time: " << times.min().to_str() << "\n";
  std::cout << "duration: " << spans.min().to_str() << "\n";
  return 0;
}
```

Output

```text
text: apple
time: 2025-01-01T00:00:00.000000000+00:00
duration: PT1H
```
<!-- /example -->

### Example 3

True and false values, and a NaN, which is a value and becomes the result.

<!-- example: scribble/reference/slot/min_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>
#include <limits>

using pluss::scribble::Slot;

int main() {
  const double nan = std::numeric_limits<double>::quiet_NaN();
  const auto flags = Slot(pluss::make_series({true, false, true}));
  const auto data = Slot(pluss::make_series({3.0, nan, 4.0}));
  std::cout << "flags: " << flags.min().to_int() << "\n";
  std::cout << "with NaN: " << data.min().to_dbl() << "\n";
  return 0;
}
```

Output

```text
flags: 0
with NaN: nan
```
<!-- /example -->

### Example 4

Errors: a column of only missing values has no answer.

<!-- example: scribble/reference/slot/min_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto none = Slot(pluss::make_series({3.0, 1.0}), pluss::make_series({false, false}));
  try {
    std::cout << "min: " << none.min().to_dbl() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "all missing: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
min: all missing: Slot::min on an empty (all-null) selection
```
<!-- /example -->

### Example 5

An error: a slot declared without a value has nothing to work on.

<!-- example: scribble/reference/slot/min_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  Slot nothing;
  try {
    std::cout << "min: " << nothing.min().to_dbl() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "min: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
min: min: Slot: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

### Example 6

A mixed slot needs a `Policy` naming the kind to compare.

<!-- example: scribble/reference/slot/min_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto mixed = Slot::mix({3.0, "pear", 4.0, pluss::series::null, "apple", 5.0});
  std::cout << "numbers: " << mixed.min(pluss::scribble::Policy::series_only).to_dbl() << "\n";
  std::cout << "text: " << mixed.min(pluss::scribble::Policy::note_only).to_str() << "\n";
  try {
    std::cout << "min: " << mixed.min().to_dbl() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "without a policy: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
numbers: 3
text: apple
min: without a policy: Slot::min: every non-null cell must be of one kind (pass a pluss::scribble::Policy such as pluss::scribble::Policy::series_only to use only the cells of one kind of a mixed Slot)
```
<!-- /example -->

## See Also

- [`max`](max.md): the opposite end
- [`csmin`](csmin.md): the label of that value
- [`percentiles`](percentiles.md): points in between
- [`cummin`](cummin.md): running version
- [`sort`](sort.md): the values in order

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="median.html">
    <span class="label">Previous</span>
    <span class="title">median</span>
  </a>
  <a class="next-link" href="mix.html">
    <span class="label">Next</span>
    <span class="title">mix</span>
  </a>
</div>
