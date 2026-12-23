<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 93d986b5c5eb -->

# Slot::count

[Back to Slot API Reference](../../slot_api_reference)

## Signature

```cpp
pluss::scribble::SlotValue pluss::scribble::Slot::count(bool count_true = true) const
pluss::scribble::SlotValue pluss::scribble::Slot::count(bool count_true, const pluss::scribble::Policy::Kinds& kinds) const
```

## What It Does

Counts the values of a slot. For true and false values it counts the true ones (or the false ones); for every other kind it counts the present values. `size` also counts the missing positions.

## Parameters

| Parameter | Meaning |
|---|---|
| `count_true` | For true and false values, true (the default) counts the true values and false counts the false ones. For other kinds only the default is allowed. |
| `kinds` | Which cells of a mixed slot take part: `pluss::scribble::Policy::series_only`, `pluss::scribble::Policy::note_only`, `pluss::scribble::Policy::timeline_only` or `pluss::scribble::Policy::duration_only`. The other cells are left out. `pluss::scribble::Policy::strict`, the behaviour without this argument, refuses a mixed slot. |

## Returns

`SlotValue`, a single value. Read it with `to_dbl()`, `to_int()` or `to_str()`, or take the Pluss value with `as_series()`, `as_note()`, `as_timeline()` or `as_duration()`. The count is a whole number.

## Errors

Raises `pluss::Error` for `count(false)` on values that are not true or false, and when the slot was declared without a value. It also raises when a slot mixes kinds and no `Policy` names one.

## Practical Examples

### Example 1

The number of present values, whatever their kind.

<!-- example: scribble/reference/slot/count_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  const auto gaps = Slot(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}), pluss::make_series({true, false, true, true, false}));
  const auto words = Slot(pluss::make_note({"pear", "apple", "fig"}));
  std::cout << "numbers: " << data.count().to_int() << "\n";
  std::cout << "with gaps: " << gaps.count().to_int() << "\n";
  std::cout << "text: " << words.count().to_int() << "\n";
  return 0;
}
```

Output

```text
numbers: 5
with gaps: 3
text: 3
```
<!-- /example -->

### Example 2

True and false values count the true ones, or the false ones with `count(false)`.

<!-- example: scribble/reference/slot/count_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto flags = Slot(pluss::make_series({true, false, true}));
  std::cout << "true: " << flags.count().to_int() << "\n";
  std::cout << "false: " << flags.count(false).to_int() << "\n";
  return 0;
}
```

Output

```text
true: 2
false: 1
```
<!-- /example -->

### Example 3

A comparison makes the count a question: how many values are above 2.

<!-- example: scribble/reference/slot/count_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  std::cout << "above 2: " << data.gt(2.0).count().to_int() << "\n";
  return 0;
}
```

Output

```text
above 2: 3
```
<!-- /example -->

### Example 4

Only missing values count as zero.

<!-- example: scribble/reference/slot/count_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto none = Slot(pluss::make_series({3.0, 1.0}), pluss::make_series({false, false}));
  std::cout << "count: " << none.count().to_int() << "\n";
  return 0;
}
```

Output

```text
count: 0
```
<!-- /example -->

### Example 5

Errors: `count(false)` is only meaningful for true and false values.

<!-- example: scribble/reference/slot/count_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  try {
    std::cout << "count: " << data.count(false).to_int() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "numbers: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
count: numbers: Slot::count(false) is only valid for Bool Series payload
```
<!-- /example -->

### Example 6

A mixed slot needs a `Policy` naming the kind to count.

<!-- example: scribble/reference/slot/count_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto mixed = Slot::mix({3.0, "pear", 4.0, pluss::series::null, "apple", 5.0});
  std::cout << "numbers: " << mixed.count(true, pluss::scribble::Policy::series_only).to_int() << "\n";
  std::cout << "text: " << mixed.count(true, pluss::scribble::Policy::note_only).to_int() << "\n";
  try {
    std::cout << "count: " << mixed.count().to_int() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "without a policy: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
numbers: 3
text: 2
count: without a policy: Slot::count: mixed kinds have no shared count semantics
```
<!-- /example -->

### Example 7

An error: a slot declared without a value has nothing to work on.

<!-- example: scribble/reference/slot/count_7.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  Slot nothing;
  try {
    std::cout << "count: " << nothing.count().to_int() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "count: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
count: count: Slot: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`size`](size.md): all positions
- [`nnull`](nnull.md): the missing ones
- [`any`](any.md): is one true
- [`all`](all.md): are all true
- [`ndistinct`](ndistinct.md): different values
- [`freq`](freq.md): count of each value

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="corr_with.html">
    <span class="label">Previous</span>
    <span class="title">corr_with</span>
  </a>
  <a class="next-link" href="covar.html">
    <span class="label">Next</span>
    <span class="title">covar</span>
  </a>
</div>
