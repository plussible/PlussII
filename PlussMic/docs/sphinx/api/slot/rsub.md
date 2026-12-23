<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: ed7029e88bb1 -->

# Slot::rsub

[Back to Slot API Reference](../../slot_api_reference)

## Signature

```cpp
pluss::scribble::Slot pluss::scribble::Slot::rsub(double other) const
pluss::scribble::Slot pluss::scribble::Slot::rsub(const pluss::scribble::Slot& other) const
pluss::scribble::Slot pluss::scribble::Slot::rsub(double other, const pluss::scribble::Policy::Kinds& kinds) const
pluss::scribble::Slot pluss::scribble::Slot::rsub(const pluss::scribble::Slot& other, const pluss::scribble::Policy::Kinds& kinds) const
```

## What It Does

The reflected form of `sub`: the same operation with the operands the other way round, so each result is `other - value`. Use it when the number is on the left and the slot on the right, for example `10 - value`, which `sub` cannot express.

## Parameters

| Parameter | Meaning |
|---|---|
| `other` | The number, or the slot of the same length, combined with every value. The result of each position is `other - value`. |

## Returns

A new `Slot` of the same length. A position that is null on either side is null in the result.

## Errors

Raises `pluss::Error` when `other` is a slot of a different length, when either side holds text, times or durations instead of numbers (a mixed slot is refused), and when a side has no value because it was declared without one.

## Practical Examples

### Example 1

A number applied to every value.

<!-- example: scribble/reference/slot/rsub_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({6.0, 7.5, 9.0}));
  std::cout << data.rsub(2.0).tabelize().to_string() << "\n";
  return 0;
}
```

Output

```text
0  -4
1  -5.5
2  -7
ptype: Series
```
<!-- /example -->

### Example 2

Two slots combine position by position.

<!-- example: scribble/reference/slot/rsub_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({6.0, 7.5, 9.0}));
  const auto other = Slot(pluss::make_series({2.0, 2.0, 4.0}));
  std::cout << data.rsub(other).tabelize().to_string() << "\n";
  return 0;
}
```

Output

```text
0  -4
1  -5.5
2  -5
ptype: Series
```
<!-- /example -->

### Example 3

A null on either side gives a null; the other positions are computed.

<!-- example: scribble/reference/slot/rsub_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({6.0, 7.5, 9.0}), pluss::make_series({true, false, true}));
  const auto other = Slot(pluss::make_series({2.0, 2.0, 4.0}));
  std::cout << data.rsub(other).tabelize().to_string() << "\n";
  return 0;
}
```

Output

```text
0  -4
1  NULL
2  -5
ptype: Series
```
<!-- /example -->

### Example 4

An error: the two slots must have the same length.

<!-- example: scribble/reference/slot/rsub_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({6.0, 7.5, 9.0}));
  const auto shorter = Slot(pluss::make_series({1.0, 2.0}));
  try {
    std::cout << data.rsub(shorter).tabelize().to_string() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "rsub: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
rsub: Slot::rsub(Slot): positional operation requires identical lengths
```
<!-- /example -->

## See Also

- [`add`](add.md): sum
- [`sub`](sub.md): difference
- [`mul`](mul.md): product
- [`div`](div.md): quotient
- [`floordiv`](floordiv.md): rounded-down quotient

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="rpow.html">
    <span class="label">Previous</span>
    <span class="title">rpow</span>
  </a>
  <a class="next-link" href="rtruediv.html">
    <span class="label">Next</span>
    <span class="title">rtruediv</span>
  </a>
</div>
