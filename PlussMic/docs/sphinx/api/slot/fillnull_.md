<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 6298c68b1a51 -->

# Slot::fillnull_

[Back to Slot API Reference](../../slot_api_reference)

## Signature

```cpp
pluss::scribble::Slot& pluss::scribble::Slot::fillnull_(double value)
template <std::integral T> pluss::scribble::Slot& pluss::scribble::Slot::fillnull_(T value)
pluss::scribble::Slot& pluss::scribble::Slot::fillnull_(const pluss::mic::FillValue& value)
pluss::scribble::Slot& pluss::scribble::Slot::fillnull_(std::string_view value)
pluss::scribble::Slot& pluss::scribble::Slot::fillnull_(const char* value)
pluss::scribble::Slot& pluss::scribble::Slot::fillnull_(const pluss::Timeline& value)
pluss::scribble::Slot& pluss::scribble::Slot::fillnull_(const pluss::Duration& value)
```

## What It Does

The in-place form of `fillnull`: replaces every missing value of this slot with the fill and returns the slot itself, so the call can be chained. Use it when the original is no longer needed. The rules for the kind of the fill are those of `fillnull`; when the fill is refused the slot is left unchanged.

## Parameters

| Parameter | Meaning |
|---|---|
| `value` | The fill, as for `fillnull`: a number (or a series that holds one number), text, a `pluss::Timeline` or a `pluss::Duration`. |

## Returns

A reference to this `Slot`, now without missing values.

## Errors

Raises `pluss::Error` when `value` is not the kind the slot holds or does not hold exactly one value, and when the slot was declared without a value.

## Practical Examples

### Example 1

The object itself changes: the missing positions now hold the fill.

<!-- example: scribble/reference/slot/fillnull__1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  auto data = Slot(pluss::make_series({1.0, 2.0, 3.0}), pluss::make_series({true, false, true}));
  data.fillnull_(0.0);
  std::cout << data.tabelize().to_string() << "\n";
  return 0;
}
```

Output

```text
0  1
1  0
2  3
ptype: Series
```
<!-- /example -->

### Example 2

The call returns the object, so it chains and can be printed directly.

<!-- example: scribble/reference/slot/fillnull__2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  auto words = Slot(pluss::make_note({"apple", "pear", "fig", "kiwi"}), pluss::make_series({true, false, true, false}));
  std::cout << words.fillnull_("none").tabelize().to_string() << "\n";
  std::cout << words.tabelize().to_string() << "\n";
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
0  apple
1  none
2  fig
3  none
ptype: Note
```
<!-- /example -->

### Example 3

Times and durations fill the same way.

<!-- example: scribble/reference/slot/fillnull__3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  auto times = Slot(pluss::make_timeline({"2025-01-01", "2025-02-01", "2025-03-01"}), pluss::make_series({true, false, true}));
  auto spans = Slot(pluss::make_duration({"PT1H", "PT2H", "PT3H"}), pluss::make_series({true, false, true}));
  times.fillnull_(pluss::make_timeline({"2000-01-01"}));
  spans.fillnull_(pluss::make_duration({"PT9H"}));
  std::cout << times.tabelize().to_string() << "\n";
  std::cout << spans.tabelize().to_string() << "\n";
  return 0;
}
```

Output

```text
0  2025-01-01
1  2000-01-01
2  2025-03-01
ptype: Timeline
0  PT1H
1  PT9H
2  PT3H
ptype: Duration
```
<!-- /example -->

### Example 4

An error: a fill of another kind is refused, and the slot is left as it was.

<!-- example: scribble/reference/slot/fillnull__4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  auto data = Slot(pluss::make_series({1.0, 2.0, 3.0}), pluss::make_series({true, false, true}));
  try {
    data.fillnull_("none");
  } catch (const pluss::Error& e) {
    std::cout << "fillnull_: " << e.message() << "\n";
  }
  std::cout << data.tabelize().to_string() << "\n";
  return 0;
}
```

Output

```text
fillnull_: Slot::fillnull(string): non-null Slot values must match fill payload type
0  1
1  NULL
2  3
ptype: Series
```
<!-- /example -->

## See Also

- [`fillnull`](fillnull.md): the same fill, as a new slot
- [`fillnan`](fillnan.md): replace NaN values
- [`ffill`](ffill.md): carry the previous value forward

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="fillnull.html">
    <span class="label">Previous</span>
    <span class="title">fillnull</span>
  </a>
  <a class="next-link" href="fillposinf.html">
    <span class="label">Next</span>
    <span class="title">fillposinf</span>
  </a>
</div>
