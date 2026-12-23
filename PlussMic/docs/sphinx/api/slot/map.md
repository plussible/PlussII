<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: ccad33ed83f7 -->

# Slot::map

[Back to Slot API Reference](../../slot_api_reference)

## Signature

```cpp
pluss::scribble::Slot pluss::scribble::Slot::map(const std::function<pluss::scribble::SlotValue(const pluss::scribble::SlotValue&)>& fn) const
```

## What It Does

Replaces each present cell with what your function returns for it.

## Parameters

| Parameter | Meaning |
|---|---|
| `fn` | Takes one cell and returns its replacement. |

## Returns

A new `Slot` of the same length.

## Errors

Raises `pluss::Error` when the function is empty, returns nothing, or raises itself.

## Practical Examples

### Example 1

Apply a function to each cell.

<!-- example: scribble/reference/slot/map_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  const auto twice = [](const pluss::scribble::SlotValue& value) { return pluss::scribble::SlotValue(value.as_series() * 2.0); };
  std::cout << data.map(twice) << "\n";
  return 0;
}
```

Output

```text
0  6
1  2
2  8
3  2
4  10
ptype: Series
```
<!-- /example -->

### Example 2

Missing cells are skipped.

<!-- example: scribble/reference/slot/map_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({3.0, 1.0, 4.0}), pluss::make_series({true, false, true}));
  const auto twice = [](const pluss::scribble::SlotValue& value) { return pluss::scribble::SlotValue(value.as_series() * 2.0); };
  std::cout << data.map(twice) << "\n";
  return 0;
}
```

Output

```text
0  6
1  NULL
2  8
ptype: Series
```
<!-- /example -->

### Example 3

An error: the function must suit every cell.

<!-- example: scribble/reference/slot/map_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot::mix({1.0, "fig"});
  const auto twice = [](const pluss::scribble::SlotValue& value) { return pluss::scribble::SlotValue(value.as_series() * 2.0); };
  try {
    std::cout << data.map(twice) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "map: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
map: SlotValue: the cell holds Note, not Series
```
<!-- /example -->

## See Also

- [`transform`](transform.md): also sees missing cells
- [`filter`](filter.md): choose cells

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="lxor.html">
    <span class="label">Previous</span>
    <span class="title">lxor</span>
  </a>
  <a class="next-link" href="matmul.html">
    <span class="label">Next</span>
    <span class="title">matmul</span>
  </a>
</div>
