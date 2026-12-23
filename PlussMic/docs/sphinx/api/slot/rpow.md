<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 6a7a54eeb37d -->

# Slot::rpow

[Back to Slot API Reference](../../slot_api_reference)

## Signature

```cpp
pluss::scribble::Slot pluss::scribble::Slot::rpow(double other) const
pluss::scribble::Slot pluss::scribble::Slot::rpow(const pluss::scribble::Slot& other) const
pluss::scribble::Slot pluss::scribble::Slot::rpow(double other, const pluss::scribble::Policy::Kinds& kinds) const
pluss::scribble::Slot pluss::scribble::Slot::rpow(const pluss::scribble::Slot& other, const pluss::scribble::Policy::Kinds& kinds) const
```

## What It Does

The reflected form of `pow`: the same operation with the operands the other way round, so each result is `other ** value`. Use it when the number is on the left and the slot on the right, for example `10 - value`, which `sub` cannot express.

## Parameters

| Parameter | Meaning |
|---|---|
| `other` | The number, or the slot of the same length, combined with every value. The result of each position is `other ** value`. |

## Returns

A new `Slot` of the same length. A position that is null on either side is null in the result.

## Errors

Raises `pluss::Error` when `other` is a slot of a different length, when either side holds text, times or durations instead of numbers (a mixed slot is refused), and when a side has no value because it was declared without one.

## Practical Examples

### Example 1

A number applied to every value.

<!-- example: scribble/reference/slot/rpow_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({2.0, 3.0, 4.0}));
  std::cout << data.rpow(2.0).tabelize().to_string() << "\n";
  return 0;
}
```

Output

```text
0  4
1  8
2  16
ptype: Series
```
<!-- /example -->

### Example 2

Two slots combine position by position.

<!-- example: scribble/reference/slot/rpow_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({2.0, 3.0, 4.0}));
  const auto other = Slot(pluss::make_series({2.0, 1.0, 0.5}));
  std::cout << data.rpow(other).tabelize().to_string() << "\n";
  return 0;
}
```

Output

```text
0  4
1  1
2  0.0625
ptype: Series
```
<!-- /example -->

### Example 3

A null on either side gives a null; the other positions are computed.

<!-- example: scribble/reference/slot/rpow_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({2.0, 3.0, 4.0}), pluss::make_series({true, false, true}));
  const auto other = Slot(pluss::make_series({2.0, 1.0, 0.5}));
  std::cout << data.rpow(other).tabelize().to_string() << "\n";
  return 0;
}
```

Output

```text
0  4
1  NULL
2  0.0625
ptype: Series
```
<!-- /example -->

### Example 4

An error: the two slots must have the same length.

<!-- example: scribble/reference/slot/rpow_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({2.0, 3.0, 4.0}));
  const auto shorter = Slot(pluss::make_series({1.0, 2.0}));
  try {
    std::cout << data.rpow(shorter).tabelize().to_string() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "rpow: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
rpow: Slot::rpow(Slot): positional operation requires identical lengths
```
<!-- /example -->

## See Also

- [`add`](add.md): sum
- [`sub`](sub.md): difference
- [`mul`](mul.md): product
- [`div`](div.md): quotient
- [`floordiv`](floordiv.md): rounded-down quotient
- [`pow`](pow.md): the same operation with the operands swapped

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="round.html">
    <span class="label">Previous</span>
    <span class="title">round</span>
  </a>
  <a class="next-link" href="rsub.html">
    <span class="label">Next</span>
    <span class="title">rsub</span>
  </a>
</div>
