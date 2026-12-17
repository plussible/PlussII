<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: b96ab464616b -->

# Slot::fillnull

[Back to Slot API Reference](../../slot_api_reference)

## Signature

```cpp
pluss::scribble::Slot pluss::scribble::Slot::fillnull(double value) const
template <std::integral T> pluss::scribble::Slot pluss::scribble::Slot::fillnull(T value) const
pluss::scribble::Slot pluss::scribble::Slot::fillnull(const pluss::mic::FillValue& value) const
pluss::scribble::Slot pluss::scribble::Slot::fillnull(std::string_view value) const
pluss::scribble::Slot pluss::scribble::Slot::fillnull(const char* value) const
pluss::scribble::Slot pluss::scribble::Slot::fillnull(const pluss::Timeline& value) const
pluss::scribble::Slot pluss::scribble::Slot::fillnull(const pluss::Duration& value) const
```

## What It Does

Replaces every missing (null) value with a fill value and returns the result. Use it when a later step cannot accept gaps. NaN and the infinities are values, so `fillnull` leaves them alone; `fillnan`, `fillinf` or `fillinvalid` handle those. The fill must be the kind the slot holds: a number for numbers, text for text, a `pluss::Timeline` for times and a `pluss::Duration` for durations. A slot of one kind keeps that kind and refuses a fill of another. A slot that mixes kinds takes a fill of any kind in its missing cells, and a slot whose cells are all missing takes the kind of the fill. `fillnull_` does the same in place.

## Parameters

| Parameter | Meaning |
|---|---|
| `value` | The fill. A number (any C++ number type, or a series that holds exactly one number), text (a string literal or `std::string_view`), a `pluss::Timeline` or a `pluss::Duration` that holds exactly one value. |

## Returns

A new `Slot` of the same length with every missing position holding `value`.

## Errors

Raises `pluss::Error` when `value` is not the kind the slot holds, when a series, text, time or duration fill holds more or fewer than one value, and when the slot was declared without a value.

## Practical Examples

### Example 1

A number fills the missing positions of a number stream; NaN and infinities are values and stay.

<!-- example: scribble/reference/slot/fillnull_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>
#include <limits>

using pluss::scribble::Slot;

int main() {
  const double nan = std::numeric_limits<double>::quiet_NaN();
  const double inf = std::numeric_limits<double>::infinity();
  const auto data = Slot(pluss::make_series({1.0, nan, inf, -inf, 5.0, 6.0}), pluss::make_series({true, true, true, true, false, true}));
  std::cout << data.fillnull(0).tabelize().to_string() << "\n";
  return 0;
}
```

Output

```text
0  1
1  NaN
2  inf
3  -inf
4  0
5  6
ptype: Series
```
<!-- /example -->

### Example 2

Text fills a text stream. A string literal and a `std::string_view` both work.

<!-- example: scribble/reference/slot/fillnull_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto words = Slot(pluss::make_note({"apple", "pear", "fig", "kiwi"}), pluss::make_series({true, false, true, false}));
  std::cout << words.fillnull("none").tabelize().to_string() << "\n";
  return 0;
}
```

Output

```text
0  apple
1  none
2  fig
3  none
ptype: Note
```
<!-- /example -->

### Example 3

A time fills a time stream.

<!-- example: scribble/reference/slot/fillnull_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto times = Slot(pluss::make_timeline({"2025-01-01", "2025-02-01", "2025-03-01"}), pluss::make_series({true, false, true}));
  std::cout << times.fillnull(pluss::make_timeline({"2000-01-01"})).tabelize().to_string() << "\n";
  return 0;
}
```

Output

```text
0  2025-01-01
1  2000-01-01
2  2025-03-01
ptype: Timeline
```
<!-- /example -->

### Example 4

A duration fills a duration stream.

<!-- example: scribble/reference/slot/fillnull_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto spans = Slot(pluss::make_duration({"PT1H", "PT2H", "PT3H"}), pluss::make_series({true, false, true}));
  std::cout << spans.fillnull(pluss::make_duration({"PT9H"})).tabelize().to_string() << "\n";
  return 0;
}
```

Output

```text
0  PT1H
1  PT9H
2  PT3H
ptype: Duration
```
<!-- /example -->

### Example 5

Any number type works, and so does a series that holds one number; this is the form that takes a general fill value.

<!-- example: scribble/reference/slot/fillnull_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({1.0, 2.0, 3.0}), pluss::make_series({true, false, true}));
  const int count = 7;
  std::cout << data.fillnull(count).tabelize().to_string() << "\n";
  std::cout << data.fillnull(pluss::make_series(0.5)).tabelize().to_string() << "\n";
  return 0;
}
```

Output

```text
0  1
1  7
2  3
ptype: Series
0  1
1  0.5
2  3
ptype: Series
```
<!-- /example -->

### Example 6

Nothing missing gives the same values back.

<!-- example: scribble/reference/slot/fillnull_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({1.0, 2.0, 3.0}));
  std::cout << data.fillnull(0.0).tabelize().to_string() << "\n";
  return 0;
}
```

Output

```text
0  1
1  2
2  3
ptype: Series
```
<!-- /example -->

### Example 7

A slot that mixes kinds takes a fill of any kind in its missing cells.

<!-- example: scribble/reference/slot/fillnull_7.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto mixed = Slot::mix({1.5, "pear", pluss::series::null, 9.0, pluss::series::null});
  std::cout << mixed.fillnull(0.0) << "\n";
  std::cout << mixed.fillnull("none");
  return 0;
}
```

Output

```text
0  1.5
1  pear
2  0
3  9
4  0
ptype: Mixed (Series, Note)

0  1.5
1  pear
2  none
3  9
4  none
ptype: Mixed (Series, Note)
```
<!-- /example -->

### Example 8

A slot whose cells are all missing shows no kind yet, so it takes the kind of the fill.

<!-- example: scribble/reference/slot/fillnull_8.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto empty_cells = Slot::mix({pluss::series::null, pluss::series::null});
  std::cout << empty_cells.fillnull("none").tabelize().to_string() << "\n";
  return 0;
}
```

Output

```text
0  none
1  none
ptype: Note
```
<!-- /example -->

### Example 9

An error: the fill must be the kind the slot holds.

<!-- example: scribble/reference/slot/fillnull_9.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({1.0, 2.0, 3.0}), pluss::make_series({true, false, true}));
  try {
    std::cout << data.fillnull("none").tabelize().to_string() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "fillnull: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
fillnull: Slot::fillnull(string): non-null Slot values must match fill payload type
```
<!-- /example -->

### Example 10

An error: a series fill must hold exactly one number.

<!-- example: scribble/reference/slot/fillnull_10.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({1.0, 2.0, 3.0}), pluss::make_series({true, false, true}));
  try {
    std::cout << data.fillnull(pluss::make_series({1.0, 2.0})).tabelize().to_string() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "fillnull: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
fillnull: fill value: a Series fill must hold exactly one value (it has 2)
```
<!-- /example -->

## See Also

- [`fillnull_`](fillnull_.md): the same fill, in place
- [`fillnan`](fillnan.md): replace NaN values
- [`fillinf`](fillinf.md): replace infinities
- [`fillinvalid`](fillinvalid.md): replace missing, NaN and infinite values
- [`ffill`](ffill.md): carry the previous value forward
- [`bfill`](bfill.md): carry the next value backward
- [`interp`](interp.md): interpolate numbers
- [`dropnull`](dropnull.md): remove the missing positions

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="fillneginf.html">
    <span class="label">Previous</span>
    <span class="title">fillneginf</span>
  </a>
  <a class="next-link" href="fillnull_.html">
    <span class="label">Next</span>
    <span class="title">fillnull_</span>
  </a>
</div>
