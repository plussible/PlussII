<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: ba841be25c56 -->

# Slot::log

[Back to Slot API Reference](../../slot_api_reference)

## Signature

```cpp
pluss::scribble::Slot pluss::scribble::Slot::log() const
pluss::scribble::Slot pluss::scribble::Slot::log(const pluss::scribble::Policy::Kinds& kinds) const
```

## What It Does

Replaces every value with its natural logarithm. Zero gives negative infinity and a negative value gives NaN; both are values, not nulls.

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

The logarithm of 1 is 0 and of e is 1.

<!-- example: scribble/reference/slot/log_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({1.0, 2.718281828459045, 10.0}));
  std::cout << data.log().tabelize().to_string() << "\n";
  return 0;
}
```

Output

```text
0  0
1  1
2  2.302585093
ptype: Series
```
<!-- /example -->

### Example 2

Zero and negative values give infinity and NaN, not an error and not a null.

<!-- example: scribble/reference/slot/log_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({0.0, -1.0, 100.0}));
  const auto out = data.log();
  std::cout << out.tabelize().to_string() << "\nnulls: " << out.nnull() << ", nan: " << out.nnan() << ", neg inf: " << out.nneginf() << "\n";
  return 0;
}
```

Output

```text
0  -inf
1  NaN
2  4.605170186
ptype: Series
nulls: 0, nan: 1, neg inf: 1
```
<!-- /example -->

### Example 3

`Policy::series_only` applies `log` to the number cells of a mixed slot and leaves the text cell as it is.

<!-- example: scribble/reference/slot/log_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto mixed = Slot::mix({2.5, "text", 7.0});
  const auto out = mixed.log(pluss::scribble::Policy::series_only);
  std::cout << out.slice(0, 1).value().to_dbl() << " " << out.slice(1, 2).value().to_str() << " " << out.slice(2, 3).value().to_dbl() << "\n";
  return 0;
}
```

Output

```text
0.916291 text 1.94591
```
<!-- /example -->

### Example 4

An error: a slot that mixes numbers and text is refused unless the number cells are chosen.

<!-- example: scribble/reference/slot/log_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto mixed = Slot::mix({1.5, "text"});
  try {
    std::cout << mixed.log().tabelize().to_string() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "log: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
log: Slot::log: every non-null cell must be numeric Series (pass pluss::scribble::Policy::series_only to use only the number cells of a mixed Slot)
```
<!-- /example -->

## See Also

- [`abs`](abs.md): absolute value
- [`clip`](clip.md): limits values to a range
- [`round`](round.md): rounds to a number of decimals
- [`exp`](exp.md): the exponential

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="le.html">
    <span class="label">Previous</span>
    <span class="title">le</span>
  </a>
  <a class="next-link" href="lor.html">
    <span class="label">Next</span>
    <span class="title">lor</span>
  </a>
</div>
