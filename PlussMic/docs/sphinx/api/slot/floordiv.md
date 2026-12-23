<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 8822eb8750c1 -->

# Slot::floordiv

[Back to Slot API Reference](../../slot_api_reference)

## Signature

```cpp
pluss::scribble::Slot pluss::scribble::Slot::floordiv(double other) const
pluss::scribble::Slot pluss::scribble::Slot::floordiv(const pluss::scribble::Slot& other) const
pluss::scribble::Slot pluss::scribble::Slot::floordiv(double other, const pluss::scribble::Policy::Kinds& kinds) const
pluss::scribble::Slot pluss::scribble::Slot::floordiv(const pluss::scribble::Slot& other, const pluss::scribble::Policy::Kinds& kinds) const
```

## What It Does

Divides every value by `other` and rounds the result down to a whole number (value // other): 7 // 2 is 3 and -7 // 2 is -4.

## Parameters

| Parameter | Meaning |
|---|---|
| `other` | The number, or the slot of the same length, combined with every value. The result of each position is `value // other`. |

## Returns

A new `Slot` of the same length. A position that is null on either side is null in the result.

## Errors

Raises `pluss::Error` when `other` is a slot of a different length, when either side holds text, times or durations instead of numbers (a mixed slot is refused), and when a side has no value because it was declared without one.

## Practical Examples

### Example 1

A number applied to every value.

<!-- example: scribble/reference/slot/floordiv_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({7.0, -7.0, 9.5}));
  std::cout << data.floordiv(2.0).tabelize().to_string() << "\n";
  return 0;
}
```

Output

```text
0  3
1  -4
2  4
ptype: Series
```
<!-- /example -->

### Example 2

Two slots combine position by position.

<!-- example: scribble/reference/slot/floordiv_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({7.0, -7.0, 9.5}));
  const auto other = Slot(pluss::make_series({2.0, 2.0, 4.0}));
  std::cout << data.floordiv(other).tabelize().to_string() << "\n";
  return 0;
}
```

Output

```text
0  3
1  -4
2  2
ptype: Series
```
<!-- /example -->

### Example 3

A null on either side gives a null; the other positions are computed.

<!-- example: scribble/reference/slot/floordiv_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({7.0, -7.0, 9.5}), pluss::make_series({true, false, true}));
  const auto other = Slot(pluss::make_series({2.0, 2.0, 4.0}));
  std::cout << data.floordiv(other).tabelize().to_string() << "\n";
  return 0;
}
```

Output

```text
0  3
1  NULL
2  2
ptype: Series
```
<!-- /example -->

### Example 4

An error: the two slots must have the same length.

<!-- example: scribble/reference/slot/floordiv_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({7.0, -7.0, 9.5}));
  const auto shorter = Slot(pluss::make_series({1.0, 2.0}));
  try {
    std::cout << data.floordiv(shorter).tabelize().to_string() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "floordiv: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
floordiv: Slot::floordiv(Slot): positional operation requires identical lengths
```
<!-- /example -->

### Example 5

Dividing by zero is not an error: it gives infinity or NaN, which are values and not nulls.

<!-- example: scribble/reference/slot/floordiv_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({7.0, -7.0, 9.5}));
  const auto out = data.floordiv(0.0);
  std::cout << out.tabelize().to_string() << "\ninfinite: " << (out.nposinf() + out.nneginf()) << ", nan: " << out.nnan() << "\n";
  return 0;
}
```

Output

```text
0  inf
1  -inf
2  inf
ptype: Series
infinite: 3, nan: 0
```
<!-- /example -->

### Example 6

A negative value shows the rule: the quotient rounds down and the remainder takes the sign of the divisor.

<!-- example: scribble/reference/slot/floordiv_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({-7.0, 7.0}));
  std::cout << "floordiv(2.0):\n" << data.floordiv(2.0).tabelize().to_string() << "\nfloordiv(-2.0):\n" << data.floordiv(-2.0).tabelize().to_string() << "\n";
  return 0;
}
```

Output

```text
floordiv(2.0):
0  -4
1  3
ptype: Series
floordiv(-2.0):
0  3
1  -4
ptype: Series
```
<!-- /example -->

## See Also

- [`add`](add.md): sum
- [`sub`](sub.md): difference
- [`mul`](mul.md): product
- [`div`](div.md): quotient
- [`mod`](mod.md): remainder
- [`rfloordiv`](rfloordiv.md): the same operation with the operands swapped

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="filter.html">
    <span class="label">Previous</span>
    <span class="title">filter</span>
  </a>
  <a class="next-link" href="flow.html">
    <span class="label">Next</span>
    <span class="title">flow</span>
  </a>
</div>
