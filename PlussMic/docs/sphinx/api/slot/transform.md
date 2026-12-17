<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 8f1503811272 -->

# Slot::transform

[Back to Slot API Reference](../../slot_api_reference)

## Signature

```cpp
pluss::scribble::Slot pluss::scribble::Slot::transform(const std::function<pluss::scribble::SlotValue(const pluss::scribble::SlotValue&)>& fn) const
pluss::scribble::Slot pluss::scribble::Slot::transform(const std::function<pluss::scribble::Slot(const pluss::scribble::Slot&)>& fn, pluss::table::ResultShape shape = pluss::table::ResultShape::Preserve) const
```

## What It Does

Applies your function, either cell by cell or to the slot as a whole.

## Parameters

| Parameter | Meaning |
|---|---|
| `fn` | A function of one cell, or of the whole slot. |
| `shape` | For a whole-slot function, the shape the result must have; `Preserve` (default) keeps the length. |

## Returns

A new `Slot`.

## Errors

Raises `pluss::Error` when the function is empty or the result has the wrong shape.

## Practical Examples

### Example 1

A function of each cell, missing ones included.

<!-- example: scribble/reference/slot/transform_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({3.0, 1.0, 4.0}), pluss::make_series({true, false, true}));
  const auto keep = [](const pluss::scribble::SlotValue& value) { return value.is_null() ? pluss::scribble::SlotValue(pluss::make_series({0.0})) : value; };
  std::cout << data.transform(keep) << "\n";
  return 0;
}
```

Output

```text
0  3
1  0
2  4
ptype: Series
```
<!-- /example -->

### Example 2

A function of the whole slot.

<!-- example: scribble/reference/slot/transform_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  const auto twice = [](const Slot& all) { return all.mul(2.0); };
  std::cout << data.transform(twice) << "\n";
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

### Example 3

Say what shape the result must have.

<!-- example: scribble/reference/slot/transform_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  const auto twice = [](const Slot& all) { return all.mul(2.0); };
  std::cout << data.transform(twice, pluss::table::ResultShape::Preserve) << "\n";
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

### Example 4

An error: a result of the wrong shape.

<!-- example: scribble/reference/slot/transform_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  try {
    std::cout << data.transform([](const Slot& all) { return all.head(1); }) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "transform: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
transform: Slot::fold: Preserve requires input length
```
<!-- /example -->

## See Also

- [`map`](map.md): present cells only
- [`flow`](flow.md): any result shape
- [`fold`](fold.md): choose the shape

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="top.html">
    <span class="label">Previous</span>
    <span class="title">top</span>
  </a>
  <a class="next-link" href="truediv.html">
    <span class="label">Next</span>
    <span class="title">truediv</span>
  </a>
</div>
