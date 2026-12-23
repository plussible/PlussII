<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 99fdef310684 -->

# Slot::mod

[Back to Slot API Reference](../../slot_api_reference)

## Signature

```cpp
pluss::scribble::Slot pluss::scribble::Slot::mod(double other) const
pluss::scribble::Slot pluss::scribble::Slot::mod(const pluss::scribble::Slot& other) const
pluss::scribble::Slot pluss::scribble::Slot::mod(double other, const pluss::scribble::Policy::Kinds& kinds) const
pluss::scribble::Slot pluss::scribble::Slot::mod(const pluss::scribble::Slot& other, const pluss::scribble::Policy::Kinds& kinds) const
```

## What It Does

The remainder after dividing every value by `other` (value % other). The remainder takes the sign of `other`, so it pairs with `floordiv`: the rounded-down quotient times `other`, plus the remainder, is the original value.

## Parameters

| Parameter | Meaning |
|---|---|
| `other` | The number, or the slot of the same length, combined with every value. The result of each position is `value % other`. |

## Returns

A new `Slot` of the same length. A position that is null on either side is null in the result.

## Errors

Raises `pluss::Error` when `other` is a slot of a different length, when either side holds text, times or durations instead of numbers (a mixed slot is refused), and when a side has no value because it was declared without one.

## Practical Examples

### Example 1

A number applied to every value.

<!-- example: scribble/reference/slot/mod_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({7.0, -7.0, 9.5}));
  std::cout << data.mod(2.0).tabelize().to_string() << "\n";
  return 0;
}
```

Output

```text
0  1
1  1
2  1.5
ptype: Series
```
<!-- /example -->

### Example 2

Two slots combine position by position.

<!-- example: scribble/reference/slot/mod_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({7.0, -7.0, 9.5}));
  const auto other = Slot(pluss::make_series({2.0, 2.0, 4.0}));
  std::cout << data.mod(other).tabelize().to_string() << "\n";
  return 0;
}
```

Output

```text
0  1
1  1
2  1.5
ptype: Series
```
<!-- /example -->

### Example 3

A null on either side gives a null; the other positions are computed.

<!-- example: scribble/reference/slot/mod_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({7.0, -7.0, 9.5}), pluss::make_series({true, false, true}));
  const auto other = Slot(pluss::make_series({2.0, 2.0, 4.0}));
  std::cout << data.mod(other).tabelize().to_string() << "\n";
  return 0;
}
```

Output

```text
0  1
1  NULL
2  1.5
ptype: Series
```
<!-- /example -->

### Example 4

An error: the two slots must have the same length.

<!-- example: scribble/reference/slot/mod_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({7.0, -7.0, 9.5}));
  const auto shorter = Slot(pluss::make_series({1.0, 2.0}));
  try {
    std::cout << data.mod(shorter).tabelize().to_string() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "mod: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
mod: Slot::mod(Slot): positional operation requires identical lengths
```
<!-- /example -->

### Example 5

Dividing by zero is not an error: it gives infinity or NaN, which are values and not nulls.

<!-- example: scribble/reference/slot/mod_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({7.0, -7.0, 9.5}));
  const auto out = data.mod(0.0);
  std::cout << out.tabelize().to_string() << "\ninfinite: " << (out.nposinf() + out.nneginf()) << ", nan: " << out.nnan() << "\n";
  return 0;
}
```

Output

```text
0  NaN
1  NaN
2  NaN
ptype: Series
infinite: 0, nan: 3
```
<!-- /example -->

### Example 6

A negative value shows the rule: the quotient rounds down and the remainder takes the sign of the divisor.

<!-- example: scribble/reference/slot/mod_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({-7.0, 7.0}));
  std::cout << "mod(2.0):\n" << data.mod(2.0).tabelize().to_string() << "\nmod(-2.0):\n" << data.mod(-2.0).tabelize().to_string() << "\n";
  return 0;
}
```

Output

```text
mod(2.0):
0  1
1  1
ptype: Series
mod(-2.0):
0  -1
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
- [`rmod`](rmod.md): the same operation with the operands swapped

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="mix.html">
    <span class="label">Previous</span>
    <span class="title">mix</span>
  </a>
  <a class="next-link" href="mode.html">
    <span class="label">Next</span>
    <span class="title">mode</span>
  </a>
</div>
