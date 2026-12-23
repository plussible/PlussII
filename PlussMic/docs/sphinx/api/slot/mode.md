<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 74900adfbdd2 -->

# Slot::mode

[Back to Slot API Reference](../../slot_api_reference)

## Signature

```cpp
pluss::scribble::Slot pluss::scribble::Slot::mode(bool drop_nulls = true) const
pluss::scribble::Slot pluss::scribble::Slot::mode(bool drop_nulls, const pluss::scribble::Policy::Kinds& kinds) const
```

## What It Does

The most frequent value of a slot. When several values occur equally often, the result holds all of them, in order, so it can be longer than one. A mixed slot needs a `Policy`.

## Parameters

| Parameter | Meaning |
|---|---|
| `drop_nulls` | True (the default) ignores missing values. False lets "missing" be one of the candidates. |
| `kinds` | Which cells of a mixed slot take part: `pluss::scribble::Policy::series_only`, `pluss::scribble::Policy::note_only`, `pluss::scribble::Policy::timeline_only` or `pluss::scribble::Policy::duration_only`. The other cells are left out. `pluss::scribble::Policy::strict`, the behaviour without this argument, refuses a mixed slot. |

## Returns

A new `Slot` with the most frequent value or values. Numbers come back as floating numbers.

## Errors

Raises `pluss::Error` when there is no value to choose from and when the slot was declared without a value. It also raises when a slot mixes kinds and no `Policy` names one.

## Practical Examples

### Example 1

The most frequent value. Values that tie are all returned, in order.

<!-- example: scribble/reference/slot/mode_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({3.0, 1.0, 4.0, 1.0, 3.0}));
  std::cout << data.mode();
  return 0;
}
```

Output

```text
0  1
1  3
ptype: Series
```
<!-- /example -->

### Example 2

Text, times and durations have a mode too.

<!-- example: scribble/reference/slot/mode_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto words = Slot(pluss::make_note({"fig", "pear", "fig"}));
  const auto spans = Slot(pluss::make_duration({"PT1H", "PT2H", "PT2H"}));
  std::cout << words.mode();
  std::cout << spans.mode();
  return 0;
}
```

Output

```text
0  fig
ptype: Note
0  PT2H
ptype: Duration
```
<!-- /example -->

### Example 3

With `drop_nulls` false, missing values compete as a value of their own.

<!-- example: scribble/reference/slot/mode_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto gaps = Slot(pluss::make_series({1.0, 2.0, 2.0, 0.0, 0.0, 0.0}), pluss::make_series({true, true, true, false, false, false}));
  std::cout << gaps.mode();
  std::cout << gaps.mode(false);
  return 0;
}
```

Output

```text
0  2
ptype: Series
0  NULL
ptype: Null
```
<!-- /example -->

### Example 4

True and false values give numbers, 1 for true and 0 for false.

<!-- example: scribble/reference/slot/mode_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto flags = Slot(pluss::make_series({true, false, true}));
  std::cout << flags.mode();
  return 0;
}
```

Output

```text
0  1
ptype: Series
```
<!-- /example -->

### Example 5

An error: a column of only missing values has no mode.

<!-- example: scribble/reference/slot/mode_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto none = Slot(pluss::make_series({3.0, 1.0}), pluss::make_series({false, false}));
  try {
    std::cout << none.mode();
  } catch (const pluss::Error& e) {
    std::cout << "all missing: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
all missing: Slot::mode: no values
```
<!-- /example -->

### Example 6

A mixed slot needs a `Policy` naming the kind.

<!-- example: scribble/reference/slot/mode_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto mixed = Slot::mix({"fig", 2.0, "fig", 2.0, "pear"});
  std::cout << mixed.mode(true, pluss::scribble::Policy::note_only);
  try {
    std::cout << mixed.mode();
  } catch (const pluss::Error& e) {
    std::cout << "without a policy: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
0  fig
ptype: Note
without a policy: Slot::mode: every non-null cell must be of one kind (pass a pluss::scribble::Policy such as pluss::scribble::Policy::series_only to use only the cells of one kind of a mixed Slot)
```
<!-- /example -->

### Example 7

An error: a slot declared without a value has nothing to work on.

<!-- example: scribble/reference/slot/mode_7.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  Slot nothing;
  try {
    std::cout << nothing.mode();
  } catch (const pluss::Error& e) {
    std::cout << "mode: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
mode: Slot: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`freq`](freq.md): the count of each value
- [`distinct`](distinct.md): each value once
- [`median`](median.md): the middle value
- [`mean`](mean.md): the average

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="mod.html">
    <span class="label">Previous</span>
    <span class="title">mod</span>
  </a>
  <a class="next-link" href="mul.html">
    <span class="label">Next</span>
    <span class="title">mul</span>
  </a>
</div>
