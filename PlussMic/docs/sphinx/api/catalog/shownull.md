<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 46496d605819 -->

# Catalog::shownull

[Back to Catalog API Reference](../../catalog_api_reference)

## Signature

```cpp
pluss::kindle::Catalog pluss::kindle::Catalog::shownull(pluss::kindle::Axis axis = pluss::kindle::Axis::Entry, bool all = false) const
```

## What It Does

Shows the rows that hold a missing value, or with `Axis::Key` the keys that hold one. An entry a ragged key does not have is absent, not missing, and does not count.

## Parameters

| Parameter | Meaning |
|---|---|
| `axis` | `Entry` (default) selects rows; `Key` selects keys. |
| `all` | False (default) finds rows or keys with any missing value; true finds only those whose existing values are all missing. |

## Returns

A new `Catalog` of the rows (or keys) that were found; empty when there are none.

## Errors

Raises `pluss::Error` when the catalog was declared without a value.

## Practical Examples

### Example 1

The rows that hold a missing value, with every key.

<!-- example: kindle/reference/catalog/shownull_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"score", Stream(pluss::make_series({3.0, 1.0, 4.0, 2.0}), pluss::make_series({true, false, true, true}))},
      {"visits", Stream(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  std::cout << data.shownull() << "\n";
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
score                    | Series       | Series[float64]  | 1       | [NULL]                                           
visits                   | Series       | Series[float64]  | 1       | [20]                                             
========================================================================================================================
```
<!-- /example -->

### Example 2

A catalog without missing values gives no rows.

<!-- example: kindle/reference/catalog/shownull_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"score", Stream(pluss::make_series({3.0, 1.0, 4.0, 2.0}))},
      {"visits", Stream(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  std::cout << data.shownull() << "\n";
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
score                    | Series       | Series[float64]  | 0       | []                                               
visits                   | Series       | Series[float64]  | 0       | []                                               
========================================================================================================================
```
<!-- /example -->

### Example 3

`all` true keeps only rows where every key is missing.

<!-- example: kindle/reference/catalog/shownull_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"a", Stream(pluss::make_series({1.0, 2.0, 3.0}), pluss::make_series({false, false, false}))},
      {"b", Stream(pluss::make_series({1.0, 2.0, 3.0}), pluss::make_series({true, false, true}))},
  });
  std::cout << data.shownull(pluss::kindle::Axis::Entry, true) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=2
keys: [a, b]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
a                        | Series       | Series[float64]  | 1       | [NULL]                                           
b                        | Series       | Series[float64]  | 1       | [NULL]                                           
========================================================================================================================
```
<!-- /example -->

### Example 4

With `Key`, the keys that hold a missing value.

<!-- example: kindle/reference/catalog/shownull_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"score", Stream(pluss::make_series({3.0, 1.0, 4.0, 2.0}), pluss::make_series({true, false, true, true}))},
      {"visits", Stream(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  std::cout << data.shownull(pluss::kindle::Axis::Key) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=1
keys: [score]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
score                    | Series       | Series[float64]  | 4       | [3, NULL, 4, 2]                                  
========================================================================================================================
```
<!-- /example -->

### Example 5

With `Key` and `all`, the keys whose values are all missing.

<!-- example: kindle/reference/catalog/shownull_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"a", Stream(pluss::make_series({1.0, 2.0, 3.0}), pluss::make_series({false, false, false}))},
      {"b", Stream(pluss::make_series({1.0, 2.0, 3.0}), pluss::make_series({true, false, true}))},
  });
  std::cout << data.shownull(pluss::kindle::Axis::Key, true) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=1
keys: [a]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
a                        | Series       | Series[float64]  | 3       | [NULL, NULL, NULL]                               
========================================================================================================================
```
<!-- /example -->

### Example 6

A ragged catalog: a row a key does not have is absent, not missing, and is not shown.

<!-- example: kindle/reference/catalog/shownull_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"score", Stream(pluss::make_series({3.0, 1.0, 4.0, 2.0}), pluss::make_series({true, false, true, true}))},
      {"visits", Stream(pluss::make_series({10.0, 20.0}))},
  });
  std::cout << data.shownull() << "\n";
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
score                    | Series       | Series[float64]  | 1       | [NULL]                                           
visits                   | Series       | Series[float64]  | 1       | [20]                                             
========================================================================================================================
```
<!-- /example -->

### Example 7

An error: a catalog declared without a value cannot be used.

<!-- example: kindle/reference/catalog/shownull_7.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;

int main() {
  const Catalog data;
  try {
    std::cout << data.shownull() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "shownull: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
shownull: Catalog: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`dropnull`](dropnull.md): remove missing values
- [`count_kinds`](count_kinds.md): count the kinds of values

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="show.html">
    <span class="label">Previous</span>
    <span class="title">show</span>
  </a>
  <a class="next-link" href="shuffle.html">
    <span class="label">Next</span>
    <span class="title">shuffle</span>
  </a>
</div>
