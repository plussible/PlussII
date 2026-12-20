<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 5b1056818d63 -->

# Catalog::sort

[Back to Catalog API Reference](../../catalog_api_reference)

## Signature

```cpp
pluss::kindle::Catalog pluss::kindle::Catalog::sort(std::string_view by_field, bool ascending = true) const
pluss::kindle::Catalog pluss::kindle::Catalog::sort(const char* by_field, bool ascending = true) const
pluss::kindle::CatalogSortBuilder pluss::kindle::Catalog::sort() const
pluss::kindle::CatalogSortBuilder pluss::kindle::Catalog::sort(bool ascending, bool nulls_last = true) const
pluss::kindle::CatalogSortBuilder pluss::kindle::Catalog::sort(const pluss::mic::Policy::Ragged& policy, bool ascending = true, bool nulls_last = true) const
pluss::kindle::Catalog pluss::kindle::Catalog::sort(std::span<const std::string_view> fields, const std::vector<bool>& ascending = {}) const
pluss::kindle::Catalog pluss::kindle::Catalog::sort(std::initializer_list<std::string_view> fields, const std::vector<bool>& ascending = {}) const
pluss::kindle::Catalog pluss::kindle::Catalog::sort(const std::vector<std::string>& fields, const std::vector<bool>& ascending = {}) const
pluss::kindle::Catalog pluss::kindle::Catalog::sort(const NameRange& fields, const std::vector<bool>& ascending = {}) const  pluss::detail::with_name_span(fields, [&](auto names)  sort(names, ascending); })
```

## What It Does

Orders the entries of every key together by the values of one or more keys. Rows stay whole. Use the builder from `sort()` for steps; `arrange` takes the same choices in one call.

## Parameters

| Parameter | Meaning |
|---|---|
| `by_field, fields` | The key, or keys, to sort by, most important first. |
| `ascending` | True (default) sorts smallest first; false largest first. With several keys, one flag for each. |
| `nulls_last` | In the builder forms: true (default) puts missing values after the others, false before. |
| `policy` | A ragged policy for keys of different lengths. |

## Returns

A new `Catalog` for the direct forms; a builder for `sort()` and the policy forms, whose `yield` gives the `Catalog`, `order` the positions, and `head` and `tail` the first or last rows.

## Errors

Raises `pluss::Error` when the catalog was declared without a value.

## Practical Examples

Every overload and option below appears in at least one example:

- Direct sort, both directions
- Several keys with flags
- Builder steps: by, then, asc, desc, order, yield, head, nulls
- An unknown key and an undefined catalog

### Example 1

Sort every key by one key, smallest first. Ties keep their order.

<!-- example: kindle/reference/catalog/sort_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"score", Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0}))},
      {"visits", Stream(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  std::cout << data.sort("score") << "\n";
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
score                    | Series       | Series[float64]  | 4       | [1, 1, 3, 4]                                     
visits                   | Series       | Series[float64]  | 4       | [20, 40, 10, 30]                                 
========================================================================================================================
```
<!-- /example -->

### Example 2

Largest first.

<!-- example: kindle/reference/catalog/sort_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"score", Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0}))},
      {"visits", Stream(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  std::cout << data.sort("score", false) << "\n";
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
score                    | Series       | Series[float64]  | 4       | [4, 3, 1, 1]                                     
visits                   | Series       | Series[float64]  | 4       | [30, 10, 20, 40]                                 
========================================================================================================================
```
<!-- /example -->

### Example 3

Several keys, each with its own direction.

<!-- example: kindle/reference/catalog/sort_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"score", Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0}))},
      {"visits", Stream(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  std::cout << data.sort({"score", "visits"}, {true, false}) << "\n";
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
score                    | Series       | Series[float64]  | 4       | [1, 1, 3, 4]                                     
visits                   | Series       | Series[float64]  | 4       | [40, 20, 10, 30]                                 
========================================================================================================================
```
<!-- /example -->

### Example 4

The builder: choose the keys and direction step by step, then take the result.

<!-- example: kindle/reference/catalog/sort_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"score", Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0}))},
      {"visits", Stream(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  std::cout << data.sort().by("score").desc().yield() << "\n";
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
score                    | Series       | Series[float64]  | 4       | [4, 3, 1, 1]                                     
visits                   | Series       | Series[float64]  | 4       | [30, 10, 20, 40]                                 
========================================================================================================================
```
<!-- /example -->

### Example 5

A second key breaks ties.

<!-- example: kindle/reference/catalog/sort_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"score", Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0}))},
      {"visits", Stream(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  std::cout << data.sort().by("score").then("visits").desc().yield() << "\n";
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
score                    | Series       | Series[float64]  | 4       | [1, 1, 3, 4]                                     
visits                   | Series       | Series[float64]  | 4       | [40, 20, 10, 30]                                 
========================================================================================================================
```
<!-- /example -->

### Example 6

The positions of the sorted order, instead of the data.

<!-- example: kindle/reference/catalog/sort_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"score", Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0}))},
      {"visits", Stream(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  std::cout << data.sort().by("score").order() << "\n";
  return 0;
}
```

Output

```text
0  1
1  3
2  0
3  2
ptype: Series
```
<!-- /example -->

### Example 7

Only the first few rows of the order.

<!-- example: kindle/reference/catalog/sort_7.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"score", Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0}))},
      {"visits", Stream(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  std::cout << data.sort().by("score").head(2) << "\n";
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
score                    | Series       | Series[float64]  | 2       | [1, 1]                                           
visits                   | Series       | Series[float64]  | 2       | [20, 40]                                         
========================================================================================================================
```
<!-- /example -->

### Example 8

With `nulls_last` false, missing values go first (the default is last).

<!-- example: kindle/reference/catalog/sort_8.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"x", Stream(pluss::make_series({3.0, 9.0, 1.0, 2.0}), pluss::make_series({true, false, true, true}))},
      {"y", Stream(pluss::make_series({1.0, 2.0, 3.0, 4.0}))},
  });
  std::cout << data.sort(true, false).by("x").yield() << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=2
keys: [x, y]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
x                        | Series       | Series[float64]  | 4       | [NULL, 1, 2, 3]                                  
y                        | Series       | Series[float64]  | 4       | [2, 3, 4, 1]                                     
========================================================================================================================
```
<!-- /example -->

### Example 9

An error: the key must exist.

<!-- example: kindle/reference/catalog/sort_9.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"score", Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0}))},
      {"visits", Stream(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  try {
    std::cout << data.sort("height") << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "sort: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
sort: Catalog::sort: unknown key 'height'
```
<!-- /example -->

### Example 10

An error: a catalog declared without a value cannot be used.

<!-- example: kindle/reference/catalog/sort_10.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;

int main() {
  const Catalog data;
  try {
    std::cout << data.sort("score") << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "sort: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
sort: Catalog: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`arrange`](arrange.md): sort in one call
- [`rank`](rank.md): positions as numbers
- [`top`](top.md): the largest rows

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="slice.html">
    <span class="label">Previous</span>
    <span class="title">slice</span>
  </a>
  <a class="next-link" href="split.html">
    <span class="label">Next</span>
    <span class="title">split</span>
  </a>
</div>
