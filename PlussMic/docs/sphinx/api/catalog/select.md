<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 2f0af2140883 -->

# Catalog::select

[Back to Catalog API Reference](../../catalog_api_reference)

## Signature

```cpp
static pluss::kindle::Catalog pluss::kindle::Catalog::select(pluss::msharp::RangeView::Of<pluss::table::Shelf> conditions, pluss::msharp::RangeView::Of<pluss::kindle::Catalog> choices, const pluss::kindle::Catalog& default_value)
static pluss::kindle::Catalog pluss::kindle::Catalog::select(std::initializer_list<pluss::table::Shelf> conditions, std::initializer_list<pluss::kindle::Catalog> choices, const pluss::kindle::Catalog& default_value)
```

## What It Does

Builds a catalog by choosing, entry by entry, from several catalogs: the first whose condition is true, else the default.

## Parameters

| Parameter | Meaning |
|---|---|
| `conditions` | One Bool column per choice, tried in order; each has one flag per entry. |
| `choices` | The catalogs to take from, one per condition, with the same keys as the default. |
| `default_value` | The catalog used where no condition is true. |

## Returns

A new `Catalog` with the keys of the default.

## Errors

Raises `pluss::Error` when there are no choices, the number of conditions differs from the number of choices, the keys differ, or a condition does not have one flag per entry.

## Practical Examples

### Example 1

Choose each entry from the first choice whose condition is true.

<!-- example: kindle/reference/catalog/select_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto low = Catalog({{"score", Stream(pluss::make_series({0.0, 0.0, 0.0, 0.0}))}, {"visits", Stream(pluss::make_series({0.0, 0.0, 0.0, 0.0}))}});
  const auto data = Catalog({
      {"score", Stream(pluss::make_series({3.0, 1.0, 4.0, 2.0}))},
      {"visits", Stream(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  const auto flags = pluss::table::Shelf(pluss::make_series({true, false, true, false}));
  std::cout << Catalog::select({flags}, {low}, data) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=2
keys: [score, visits]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
score                    | Series       | Series[float64]  | 4       | [0, 1, 0, 2]                                     
visits                   | Series       | Series[float64]  | 4       | [0, 20, 0, 40]                                   
========================================================================================================================
```
<!-- /example -->

### Example 2

Several conditions are tried in order.

<!-- example: kindle/reference/catalog/select_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto zero = Catalog({{"score", Stream(pluss::make_series({0.0, 0.0, 0.0, 0.0}))}, {"visits", Stream(pluss::make_series({0.0, 0.0, 0.0, 0.0}))}});
  const auto one = Catalog({{"score", Stream(pluss::make_series({1.0, 1.0, 1.0, 1.0}))}, {"visits", Stream(pluss::make_series({1.0, 1.0, 1.0, 1.0}))}});
  const auto data = Catalog({
      {"score", Stream(pluss::make_series({3.0, 1.0, 4.0, 2.0}))},
      {"visits", Stream(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  const auto first = pluss::table::Shelf(pluss::make_series({true, false, false, false}));
  const auto second = pluss::table::Shelf(pluss::make_series({true, true, false, false}));
  std::cout << Catalog::select({first, second}, {zero, one}, data) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=2
keys: [score, visits]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
score                    | Series       | Series[float64]  | 4       | [0, 1, 4, 2]                                     
visits                   | Series       | Series[float64]  | 4       | [0, 1, 30, 40]                                   
========================================================================================================================
```
<!-- /example -->

### Example 3

An error: every choice needs the same keys as the default.

<!-- example: kindle/reference/catalog/select_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto other = Catalog({{"x", Stream(pluss::make_series({0.0, 0.0, 0.0, 0.0}))}});
  const auto data = Catalog({
      {"score", Stream(pluss::make_series({3.0, 1.0, 4.0, 2.0}))},
      {"visits", Stream(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  const auto flags = pluss::table::Shelf(pluss::make_series({true, false, true, false}));
  try {
    std::cout << Catalog::select({flags}, {other}, data) << "\
  ";
  } catch (const pluss::Error& e) {
    std::cout << "select: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
select: Catalog::select: all choices must have the same keys and order
```
<!-- /example -->

### Example 4

An error: a condition must have one flag per entry.

<!-- example: kindle/reference/catalog/select_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto low = Catalog({{"score", Stream(pluss::make_series({0.0, 0.0, 0.0, 0.0}))}, {"visits", Stream(pluss::make_series({0.0, 0.0, 0.0, 0.0}))}});
  const auto data = Catalog({
      {"score", Stream(pluss::make_series({3.0, 1.0, 4.0, 2.0}))},
      {"visits", Stream(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  const auto flags = pluss::table::Shelf(pluss::make_series({true, false}));
  try {
    std::cout << Catalog::select({flags}, {low}, data) << "\
  ";
  } catch (const pluss::Error& e) {
    std::cout << "select: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
select: Catalog::select: each choice must be scalar-like or match condition length
```
<!-- /example -->

## See Also

- [`where`](where.md): keep the entries that pass
- [`mask`](mask.md): blank the entries that fail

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
