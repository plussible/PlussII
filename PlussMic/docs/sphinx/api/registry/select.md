<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 8a320448b9b6 -->

# Registry::select

[Back to Registry API Reference](../../registry_api_reference)

## Signature

```cpp
static pluss::scribble::Registry pluss::scribble::Registry::select(pluss::msharp::RangeView::Of<pluss::table::Shelf> conditions, pluss::msharp::RangeView::Of<pluss::scribble::Registry> choices, const pluss::scribble::Registry& default_value)
static pluss::scribble::Registry pluss::scribble::Registry::select(std::initializer_list<pluss::table::Shelf> conditions, std::initializer_list<pluss::scribble::Registry> choices, const pluss::scribble::Registry& default_value)
```

## What It Does

Builds a registry by choosing, state by state, from several registries: the first whose condition is true, else the default.

## Parameters

| Parameter | Meaning |
|---|---|
| `conditions` | One Bool column per choice, tried in order; each has one flag per state. |
| `choices` | The registries to take from, one per condition, with the same tracks as the default. |
| `default_value` | The registry used where no condition is true. |

## Returns

A new `Registry` with the tracks of the default.

## Errors

Raises `pluss::Error` when there are no choices, the number of conditions differs from the number of choices, the tracks differ, or a condition does not have one flag per state.

## Practical Examples

### Example 1

Choose each state from the first choice whose condition is true.

<!-- example: scribble/reference/registry/select_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto low = Registry({{"score", Slot(pluss::make_series({0.0, 0.0, 0.0, 0.0}))}, {"visits", Slot(pluss::make_series({0.0, 0.0, 0.0, 0.0}))}});
  const auto data = Registry({
      {"score", Slot(pluss::make_series({3.0, 1.0, 4.0, 2.0}))},
      {"visits", Slot(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  const auto flags = pluss::table::Shelf(pluss::make_series({true, false, true, false}));
  std::cout << Registry::select({flags}, {low}, data) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=2
states=4
------------------------------------------------------------------------------------------------------------------------
track  | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
score  | Series | 4      | [0, 1, 0, 2]
visits | Series | 4      | [0, 20, 0, 40]
========================================================================================================================
```
<!-- /example -->

### Example 2

Several conditions are tried in order.

<!-- example: scribble/reference/registry/select_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto zero = Registry({{"score", Slot(pluss::make_series({0.0, 0.0, 0.0, 0.0}))}, {"visits", Slot(pluss::make_series({0.0, 0.0, 0.0, 0.0}))}});
  const auto one = Registry({{"score", Slot(pluss::make_series({1.0, 1.0, 1.0, 1.0}))}, {"visits", Slot(pluss::make_series({1.0, 1.0, 1.0, 1.0}))}});
  const auto data = Registry({
      {"score", Slot(pluss::make_series({3.0, 1.0, 4.0, 2.0}))},
      {"visits", Slot(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  const auto first = pluss::table::Shelf(pluss::make_series({true, false, false, false}));
  const auto second = pluss::table::Shelf(pluss::make_series({true, true, false, false}));
  std::cout << Registry::select({first, second}, {zero, one}, data) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=2
states=4
------------------------------------------------------------------------------------------------------------------------
track  | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
score  | Series | 4      | [0, 1, 4, 2]
visits | Series | 4      | [0, 1, 30, 40]
========================================================================================================================
```
<!-- /example -->

### Example 3

An error: every choice needs the same tracks as the default.

<!-- example: scribble/reference/registry/select_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto other = Registry({{"x", Slot(pluss::make_series({0.0, 0.0, 0.0, 0.0}))}});
  const auto data = Registry({
      {"score", Slot(pluss::make_series({3.0, 1.0, 4.0, 2.0}))},
      {"visits", Slot(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  const auto flags = pluss::table::Shelf(pluss::make_series({true, false, true, false}));
  try {
    std::cout << Registry::select({flags}, {other}, data) << "\
  ";
  } catch (const pluss::Error& e) {
    std::cout << "select: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
select: Registry::select: all choices must have the same tracks and order
```
<!-- /example -->

### Example 4

An error: a condition must have one flag per state.

<!-- example: scribble/reference/registry/select_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto low = Registry({{"score", Slot(pluss::make_series({0.0, 0.0, 0.0, 0.0}))}, {"visits", Slot(pluss::make_series({0.0, 0.0, 0.0, 0.0}))}});
  const auto data = Registry({
      {"score", Slot(pluss::make_series({3.0, 1.0, 4.0, 2.0}))},
      {"visits", Slot(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  const auto flags = pluss::table::Shelf(pluss::make_series({true, false}));
  try {
    std::cout << Registry::select({flags}, {low}, data) << "\
  ";
  } catch (const pluss::Error& e) {
    std::cout << "select: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
select: Slot::select: default length mismatch
```
<!-- /example -->

## See Also

- [`where`](where.md): keep the states that pass
- [`mask`](mask.md): blank the states that fail

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="search.html">
    <span class="label">Previous</span>
    <span class="title">search</span>
  </a>
  <a class="next-link" href="set.html">
    <span class="label">Next</span>
    <span class="title">set</span>
  </a>
</div>
