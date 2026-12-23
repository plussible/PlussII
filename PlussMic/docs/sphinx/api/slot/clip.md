<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: db71a92b1057 -->

# Slot::clip

[Back to Slot API Reference](../../slot_api_reference)

## Signature

```cpp
pluss::scribble::Slot pluss::scribble::Slot::clip(double min_value, double max_value) const
pluss::scribble::Slot pluss::scribble::Slot::clip(double min_value, double max_value, const pluss::scribble::Policy::Kinds& kinds) const
```

## What It Does

Limits every value to the range from `min_value` to `max_value`: a value below the range becomes `min_value` and a value above it becomes `max_value`. Use it to cap outliers or keep a value inside a valid range. Values already inside the range, and nulls, are unchanged.

## Parameters

| Parameter | Meaning |
|---|---|
| `min_value` | The lowest value that is kept; smaller values become this. |
| `max_value` | The highest value that is kept; larger values become this. It must not be below `min_value`. |
| `kinds` | Which cells of a mixed slot the call works on: `pluss::scribble::Policy::series_only` works on the number cells and leaves the others as they are; without it a mixed slot is refused. |

## Returns

A new `Slot` of the same length. Each null stays null.

## Errors

Raises `pluss::Error` when a present cell is not a number (use `pluss::scribble::Policy::series_only` on a mixed slot), and when the slot has no value because it was declared without one.

## Practical Examples

### Example 1

Values outside the range are pulled to its ends.

<!-- example: scribble/reference/slot/clip_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({-4.0, 0.5, 3.0, 12.0}));
  std::cout << data.clip(0.0, 5.0).tabelize().to_string() << "\n";
  return 0;
}
```

Output

```text
0  0
1  0.5
2  3
3  5
ptype: Series
```
<!-- /example -->

### Example 2

A null stays null; it is not clipped to an end.

<!-- example: scribble/reference/slot/clip_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({1.0, 20.0, 3.0}), pluss::make_series({true, false, true}));
  std::cout << data.clip(0.0, 5.0).tabelize().to_string() << "\n";
  return 0;
}
```

Output

```text
0  1
1  NULL
2  3
ptype: Series
```
<!-- /example -->

### Example 3

`Policy::series_only` applies `clip` to the number cells of a mixed slot and leaves the text cell as it is.

<!-- example: scribble/reference/slot/clip_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto mixed = Slot::mix({2.5, "text", 7.0});
  const auto out = mixed.clip(0.0, 5.0, pluss::scribble::Policy::series_only);
  std::cout << out.slice(0, 1).value().to_dbl() << " " << out.slice(1, 2).value().to_str() << " " << out.slice(2, 3).value().to_dbl() << "\n";
  return 0;
}
```

Output

```text
2.5 text 5
```
<!-- /example -->

### Example 4

An error: the lower end must not be above the upper end.

<!-- example: scribble/reference/slot/clip_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  try {
    std::cout << Slot(pluss::make_series({1.0, 2.0})).clip(5.0, 1.0).tabelize().to_string() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "clip: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
clip: Slot::clip: min_value must not be above max_value
```
<!-- /example -->

## See Also

- [`abs`](abs.md): absolute value
- [`round`](round.md): rounds to a number of decimals
- [`exp`](exp.md): the exponential
- [`log`](log.md): the natural logarithm

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="cast.html">
    <span class="label">Previous</span>
    <span class="title">cast</span>
  </a>
  <a class="next-link" href="compare.html">
    <span class="label">Next</span>
    <span class="title">compare</span>
  </a>
</div>
