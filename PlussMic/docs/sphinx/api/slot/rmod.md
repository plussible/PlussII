<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: ebe79264eb51 -->

# Slot::rmod

[Back to Slot API Reference](../../slot_api_reference)

## Signature

```cpp
pluss::scribble::Slot pluss::scribble::Slot::rmod(double other) const
pluss::scribble::Slot pluss::scribble::Slot::rmod(const pluss::scribble::Slot& other) const
pluss::scribble::Slot pluss::scribble::Slot::rmod(double other, const pluss::scribble::Policy::Kinds& kinds) const
pluss::scribble::Slot pluss::scribble::Slot::rmod(const pluss::scribble::Slot& other, const pluss::scribble::Policy::Kinds& kinds) const
```

## What It Does

The reflected form of `mod`: the same operation with the operands the other way round, so each result is `other % value`. Use it when the number is on the left and the slot on the right, for example `10 - value`, which `sub` cannot express. The remainder takes the sign of `other`, so it pairs with `floordiv`: the rounded-down quotient times `other`, plus the remainder, is the original value.

## Parameters

| Parameter | Meaning |
|---|---|
| `other` | The number, or the slot of the same length, combined with every value. The result of each position is `other % value`. |

## Returns

A new `Slot` of the same length. A position that is null on either side is null in the result.

## Errors

Raises `pluss::Error` when `other` is a slot of a different length, when either side holds text, times or durations instead of numbers (a mixed slot is refused), and when a side has no value because it was declared without one.

## Practical Examples

### Example 1

A number applied to every value.

<!-- example: scribble/reference/slot/rmod_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({7.0, -7.0, 9.5}));
  std::cout << data.rmod(2.0).tabelize().to_string() << "\n";
  return 0;
}
```

Output

```text
0  2
1  -5
2  2
ptype: Series
```
<!-- /example -->

### Example 2

Two slots combine position by position.

<!-- example: scribble/reference/slot/rmod_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({7.0, -7.0, 9.5}));
  const auto other = Slot(pluss::make_series({2.0, 2.0, 4.0}));
  std::cout << data.rmod(other).tabelize().to_string() << "\n";
  return 0;
}
```

Output

```text
0  2
1  -5
2  4
ptype: Series
```
<!-- /example -->

### Example 3

A null on either side gives a null; the other positions are computed.

<!-- example: scribble/reference/slot/rmod_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({7.0, -7.0, 9.5}), pluss::make_series({true, false, true}));
  const auto other = Slot(pluss::make_series({2.0, 2.0, 4.0}));
  std::cout << data.rmod(other).tabelize().to_string() << "\n";
  return 0;
}
```

Output

```text
0  2
1  NULL
2  4
ptype: Series
```
<!-- /example -->

### Example 4

An error: the two slots must have the same length.

<!-- example: scribble/reference/slot/rmod_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({7.0, -7.0, 9.5}));
  const auto shorter = Slot(pluss::make_series({1.0, 2.0}));
  try {
    std::cout << data.rmod(shorter).tabelize().to_string() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "rmod: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
rmod: Slot::rmod(Slot): positional operation requires identical lengths
```
<!-- /example -->

### Example 5

A zero in the stream gives infinity or NaN in the result, which are values and not nulls.

<!-- example: scribble/reference/slot/rmod_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({0.0, 4.0}));
  const auto out = data.rmod(1.0);
  std::cout << out.tabelize().to_string() << "\ninfinite: " << (out.nposinf() + out.nneginf()) << "\n";
  return 0;
}
```

Output

```text
0  NaN
1  1
ptype: Series
infinite: 0
```
<!-- /example -->

### Example 6

A negative value shows the rule: the quotient rounds down and the remainder takes the sign of the divisor.

<!-- example: scribble/reference/slot/rmod_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({-7.0, 7.0}));
  std::cout << "rmod(2.0):\n" << data.rmod(2.0).tabelize().to_string() << "\nrmod(-2.0):\n" << data.rmod(-2.0).tabelize().to_string() << "\n";
  return 0;
}
```

Output

```text
rmod(2.0):
0  -5
1  2
ptype: Series
rmod(-2.0):
0  -2
1  5
ptype: Series
```
<!-- /example -->

## See Also

- [`add`](add.md): sum
- [`sub`](sub.md): difference
- [`mul`](mul.md): product
- [`div`](div.md): quotient
- [`floordiv`](floordiv.md): rounded-down quotient
- [`mod`](mod.md): the same operation with the operands swapped

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="rfloordiv.html">
    <span class="label">Previous</span>
    <span class="title">rfloordiv</span>
  </a>
  <a class="next-link" href="rmul.html">
    <span class="label">Next</span>
    <span class="title">rmul</span>
  </a>
</div>
