<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: ee9aa0deb261 -->

# Slot::round

[Back to Slot API Reference](../../slot_api_reference)

## Signature

```cpp
pluss::scribble::Slot pluss::scribble::Slot::round(std::int64_t decimals = 0) const
pluss::scribble::Slot pluss::scribble::Slot::round(std::int64_t decimals, const pluss::scribble::Policy::Kinds& kinds) const
```

## What It Does

Rounds every value to `decimals` decimal places. A negative `decimals` rounds to tens, hundreds and so on. A value exactly halfway rounds to the even neighbour, so 2.5 becomes 2 and 3.5 becomes 4.

## Parameters

| Parameter | Meaning |
|---|---|
| `decimals` | How many decimal places to keep. `0` (the default) gives whole numbers; a negative number rounds to tens (`-1`), hundreds (`-2`) and so on. |
| `kinds` | Which cells of a mixed slot the call works on: `pluss::scribble::Policy::series_only` works on the number cells and leaves the others as they are; without it a mixed slot is refused. |

## Returns

A new `Slot` of the same length. Each null stays null.

## Errors

Raises `pluss::Error` when a present cell is not a number (use `pluss::scribble::Policy::series_only` on a mixed slot), and when the slot has no value because it was declared without one.

## Practical Examples

### Example 1

The default rounds to whole numbers.

<!-- example: scribble/reference/slot/round_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({1234.5678, 0.4, -0.6}));
  std::cout << data.round().tabelize().to_string() << "\n";
  return 0;
}
```

Output

```text
0  1235
1  0
2  -1
ptype: Series
```
<!-- /example -->

### Example 2

`decimals` keeps that many decimal places.

<!-- example: scribble/reference/slot/round_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({3.14159, 2.71828, 1.41421}));
  std::cout << data.round(2).tabelize().to_string() << "\n";
  return 0;
}
```

Output

```text
0  3.14
1  2.72
2  1.41
ptype: Series
```
<!-- /example -->

### Example 3

A negative `decimals` rounds to the left of the decimal point, and a value exactly halfway goes to the even neighbour.

<!-- example: scribble/reference/slot/round_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({1234.5678, 2.5, 3.5}));
  std::cout << "to hundreds:\n" << data.round(-2).tabelize().to_string() << "\nwhole numbers:\n" << data.round().tabelize().to_string() << "\n";
  return 0;
}
```

Output

```text
to hundreds:
0  1200
1  0
2  0
ptype: Series
whole numbers:
0  1235
1  2
2  4
ptype: Series
```
<!-- /example -->

### Example 4

`Policy::series_only` applies `round` to the number cells of a mixed slot and leaves the text cell as it is.

<!-- example: scribble/reference/slot/round_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto mixed = Slot::mix({2.5, "text", 7.0});
  const auto out = mixed.round(1, pluss::scribble::Policy::series_only);
  std::cout << out.slice(0, 1).value().to_dbl() << " " << out.slice(1, 2).value().to_str() << " " << out.slice(2, 3).value().to_dbl() << "\n";
  return 0;
}
```

Output

```text
2.5 text 7
```
<!-- /example -->

### Example 5

An error: a slot that mixes numbers and text is refused unless the number cells are chosen.

<!-- example: scribble/reference/slot/round_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto mixed = Slot::mix({1.5, "text"});
  try {
    std::cout << mixed.round(1).tabelize().to_string() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "round: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
round: Slot::round: every non-null cell must be numeric Series (pass pluss::scribble::Policy::series_only to use only the number cells of a mixed Slot)
```
<!-- /example -->

## See Also

- [`abs`](abs.md): absolute value
- [`clip`](clip.md): limits values to a range
- [`exp`](exp.md): the exponential
- [`log`](log.md): the natural logarithm

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="ror.html">
    <span class="label">Previous</span>
    <span class="title">ror</span>
  </a>
  <a class="next-link" href="rpow.html">
    <span class="label">Next</span>
    <span class="title">rpow</span>
  </a>
</div>
