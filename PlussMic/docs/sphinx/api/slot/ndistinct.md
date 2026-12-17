<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: fc974589619f -->

# Slot::ndistinct

[Back to Slot API Reference](../../slot_api_reference)

## Signature

```cpp
pluss::scribble::SlotValue pluss::scribble::Slot::ndistinct(pluss::kindle::DistinctOptions options = {}) const
```

## What It Does

Counts the different values. Use `distinct` when you want the values themselves.

## Parameters

| Parameter | Meaning |
|---|---|
| `options` | `pluss::kindle::DistinctOptions`: `dropnull` (default true) leaves missing values out of the count. |

## Returns

A `SlotValue` holding the count.

## Errors

Raises `pluss::Error` when the slot was declared without a value.

## Practical Examples

### Example 1

The number of different values.

<!-- example: scribble/reference/slot/ndistinct_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  std::cout << data.ndistinct().to_int() << "\n";
  return 0;
}
```

Output

```text
4
```
<!-- /example -->

### Example 2

Missing values are left out by default; `dropnull = false` counts them as one.

<!-- example: scribble/reference/slot/ndistinct_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({3.0, 1.0, 4.0}), pluss::make_series({true, false, true}));
  std::cout << data.ndistinct().to_int() << "\n";
  pluss::kindle::DistinctOptions options;
  options.dropnull = false;
  std::cout << data.ndistinct(options).to_int() << "\n";
  return 0;
}
```

Output

```text
2
3
```
<!-- /example -->

### Example 3

Text counts the same way.

<!-- example: scribble/reference/slot/ndistinct_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_note({"fig", "apple", "fig"}));
  std::cout << data.ndistinct().to_int() << "\n";
  return 0;
}
```

Output

```text
2
```
<!-- /example -->

### Example 4

A mixed slot is refused.

<!-- example: scribble/reference/slot/ndistinct_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot::mix({1.5, "fig"});
  try {
    std::cout << data.ndistinct().to_int() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "ndistinct: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
ndistinct: Slot::ndistinct: a mixed slot holds more than one kind of value; take the cells of one kind first
```
<!-- /example -->

### Example 5

An error: a slot declared without a value cannot be used.

<!-- example: scribble/reference/slot/ndistinct_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const Slot data;
  try {
    std::cout << data.ndistinct().to_int() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "ndistinct: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
ndistinct: Slot: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`distinct`](distinct.md): the values
- [`freq`](freq.md): how often each occurs
- [`unique`](unique.md): whether the data is shared, a different question

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="ncases.html">
    <span class="label">Previous</span>
    <span class="title">ncases</span>
  </a>
  <a class="next-link" href="ne.html">
    <span class="label">Next</span>
    <span class="title">ne</span>
  </a>
</div>
