<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 8e96b3819546 -->

# Catalog::bucketize

[Back to Catalog API Reference](../../catalog_api_reference)

## Signature

```cpp
pluss::kindle::Catalog pluss::kindle::Catalog::bucketize(pluss::msharp::RangeView::Double bins, pluss::msharp::RangeView::Int labels = {}, bool right = true, bool include_lowest = true) const
pluss::kindle::Catalog pluss::kindle::Catalog::bucketize(std::string_view key, pluss::msharp::RangeView::Double bins, pluss::msharp::RangeView::Int labels = {}, bool right = true, bool include_lowest = true) const
pluss::kindle::Catalog pluss::kindle::Catalog::bucketize(pluss::msharp::RangeView::Of<std::string_view> keys, pluss::msharp::RangeView::Double bins, pluss::msharp::RangeView::Int labels = {}, bool right = true, bool include_lowest = true) const
```

## What It Does

Replaces numbers by the index (or the label) of the bin they fall in. Bins are given by their edges.

## Parameters

| Parameter | Meaning |
|---|---|
| `key / keys` | The key or keys to replace; without it every numeric key. |
| `bins` | The bin edges, in increasing order; `n` edges make `n - 1` bins. |
| `labels` | One label per bin; default the bin numbers from 0. |
| `right` | True (default): a bin includes its right edge; false its left edge. |
| `include_lowest` | True (default): the lowest edge belongs to the first bin. |

## Returns

A new `Catalog`. Keys that are not numbers are left as they are.

## Errors

Raises `pluss::Error` when the catalog was declared without a value.

## Practical Examples

### Example 1

Every numeric key is replaced by the number of its bin; the bins are `(0,5]`, `(5,10]` and `(10,15]`.

<!-- example: kindle/reference/catalog/bucketize_1.cpp -->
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
  std::cout << data.bucketize({0.0, 5.0, 10.0, 15.0}) << "\n";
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
v                        | Series       | Series[int64]    | 4       | [0, 0, 1, 2]                                     
w                        | Series       | Series[int64]    | 4       | [0, 0, 1, 1]                                     
========================================================================================================================
```
<!-- /example -->

### Example 2

Only one key is replaced.

<!-- example: kindle/reference/catalog/bucketize_2.cpp -->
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
  std::cout << data.bucketize("v", {0.0, 5.0, 10.0, 15.0}) << "\n";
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
v                        | Series       | Series[int64]    | 4       | [0, 0, 1, 2]                                     
w                        | Series       | Series[float64]  | 4       | [2, 4, 6, 8]                                     
========================================================================================================================
```
<!-- /example -->

### Example 3

Several keys.

<!-- example: kindle/reference/catalog/bucketize_3.cpp -->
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
  const std::vector<std::string_view> chosen = {"v", "w"};
  std::cout << data.bucketize(chosen, {0.0, 5.0, 10.0, 15.0}) << "\n";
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
v                        | Series       | Series[int64]    | 4       | [0, 0, 1, 2]                                     
w                        | Series       | Series[int64]    | 4       | [0, 0, 1, 1]                                     
========================================================================================================================
```
<!-- /example -->

### Example 4

Give each bin a label instead of its number.

<!-- example: kindle/reference/catalog/bucketize_4.cpp -->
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
  std::cout << data.bucketize("v", {0.0, 5.0, 10.0, 15.0}, {10, 20, 30}) << "\n";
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
v                        | Series       | Series[int64]    | 4       | [10, 10, 20, 30]                                 
w                        | Series       | Series[float64]  | 4       | [2, 4, 6, 8]                                     
========================================================================================================================
```
<!-- /example -->

### Example 5

With `right` false the bins are closed on the left.

<!-- example: kindle/reference/catalog/bucketize_5.cpp -->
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
  std::cout << data.bucketize("v", {0.0, 5.0, 10.0, 15.0}, {}, false, false) << "\n";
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
v                        | Series       | Series[int64]    | 4       | [0, 1, 1, 2]                                     
w                        | Series       | Series[float64]  | 4       | [2, 4, 6, 8]                                     
========================================================================================================================
```
<!-- /example -->

### Example 6

With `include_lowest` the first bin also holds its lower edge: 0 falls in the first bin.

<!-- example: kindle/reference/catalog/bucketize_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"v", Stream(pluss::make_series({0.0, 5.0, 10.0}))},
  });
  std::cout << data.bucketize("v", {0.0, 5.0, 10.0, 15.0}, {}, true, true) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=1
keys: [v]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
v                        | Series       | Series[int64]    | 3       | [0, 0, 1]                                        
========================================================================================================================
```
<!-- /example -->

### Example 7

Values outside every bin become missing.

<!-- example: kindle/reference/catalog/bucketize_7.cpp -->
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
  std::cout << data.bucketize("v", {2.0, 6.0}) << "\n";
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
v                        | Series       | Series[int64]    | 4       | [NULL, 0, NULL, NULL]                            
w                        | Series       | Series[float64]  | 4       | [2, 4, 6, 8]                                     
========================================================================================================================
```
<!-- /example -->

### Example 8

An error: the labels must number one fewer than the bin edges.

<!-- example: kindle/reference/catalog/bucketize_8.cpp -->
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
    std::cout << data.bucketize({0.0, 5.0, 10.0}, {1}) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "bucketize: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
bucketize: Catalog::bucketize: labels size must equal bins.size() - 1
```
<!-- /example -->

### Example 9

An error: a catalog declared without a value cannot be used.

<!-- example: kindle/reference/catalog/bucketize_9.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;

int main() {
  Catalog none;
  try {
    (void)none.bucketize({0.0, 5.0, 10.0, 15.0});
  } catch (const pluss::Error& e) {
    std::cout << "bucketize: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
bucketize: Catalog: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`freq`](freq.md): count the values of a bin
- [`encode`](encode.md): turn bin labels into indicator keys

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="bottom.html">
    <span class="label">Previous</span>
    <span class="title">bottom</span>
  </a>
  <a class="next-link" href="cache_stats.html">
    <span class="label">Next</span>
    <span class="title">cache_stats</span>
  </a>
</div>
