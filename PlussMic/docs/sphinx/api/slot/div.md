<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: b999c4c18169 -->

# Slot::div

[Back to Slot API Reference](../../slot_api_reference)

## Signature

```cpp
pluss::scribble::Slot pluss::scribble::Slot::div(double other) const
pluss::scribble::Slot pluss::scribble::Slot::div(const pluss::scribble::Slot& other) const
pluss::scribble::Slot pluss::scribble::Slot::div(double other, const pluss::scribble::Policy::Kinds& kinds) const
pluss::scribble::Slot pluss::scribble::Slot::div(const pluss::scribble::Slot& other, const pluss::scribble::Policy::Kinds& kinds) const
```

## What It Does

Divides every value by `other` (value / other). The result is a real number even when both sides hold whole numbers, so 7 / 2 is 3.5.

## Parameters

| Parameter | Meaning |
|---|---|
| `other` | The number, or the slot of the same length, combined with every value. The result of each position is `value / other`. |

## Returns

A new `Slot` of the same length. A position that is null on either side is null in the result.

## Errors

Raises `pluss::Error` when `other` is a slot of a different length, when either side holds text, times or durations instead of numbers (a mixed slot is refused), and when a side has no value because it was declared without one.

## Practical Examples

### Example 1

A number applied to every value.

<!-- example: scribble/reference/slot/div_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({6.0, 7.5, 9.0}));
  std::cout << data.div(2.0).tabelize().to_string() << "\n";
  return 0;
}
```

Output

```text
0  3
1  3.75
2  4.5
ptype: Series
```
<!-- /example -->

### Example 2

Two slots combine position by position.

<!-- example: scribble/reference/slot/div_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({6.0, 7.5, 9.0}));
  const auto other = Slot(pluss::make_series({2.0, 2.0, 4.0}));
  std::cout << data.div(other).tabelize().to_string() << "\n";
  return 0;
}
```

Output

```text
0  3
1  3.75
2  2.25
ptype: Series
```
<!-- /example -->

### Example 3

A null on either side gives a null; the other positions are computed.

<!-- example: scribble/reference/slot/div_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({6.0, 7.5, 9.0}), pluss::make_series({true, false, true}));
  const auto other = Slot(pluss::make_series({2.0, 2.0, 4.0}));
  std::cout << data.div(other).tabelize().to_string() << "\n";
  return 0;
}
```

Output

```text
0  3
1  NULL
2  2.25
ptype: Series
```
<!-- /example -->

### Example 4

An error: the two slots must have the same length.

<!-- example: scribble/reference/slot/div_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({6.0, 7.5, 9.0}));
  const auto shorter = Slot(pluss::make_series({1.0, 2.0}));
  try {
    std::cout << data.div(shorter).tabelize().to_string() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "div: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
div: Slot::div(Slot): positional operation requires identical lengths
```
<!-- /example -->

### Example 5

Dividing by zero is not an error: it gives infinity or NaN, which are values and not nulls.

<!-- example: scribble/reference/slot/div_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({6.0, 7.5, 9.0}));
  const auto out = data.div(0.0);
  std::cout << out.tabelize().to_string() << "\ninfinite: " << (out.nposinf() + out.nneginf()) << ", nan: " << out.nnan() << "\n";
  return 0;
}
```

Output

```text
0  inf
1  inf
2  inf
ptype: Series
infinite: 3, nan: 0
```
<!-- /example -->

## See Also

- [`add`](add.md): sum
- [`sub`](sub.md): difference
- [`mul`](mul.md): product
- [`floordiv`](floordiv.md): rounded-down quotient
- [`mod`](mod.md): remainder
- [`rdiv`](rdiv.md): the same operation with the operands swapped

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="distinct.html">
    <span class="label">Previous</span>
    <span class="title">distinct</span>
  </a>
  <a class="next-link" href="dropinf.html">
    <span class="label">Next</span>
    <span class="title">dropinf</span>
  </a>
</div>
