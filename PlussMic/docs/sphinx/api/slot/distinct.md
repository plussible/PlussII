<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: b63f74da9785 -->

# Slot::distinct

[Back to Slot API Reference](../../slot_api_reference)

## Signature

```cpp
pluss::scribble::Slot pluss::scribble::Slot::distinct(pluss::kindle::DistinctOptions options = {}) const
```

## What It Does

Gives each different value once. Use `freq` when you also want the counts, and `ndistinct` for the number alone.

## Parameters

| Parameter | Meaning |
|---|---|
| `options` | `pluss::kindle::DistinctOptions`, listed below. |

## Options

| Field | Type | Default | Effect |
|---|---|---|---|
| `dropnull` | `bool` | `true` | False keeps one entry for the missing values. |

## Returns

A new `Slot` with one position for each different value.

## Errors

Raises `pluss::Error` when the slot was declared without a value.

## Practical Examples

### Example 1

The first appearance of each value, in order of appearance.

<!-- example: scribble/reference/slot/distinct_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_note({"fig", "apple", "pear", "fig", "kiwi"}));
  std::cout << data.distinct() << "\n";
  return 0;
}
```

Output

```text
0  fig
1  apple
2  pear
3  kiwi
ptype: Note
```
<!-- /example -->

### Example 2

Missing values are dropped by default; `dropnull = false` keeps one.

<!-- example: scribble/reference/slot/distinct_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}), pluss::make_series({true, false, true, true, false}));
  std::cout << data.distinct() << "\n";
  pluss::kindle::DistinctOptions options;
  options.dropnull = false;
  std::cout << data.distinct(options) << "\n";
  return 0;
}
```

Output

```text
0  3
1  4
2  1
ptype: Series

0  3
1  NULL
2  4
3  1
ptype: Series
```
<!-- /example -->

### Example 3

The number of different values is the size of the result, or `ndistinct`.

<!-- example: scribble/reference/slot/distinct_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  std::cout << data.distinct().size() << "\n";
  std::cout << data.ndistinct().to_int() << "\n";
  return 0;
}
```

Output

```text
4
4
```
<!-- /example -->

### Example 4

A mixed slot is refused; keep the cells of one kind first.

<!-- example: scribble/reference/slot/distinct_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto mixed = Slot::mix({1.0, "fig", 1.0, "fig", 2.0});
  try {
    std::cout << mixed.distinct() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "distinct: " << e.message() << "\n";
  }
  const auto numbers = mixed.filter([](const pluss::scribble::SlotValue& value) { return value.kind() == pluss::scribble::SlotKind::Series; });
  std::cout << numbers.distinct() << "\n";
  return 0;
}
```

Output

```text
distinct: Slot::distinct: a mixed slot holds more than one kind of value; take the cells of one kind first
0  1
1  2
ptype: Series
```
<!-- /example -->

### Example 5

An error: a slot declared without a value cannot be used.

<!-- example: scribble/reference/slot/distinct_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const Slot data;
  try {
    std::cout << data.distinct() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "distinct: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
distinct: Slot: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`ndistinct`](ndistinct.md): how many different values
- [`freq`](freq.md): values with their counts
- [`duplicated`](duplicated.md): which positions repeat

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="describe.html">
    <span class="label">Previous</span>
    <span class="title">describe</span>
  </a>
  <a class="next-link" href="div.html">
    <span class="label">Next</span>
    <span class="title">div</span>
  </a>
</div>
