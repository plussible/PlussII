<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 365f64c84173 -->

# Slot::rfloordiv

[Back to Slot API Reference](../../slot_api_reference)

## Signature

```cpp
pluss::scribble::Slot pluss::scribble::Slot::rfloordiv(double other) const
pluss::scribble::Slot pluss::scribble::Slot::rfloordiv(const pluss::scribble::Slot& other) const
pluss::scribble::Slot pluss::scribble::Slot::rfloordiv(double other, const pluss::scribble::Policy::Kinds& kinds) const
pluss::scribble::Slot pluss::scribble::Slot::rfloordiv(const pluss::scribble::Slot& other, const pluss::scribble::Policy::Kinds& kinds) const
```

## What It Does

The reflected form of `floordiv`: the same operation with the operands the other way round, so each result is `other // value`. Use it when the number is on the left and the slot on the right, for example `10 - value`, which `sub` cannot express.

## Parameters

| Parameter | Meaning |
|---|---|
| `other` | The number, or the slot of the same length, combined with every value. The result of each position is `other // value`. |

## Returns

A new `Slot` of the same length. A position that is null on either side is null in the result.

## Errors

Raises `pluss::Error` when `other` is a slot of a different length, when either side holds text, times or durations instead of numbers (a mixed slot is refused), and when a side has no value because it was declared without one.

## Practical Examples

### Example 1

A number applied to every value.

<!-- example: scribble/reference/slot/rfloordiv_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({7.0, -7.0, 9.5}));
  std::cout << data.rfloordiv(2.0).tabelize().to_string() << "\n";
  return 0;
}
```

Output

```text
0  0
1  -1
2  0
ptype: Series
```
<!-- /example -->

### Example 2

Two slots combine position by position.

<!-- example: scribble/reference/slot/rfloordiv_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({7.0, -7.0, 9.5}));
  const auto other = Slot(pluss::make_series({2.0, 2.0, 4.0}));
  std::cout << data.rfloordiv(other).tabelize().to_string() << "\n";
  return 0;
}
```

Output

```text
0  0
1  -1
2  0
ptype: Series
```
<!-- /example -->

### Example 3

A null on either side gives a null; the other positions are computed.

<!-- example: scribble/reference/slot/rfloordiv_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({7.0, -7.0, 9.5}), pluss::make_series({true, false, true}));
  const auto other = Slot(pluss::make_series({2.0, 2.0, 4.0}));
  std::cout << data.rfloordiv(other).tabelize().to_string() << "\n";
  return 0;
}
```

Output

```text
0  0
1  NULL
2  0
ptype: Series
```
<!-- /example -->

### Example 4

An error: the two slots must have the same length.

<!-- example: scribble/reference/slot/rfloordiv_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({7.0, -7.0, 9.5}));
  const auto shorter = Slot(pluss::make_series({1.0, 2.0}));
  try {
    std::cout << data.rfloordiv(shorter).tabelize().to_string() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "rfloordiv: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
rfloordiv: Slot::rfloordiv(Slot): positional operation requires identical lengths
```
<!-- /example -->

### Example 5

A zero in the stream gives infinity or NaN in the result, which are values and not nulls.

<!-- example: scribble/reference/slot/rfloordiv_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({0.0, 4.0}));
  const auto out = data.rfloordiv(1.0);
  std::cout << out.tabelize().to_string() << "\ninfinite: " << (out.nposinf() + out.nneginf()) << "\n";
  return 0;
}
```

Output

```text
0  inf
1  0
ptype: Series
infinite: 1
```
<!-- /example -->

### Example 6

A negative value shows the rule: the quotient rounds down and the remainder takes the sign of the divisor.

<!-- example: scribble/reference/slot/rfloordiv_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({-7.0, 7.0}));
  std::cout << "rfloordiv(2.0):\n" << data.rfloordiv(2.0).tabelize().to_string() << "\nrfloordiv(-2.0):\n" << data.rfloordiv(-2.0).tabelize().to_string() << "\n";
  return 0;
}
```

Output

```text
rfloordiv(2.0):
0  -1
1  0
ptype: Series
rfloordiv(-2.0):
0  0
1  -1
ptype: Series
```
<!-- /example -->

## See Also

- [`add`](add.md): sum
- [`sub`](sub.md): difference
- [`mul`](mul.md): product
- [`div`](div.md): quotient
- [`floordiv`](floordiv.md): rounded-down quotient

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="replace.html">
    <span class="label">Previous</span>
    <span class="title">replace</span>
  </a>
  <a class="next-link" href="rmod.html">
    <span class="label">Next</span>
    <span class="title">rmod</span>
  </a>
</div>
