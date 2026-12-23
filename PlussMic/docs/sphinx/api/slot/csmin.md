<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 5c3e4572b8cf -->

# Slot::csmin

[Back to Slot API Reference](../../slot_api_reference)

## Signature

```cpp
pluss::scribble::SlotValue pluss::scribble::Slot::csmin() const
pluss::scribble::SlotValue pluss::scribble::Slot::csmin(const pluss::scribble::Policy::Kinds& kinds) const
```

## What It Does

The label of the position that holds the smallest present value. Use it to find where the extreme is, for example to look up the matching entry of another column; use `min` for the value itself.

## Parameters

| Parameter | Meaning |
|---|---|
| `kinds` | Which cells of a mixed slot take part: `pluss::scribble::Policy::series_only`, `pluss::scribble::Policy::note_only`, `pluss::scribble::Policy::timeline_only` or `pluss::scribble::Policy::duration_only`. The other cells are left out. `pluss::scribble::Policy::strict`, the behaviour without this argument, refuses a mixed slot. |

## Returns

`SlotValue`, a single value. Read it with `to_dbl()`, `to_int()` or `to_str()`, or take the Pluss value with `as_series()`, `as_note()`, `as_timeline()` or `as_duration()`. The value is the case label of the position.

## Errors

Raises `pluss::Error` when the slot has no present value and when the slot was declared without a value. It also raises when a slot mixes kinds and no `Policy` names one.

## Practical Examples

### Example 1

The answer is the label of the position, which counts from 0 unless the values carry other labels.

<!-- example: scribble/reference/slot/csmin_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  std::cout << "label: " << data.csmin().to_int() << "\n";
  std::cout << "value: " << data.min().to_dbl() << "\n";
  return 0;
}
```

Output

```text
label: 1
value: 1
```
<!-- /example -->

### Example 2

Text and times have a position of their smallest and largest value too.

<!-- example: scribble/reference/slot/csmin_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto words = Slot(pluss::make_note({"pear", "apple", "fig"}));
  const auto times = Slot(pluss::make_timeline({"2025-03-01", "2025-01-01", "2025-02-01"}));
  std::cout << "text: " << words.csmin().to_int() << "\n";
  std::cout << "time: " << times.csmin().to_int() << "\n";
  return 0;
}
```

Output

```text
text: 1
time: 1
```
<!-- /example -->

### Example 3

Missing positions are skipped, and of equal values the first wins.

<!-- example: scribble/reference/slot/csmin_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto gaps = Slot(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}), pluss::make_series({true, false, true, true, false}));
  const auto tied = Slot(pluss::make_series({2.0, 7.0, 2.0, 7.0}));
  std::cout << "with gaps: " << gaps.csmin().to_int() << "\n";
  std::cout << "tied: " << tied.csmin().to_int() << "\n";
  return 0;
}
```

Output

```text
with gaps: 3
tied: 0
```
<!-- /example -->

### Example 4

Errors: a column of only missing values has no position to name.

<!-- example: scribble/reference/slot/csmin_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto none = Slot(pluss::make_series({3.0, 1.0}), pluss::make_series({false, false}));
  try {
    std::cout << "csmin: " << none.csmin().to_int() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "all missing: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
csmin: all missing: Slot::csmin on an all-null Slot
```
<!-- /example -->

### Example 5

An error: a slot declared without a value has nothing to work on.

<!-- example: scribble/reference/slot/csmin_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  Slot nothing;
  try {
    std::cout << "csmin: " << nothing.csmin().to_int() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "csmin: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
csmin: csmin: Slot: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

### Example 6

A mixed slot needs a `Policy`; the label returned is the label in the whole slot.

<!-- example: scribble/reference/slot/csmin_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto mixed = Slot::mix({3.0, "pear", 4.0, pluss::series::null, "apple", 5.0});
  std::cout << "numbers: " << mixed.csmin(pluss::scribble::Policy::series_only).to_int() << "\n";
  std::cout << "text: " << mixed.csmin(pluss::scribble::Policy::note_only).to_int() << "\n";
  try {
    std::cout << "csmin: " << mixed.csmin().to_int() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "without a policy: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
numbers: 0
text: 4
csmin: without a policy: Slot::csmin: every non-null cell must be of one kind (pass a pluss::scribble::Policy such as pluss::scribble::Policy::series_only to use only the cells of one kind of a mixed Slot)
```
<!-- /example -->

## See Also

- [`min`](min.md): the value itself
- [`csmax`](csmax.md): the opposite end
- [`rank`](rank.md): the order of every value
- [`sort`](sort.md): the values in order

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="csmax.html">
    <span class="label">Previous</span>
    <span class="title">csmax</span>
  </a>
  <a class="next-link" href="cummax.html">
    <span class="label">Next</span>
    <span class="title">cummax</span>
  </a>
</div>
