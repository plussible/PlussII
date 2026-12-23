<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: d58457e0349c -->

# Slot::abs

[Back to Slot API Reference](../../slot_api_reference)

## Signature

```cpp
pluss::scribble::Slot pluss::scribble::Slot::abs() const
pluss::scribble::Slot pluss::scribble::Slot::abs(const pluss::scribble::Policy::Kinds& kinds) const
```

## What It Does

Replaces every value with its absolute value. Use it when only the size of a number matters, for example the distance of a reading from zero. Nulls stay null, and the length does not change. `abs` leaves the slot you call it on alone and returns a new one; there is no in-place form.

## Parameters

None.

## Returns

A new `Slot` of the same length. Each present value is replaced by its magnitude; each null stays null.

## Errors

Raises `pluss::Error` when a cell is not a number, because every present cell must be numeric: pass `pluss::scribble::Policy::series_only` to work on the number cells of a mixed slot and leave the others as they are. It also raises when the slot has no value because it was declared without one.

## Practical Examples

### Example 1

Negative values become positive and zero stays zero.

<!-- example: scribble/reference/slot/abs_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({-2.5, 0.0, 3.0, -4.0}));
  std::cout << data.abs().tabelize().to_string() << "\n";
  return 0;
}
```

Output

```text
0  2.5
1  0
2  3
3  4
ptype: Series
```
<!-- /example -->

### Example 2

A null stays null: only the cells that hold a value change.

<!-- example: scribble/reference/slot/abs_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({-2.0, -7.0, 5.0}), pluss::make_series({true, false, true}));
  std::cout << data.abs().tabelize().to_string() << "\n";
  return 0;
}
```

Output

```text
0  2
1  NULL
2  5
ptype: Series
```
<!-- /example -->

### Example 3

The original is not touched.

<!-- example: scribble/reference/slot/abs_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({-1.0, 2.0}));
  const auto magnitudes = data.abs();
  std::cout << "original:\n" << data.tabelize().to_string() << "\nabs:\n" << magnitudes.tabelize().to_string() << "\n";
  return 0;
}
```

Output

```text
original:
0  -1
1  2
ptype: Series
abs:
0  1
1  2
ptype: Series
```
<!-- /example -->

### Example 4

An error: a slot that mixes numbers and text is refused unless the number cells are chosen.

<!-- example: scribble/reference/slot/abs_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto mixed = Slot::mix({-1.5, "text", 2.5});
  try {
    std::cout << mixed.abs().tabelize().to_string() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "abs: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
abs: Slot::abs: every non-null cell must be numeric Series (pass pluss::scribble::Policy::series_only to use only the number cells of a mixed Slot)
```
<!-- /example -->

### Example 5

`Policy::series_only` works on the number cells of a mixed slot and leaves the text cell as it is.

<!-- example: scribble/reference/slot/abs_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto mixed = Slot::mix({-1.5, "text", 2.5});
  const auto out = mixed.abs(pluss::scribble::Policy::series_only);
  std::cout << out.size() << " cells, number cells: " << out.slice(0, 1).value().to_dbl() << " and " << out.slice(2, 3).value().to_dbl() << ", text cell: " << out.slice(1, 2).value().to_str() << "\n";
  return 0;
}
```

Output

```text
3 cells, number cells: 1.5 and 2.5, text cell: text
```
<!-- /example -->

## See Also

- [`clip`](clip.md): limits values to a range instead of changing their sign
- [`round`](round.md): rounds values to a number of decimals
- [`sub`](sub.md): subtraction, which gives signed differences

<div class="pluss-inline-prev-next">
  <a class="next-link" href="add.html">
    <span class="label">Next</span>
    <span class="title">add</span>
  </a>
</div>
