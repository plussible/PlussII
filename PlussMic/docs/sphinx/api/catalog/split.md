<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 8f6d4daa3faf -->

# Catalog::split

[Back to Catalog API Reference](../../catalog_api_reference)

## Signature

```cpp
std::pair<pluss::kindle::Catalog, pluss::kindle::Catalog> pluss::kindle::Catalog::split(double frac) const
std::pair<pluss::kindle::Catalog, pluss::kindle::Catalog> pluss::kindle::Catalog::split(double frac, pluss::kindle::Axis axis, bool shuffle = false) const
std::pair<pluss::kindle::Catalog, pluss::kindle::Catalog> pluss::kindle::Catalog::split(double frac, const pluss::table::DataFrame::SplitOptions& options) const
std::pair<pluss::kindle::Catalog, pluss::kindle::Catalog> pluss::kindle::Catalog::split(double frac, std::uint64_t random_state, pluss::kindle::Axis axis = pluss::kindle::Axis::Entry, bool shuffle = true) const
```

## What It Does

Cuts a catalog into two parts. `frac` is the share given to the second part, as in `DataFrame::split`: `split(0.2)` gives the first 80 percent and the last 20 percent. Use it for a training and a test set.

## Parameters

| Parameter | Meaning |
|---|---|
| `frac` | The share of the second part, between 0 and 1. |
| `axis` | `Entry` (default) or `Key`. |
| `shuffle` | True mixes before splitting; false (default) keeps the order. |
| `random_state` | The seed of the mix. Giving it turns shuffling on by default. |
| `options` | The three of them in one value. |

### Split options fields

| Field | Type | Default | Effect and when to change it |
|---|---|---|---|
| `axis` | ``pluss::table::Axis`` | `Case` | What is split: `Case` splits the entries, `Feature` the keys. The overloads that take `pluss::kindle::Axis` call them `Entry` and `Key`. |
| `shuffle` | ``bool`` | `false` | True mixes the entries before splitting. |
| `random_state` | ``std::optional<std::uint64_t>`` | `none` | The seed of the mix; the same seed gives the same split. |

## Returns

A pair of `Catalog`: the first part and the second.

## Errors

Raises `pluss::Error` when the catalog was declared without a value.

## Practical Examples

### Example 1

Half and half, in order; the second part gets `frac` of the entries.

<!-- example: kindle/reference/catalog/split_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"v", Stream(pluss::make_series({1.0, 5.0, 9.0, 12.0}))},
      {"w", Stream(pluss::make_series({2.0, 4.0, 6.0, 8.0}))},
  });
  const auto [first, second] = data.split(0.5);
  std::cout << first << "\n" << second << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=2
keys: [v, w]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
v                        | Series       | Series[float64]  | 2       | [1, 5]                                           
w                        | Series       | Series[float64]  | 2       | [2, 4]                                           
========================================================================================================================

========================================================================================================================
kindle::Catalog  keys=2
keys: [v, w]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
v                        | Series       | Series[float64]  | 2       | [9, 12]                                          
w                        | Series       | Series[float64]  | 2       | [6, 8]                                           
========================================================================================================================
```
<!-- /example -->

### Example 2

A share of 0.75 gives the second part three of the four entries.

<!-- example: kindle/reference/catalog/split_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"v", Stream(pluss::make_series({1.0, 5.0, 9.0, 12.0}))},
      {"w", Stream(pluss::make_series({2.0, 4.0, 6.0, 8.0}))},
  });
  const auto [first, second] = data.split(0.75);
  std::cout << first << "\n" << second << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=2
keys: [v, w]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
v                        | Series       | Series[float64]  | 1       | [1]                                              
w                        | Series       | Series[float64]  | 1       | [2]                                              
========================================================================================================================

========================================================================================================================
kindle::Catalog  keys=2
keys: [v, w]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
v                        | Series       | Series[float64]  | 3       | [5, 9, 12]                                       
w                        | Series       | Series[float64]  | 3       | [4, 6, 8]                                        
========================================================================================================================
```
<!-- /example -->

### Example 3

Split the keys instead of the entries.

<!-- example: kindle/reference/catalog/split_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"v", Stream(pluss::make_series({1.0, 5.0, 9.0, 12.0}))},
      {"w", Stream(pluss::make_series({2.0, 4.0, 6.0, 8.0}))},
  });
  const auto [first, second] = data.split(0.5, pluss::kindle::Axis::Key);
  std::cout << first.keys().size() << " " << second.keys().size() << "\n";
  return 0;
}
```

Output

```text
1 1
```
<!-- /example -->

### Example 4

Mix first: the same seed always gives the same split.

<!-- example: kindle/reference/catalog/split_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"v", Stream(pluss::make_series({1.0, 5.0, 9.0, 12.0}))},
      {"w", Stream(pluss::make_series({2.0, 4.0, 6.0, 8.0}))},
  });
  const auto [first, second] = data.split(0.5, 7);
  std::cout << first << "\n" << second << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=2
keys: [v, w]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
v                        | Series       | Series[float64]  | 2       | [12, 1]                                          
w                        | Series       | Series[float64]  | 2       | [8, 2]                                           
========================================================================================================================

========================================================================================================================
kindle::Catalog  keys=2
keys: [v, w]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
v                        | Series       | Series[float64]  | 2       | [9, 5]                                           
w                        | Series       | Series[float64]  | 2       | [6, 4]                                           
========================================================================================================================
```
<!-- /example -->

### Example 5

Through the options.

<!-- example: kindle/reference/catalog/split_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"v", Stream(pluss::make_series({1.0, 5.0, 9.0, 12.0}))},
      {"w", Stream(pluss::make_series({2.0, 4.0, 6.0, 8.0}))},
  });
  pluss::table::DataFrame::SplitOptions options;
  options.shuffle = true;
  options.random_state = 3;
  const auto [first, second] = data.split(0.25, options);
  std::cout << first << "\n" << second << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=2
keys: [v, w]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
v                        | Series       | Series[float64]  | 3       | [12, 9, 1]                                       
w                        | Series       | Series[float64]  | 3       | [8, 6, 2]                                        
========================================================================================================================

========================================================================================================================
kindle::Catalog  keys=2
keys: [v, w]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
v                        | Series       | Series[float64]  | 1       | [5]                                              
w                        | Series       | Series[float64]  | 1       | [4]                                              
========================================================================================================================
```
<!-- /example -->

### Example 6

An error: the share must lie between 0 and 1.

<!-- example: kindle/reference/catalog/split_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"v", Stream(pluss::make_series({1.0, 5.0, 9.0, 12.0}))},
      {"w", Stream(pluss::make_series({2.0, 4.0, 6.0, 8.0}))},
  });
  try {
    const auto [first, second] = data.split(1.5);
    std::cout << first << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "split: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
split: Catalog::split: frac must be in [0, 1]
```
<!-- /example -->

### Example 7

An error: a catalog declared without a value cannot be used.

<!-- example: kindle/reference/catalog/split_7.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;

int main() {
  Catalog none;
  try {
    const auto [first, second] = none.split(0.5);
    std::cout << first << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "split: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
split: Catalog: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`sample`](sample.md): draw entries
- [`take`](take.md): choose by position

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="sort.html">
    <span class="label">Previous</span>
    <span class="title">sort</span>
  </a>
  <a class="next-link" href="sql.html">
    <span class="label">Next</span>
    <span class="title">sql</span>
  </a>
</div>
