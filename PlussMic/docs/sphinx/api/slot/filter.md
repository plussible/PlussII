<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: f255e129673c -->

# Slot::filter

[Back to Slot API Reference](../../slot_api_reference)

## Signature

```cpp
pluss::scribble::Slot pluss::scribble::Slot::filter(const std::function<bool(const pluss::scribble::SlotValue&)>& predicate) const
pluss::scribble::Slot pluss::scribble::Slot::filter(const pluss::table::Shelf& bool_mask) const
```

## What It Does

Keeps the positions whose mask entry is true. It also accepts a function that is asked about each value.

## Parameters

| Parameter | Meaning |
|---|---|
| `bool_mask` | One true or false for each position, as a `pluss::Series` or a `pluss::table::Shelf`. |
| `predicate` | A function that receives each value as a `pluss::scribble::SlotValue` and returns true to keep it. |

## Returns

A new `Slot`. The original is unchanged.

## Errors

Raises `pluss::Error` when the mask length differs from the slot length, and when the slot was declared without a value.

## Practical Examples

### Example 1

A mask written out.

<!-- example: scribble/reference/slot/filter_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  const auto keep = pluss::make_series({true, false, true, false, true});
  std::cout << data.filter(keep) << "\n";
  return 0;
}
```

Output

```text
0  3
1  4
2  5
ptype: Series
```
<!-- /example -->

### Example 2

The mask may also be a `Shelf` column.

<!-- example: scribble/reference/slot/filter_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  const auto keep = pluss::table::Shelf(pluss::make_series({false, true, true, false, false}));
  std::cout << data.filter(keep) << "\n";
  return 0;
}
```

Output

```text
0  1
1  4
ptype: Series
```
<!-- /example -->

### Example 3

A kept position that was missing stays missing.

<!-- example: scribble/reference/slot/filter_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}), pluss::make_series({true, false, true, true, false}));
  const auto keep = pluss::make_series({true, true, false, false, true});
  std::cout << data.filter(keep) << "\n";
  return 0;
}
```

Output

```text
0  3
1  NULL
2  NULL
ptype: Series
```
<!-- /example -->

### Example 4

A function of each value can choose instead of a mask.

<!-- example: scribble/reference/slot/filter_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  const auto big = data.filter([](const pluss::scribble::SlotValue& value) { return value.to_dbl() > 2.0; });
  std::cout << big << "\n";
  return 0;
}
```

Output

```text
0  3
1  4
2  5
ptype: Series
```
<!-- /example -->

### Example 5

An error: the mask needs one entry for each position.

<!-- example: scribble/reference/slot/filter_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  const auto keep = pluss::make_series({true, false});
  try {
    std::cout << data.filter(keep) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "filter: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
filter: Slot::filter: bool mask length mismatch
```
<!-- /example -->

## See Also

- [`take`](take.md): chosen positions
- [`put`](put.md): replace values where a mask is true
- [`dropnull`](dropnull.md): remove missing values

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="fillposinf.html">
    <span class="label">Previous</span>
    <span class="title">fillposinf</span>
  </a>
  <a class="next-link" href="floordiv.html">
    <span class="label">Next</span>
    <span class="title">floordiv</span>
  </a>
</div>
