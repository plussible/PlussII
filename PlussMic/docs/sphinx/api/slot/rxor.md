<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 4d5990d8921b -->

# Slot::rxor

[Back to Slot API Reference](../../slot_api_reference)

## Signature

```cpp
pluss::scribble::Slot pluss::scribble::Slot::rxor(const pluss::scribble::Slot& other) const
pluss::scribble::Slot pluss::scribble::Slot::rxor(const pluss::scribble::Slot& other, const pluss::scribble::Policy::Kinds& kinds) const
```

## What It Does

The reflected form of `lxor`: the same combination with the operands the other way round, so each result is `other exclusive or value`. Because "exclusive or" gives the same answer in either order, the values equal those of `lxor`; the name exists so reflected code reads the same as for the arithmetic methods. It combines two true/false slots: the result is true where exactly one is true. A position that is null on either side is null in the result. Both sides must hold true/false values. A slot that mixes true/false values with other cells is refused unless `pluss::scribble::Policy::series_only` names the true/false cells; the other cells come back null.

## Parameters

| Parameter | Meaning |
|---|---|
| `other` | The slot of true/false values to combine with, of the same length. |
| `kinds` | Which cells of a mixed slot are combined: `pluss::scribble::Policy::series_only` for the true/false cells. The other cells are null in the result. |

## Returns

A new `Slot` of true and false values with the length of the slot. A position that is null on either side is null.

## Errors

Raises `pluss::Error` when `other` is a slot of a different length, when either side is not a true/false slot, and when a side has no value because it was declared without one. It also raises when a slot mixes true/false values with other cells and no `Policy` names the cells to combine.

## Practical Examples

### Example 1

Two conditions combine position by position.

<!-- example: scribble/reference/slot/rxor_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto a = Slot(pluss::make_series({true, false, true, false}));
  const auto b = Slot(pluss::make_series({true, true, false, false}));
  std::cout << a.rxor(b).tabelize().to_string() << "\n";
  return 0;
}
```

Output

```text
0  false
1  true
2  true
3  false
ptype: Series
```
<!-- /example -->

### Example 2

The usual use: build a filter from two comparisons.

<!-- example: scribble/reference/slot/rxor_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({1.0, 5.0, 9.0, 5.0}));
  const auto above = data.gt(2.0);
  const auto below = data.lt(8.0);
  std::cout << above.rxor(below).tabelize().to_string() << "\n";
  return 0;
}
```

Output

```text
0  true
1  false
2  true
3  false
ptype: Series
```
<!-- /example -->

### Example 3

A null on either side gives a null; the other positions are decided.

<!-- example: scribble/reference/slot/rxor_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto a = Slot(pluss::make_series({true, false, true, false}), pluss::make_series({true, true, false, true}));
  const auto b = Slot(pluss::make_series({true, true, false, false}));
  std::cout << a.rxor(b).tabelize().to_string() << "\n";
  return 0;
}
```

Output

```text
0  false
1  true
2  NULL
3  false
ptype: Series
```
<!-- /example -->

### Example 4

An error: the two slots must have the same length.

<!-- example: scribble/reference/slot/rxor_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto a = Slot(pluss::make_series({true, false, true, false}));
  const auto shorter = Slot(pluss::make_series({true, false}));
  try {
    std::cout << a.rxor(shorter).tabelize().to_string() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "rxor: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
rxor: Slot::rxor(Slot): positional logical operation requires identical lengths
```
<!-- /example -->

### Example 5

An error: a slot of numbers is not a true/false slot.

<!-- example: scribble/reference/slot/rxor_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto flags = Slot(pluss::make_series({true, false, true, false}));
  const auto numbers = Slot(pluss::make_series({1.0, 2.0, 3.0, 4.0}));
  try {
    std::cout << flags.rxor(numbers).tabelize().to_string() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "rxor: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
rxor: Slot::rxor(Slot): operation requires a Bool Series payload
```
<!-- /example -->

### Example 6

`Policy::series_only` combines the true/false cells of a mixed slot; the other cells come back null.

<!-- example: scribble/reference/slot/rxor_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto a = Slot::mix({true, "x", false});
  const auto b = Slot::mix({true, "y", true});
  std::cout << a.rxor(b, pluss::scribble::Policy::series_only).tabelize().to_string() << "\n";
  return 0;
}
```

Output

```text
0  false
1  NULL
2  true
ptype: Series
```
<!-- /example -->

## See Also

- [`land`](land.md): true only where both are true
- [`lor`](lor.md): true where at least one is true
- [`lxor`](lxor.md): true where exactly one is true
- [`rand`](rand.md): `land` with the operands swapped
- [`ror`](ror.md): `lor` with the operands swapped
- [`gt`](gt.md): a comparison to combine
- [`between`](between.md): a range test to combine

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="rtruediv.html">
    <span class="label">Previous</span>
    <span class="title">rtruediv</span>
  </a>
  <a class="next-link" href="sample.html">
    <span class="label">Next</span>
    <span class="title">sample</span>
  </a>
</div>
