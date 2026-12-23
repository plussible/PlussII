<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 7bb8ec89b405 -->

# Slot::exp

[Back to Slot API Reference](../../slot_api_reference)

## Signature

```cpp
pluss::scribble::Slot pluss::scribble::Slot::exp() const
pluss::scribble::Slot pluss::scribble::Slot::exp(const pluss::scribble::Policy::Kinds& kinds) const
```

## What It Does

Replaces every value with e raised to that value. It undoes `log`.

## Parameters

| Parameter | Meaning |
|---|---|
| `kinds` | Which cells of a mixed slot the call works on: `pluss::scribble::Policy::series_only` works on the number cells and leaves the others as they are; without it a mixed slot is refused. |

## Returns

A new `Slot` of the same length. Each null stays null.

## Errors

Raises `pluss::Error` when a present cell is not a number (use `pluss::scribble::Policy::series_only` on a mixed slot), and when the slot has no value because it was declared without one.

## Practical Examples

### Example 1

The exponential of 0 is 1 and of 1 is e.

<!-- example: scribble/reference/slot/exp_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({0.0, 1.0, 2.0}));
  std::cout << data.exp().tabelize().to_string() << "\n";
  return 0;
}
```

Output

```text
0  1
1  2.718281828
2  7.389056099
ptype: Series
```
<!-- /example -->

### Example 2

`exp` undoes `log`, up to rounding.

<!-- example: scribble/reference/slot/exp_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({0.5, 2.0, 8.0}));
  const auto back = data.log().exp();
  std::cout << back.tabelize().to_string() << "\n";
  return 0;
}
```

Output

```text
0  0.5
1  2
2  8
ptype: Series
```
<!-- /example -->

### Example 3

`Policy::series_only` applies `exp` to the number cells of a mixed slot and leaves the text cell as it is.

<!-- example: scribble/reference/slot/exp_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto mixed = Slot::mix({2.5, "text", 7.0});
  const auto out = mixed.exp(pluss::scribble::Policy::series_only);
  std::cout << out.slice(0, 1).value().to_dbl() << " " << out.slice(1, 2).value().to_str() << " " << out.slice(2, 3).value().to_dbl() << "\n";
  return 0;
}
```

Output

```text
12.1825 text 1096.63
```
<!-- /example -->

### Example 4

An error: a slot that mixes numbers and text is refused unless the number cells are chosen.

<!-- example: scribble/reference/slot/exp_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto mixed = Slot::mix({1.5, "text"});
  try {
    std::cout << mixed.exp().tabelize().to_string() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "exp: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
exp: Slot::exp: every non-null cell must be numeric Series (pass pluss::scribble::Policy::series_only to use only the number cells of a mixed Slot)
```
<!-- /example -->

## See Also

- [`abs`](abs.md): absolute value
- [`clip`](clip.md): limits values to a range
- [`round`](round.md): rounds to a number of decimals
- [`log`](log.md): the natural logarithm

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="eq.html">
    <span class="label">Previous</span>
    <span class="title">eq</span>
  </a>
  <a class="next-link" href="extract.html">
    <span class="label">Next</span>
    <span class="title">extract</span>
  </a>
</div>
