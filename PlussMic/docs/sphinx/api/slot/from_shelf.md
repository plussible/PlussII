<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 4f90befb9347 -->

# Slot::from_shelf

[Back to Slot API Reference](../../slot_api_reference)

## Signature

```cpp
static pluss::scribble::Slot pluss::scribble::Slot::from_shelf(const pluss::table::Shelf& shelf)
```

## What It Does

Builds a `Slot` from a `pluss::table::Shelf`, keeping the values, the missing marks and the name.

## Parameters

| Parameter | Meaning |
|---|---|
| `shelf` | The column to take. |

## Returns

A new `Slot`.

## Errors

Raises `pluss::Error` when the column was declared without data.

## Practical Examples

### Example 1

From a column of numbers.

<!-- example: scribble/reference/slot/from_shelf_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const pluss::table::Shelf shelf(pluss::make_series({1.0, 2.0}));
  std::cout << Slot::from_shelf(shelf) << "\n";
  return 0;
}
```

Output

```text
0  1
1  2
ptype: Series
```
<!-- /example -->

### Example 2

The name and the missing values come across.

<!-- example: scribble/reference/slot/from_shelf_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto shelf = pluss::table::Shelf(pluss::make_series({1.0, 2.0}), pluss::make_series({true, false})).name("price");
  std::cout << Slot::from_shelf(shelf) << "\n";
  return 0;
}
```

Output

```text
0  1
1  NULL
Name: price, ptype: Series
```
<!-- /example -->

### Example 3

Text.

<!-- example: scribble/reference/slot/from_shelf_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const pluss::table::Shelf shelf(pluss::make_note({"fig"}));
  std::cout << Slot::from_shelf(shelf) << "\n";
  return 0;
}
```

Output

```text
0  fig
ptype: Note
```
<!-- /example -->

### Example 4

An error: the column was declared without data.

<!-- example: scribble/reference/slot/from_shelf_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const pluss::table::Shelf shelf;
  try {
    std::cout << Slot::from_shelf(shelf) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "from_shelf: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
from_shelf: Slot::from_shelf: the shelf is undefined. It has no value: it was declared without one, or its value was moved to another variable. Give it a value before passing it.
```
<!-- /example -->

## See Also

- [`tabelize`](tabelize.md): the reverse

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="freq.html">
    <span class="label">Previous</span>
    <span class="title">freq</span>
  </a>
  <a class="next-link" href="ge.html">
    <span class="label">Next</span>
    <span class="title">ge</span>
  </a>
</div>
