<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 89a34908eb47 -->

# Catalog::view

[Back to Catalog API Reference](../../catalog_api_reference)

## Signature

```cpp
pluss::kindle::Catalog pluss::kindle::Catalog::view(std::int64_t start, std::int64_t stop) const
```

## What It Does

Selects the rows from `start` up to but not including `stop`. A range that runs past the end stops at the end, and one that ends before it starts is empty. Use `slice` for an independent copy.

## Parameters

| Parameter | Meaning |
|---|---|
| `start` | The first row to keep. |
| `stop` | One past the last row to keep. |

## Returns

A new `Catalog`. The original is unchanged.

## Errors

Raises `pluss::Error` only when the catalog was declared without a value. A range that is empty, or that runs past the end, is not an error.

## Practical Examples

### Example 1

The first rows of every key, a quick look at all of them.

<!-- example: kindle/reference/catalog/view_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"score", Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}))},
      {"visits", Stream(pluss::make_series({10.0, 20.0, 30.0, 40.0, 50.0}))},
  });
  std::cout << data.view(1, 3) << "\n";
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
score                    | Series       | Series[float64]  | 2       | [1, 4]                                           
visits                   | Series       | Series[float64]  | 2       | [20, 30]                                         
========================================================================================================================
```
<!-- /example -->

### Example 2

From the start.

<!-- example: kindle/reference/catalog/view_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"score", Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}))},
      {"visits", Stream(pluss::make_series({10.0, 20.0, 30.0, 40.0, 50.0}))},
  });
  std::cout << data.view(0, 2) << "\n";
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
score                    | Series       | Series[float64]  | 2       | [3, 1]                                           
visits                   | Series       | Series[float64]  | 2       | [10, 20]                                         
========================================================================================================================
```
<!-- /example -->

### Example 3

A range that runs past the end stops at the end.

<!-- example: kindle/reference/catalog/view_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"score", Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}))},
      {"visits", Stream(pluss::make_series({10.0, 20.0, 30.0, 40.0, 50.0}))},
  });
  std::cout << data.view(3, 99) << "\n";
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
score                    | Series       | Series[float64]  | 2       | [1, 5]                                           
visits                   | Series       | Series[float64]  | 2       | [40, 50]                                         
========================================================================================================================
```
<!-- /example -->

### Example 4

A ragged catalog: each key gives what it has in the range.

<!-- example: kindle/reference/catalog/view_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"score", Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}))},
      {"visits", Stream(pluss::make_series({10.0, 20.0, 30.0}))},
  });
  std::cout << data.view(2, 5) << "\n";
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
score                    | Series       | Series[float64]  | 3       | [4, 1, 5]                                        
visits                   | Series       | Series[float64]  | 1       | [30]                                             
========================================================================================================================
```
<!-- /example -->

### Example 5

A range that ends before it starts is empty, not an error.

<!-- example: kindle/reference/catalog/view_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"score", Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}))},
      {"visits", Stream(pluss::make_series({10.0, 20.0, 30.0, 40.0, 50.0}))},
  });
  std::cout << data.view(3, 1) << "\n";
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

### Example 6

An error: a catalog declared without a value cannot be used.

<!-- example: kindle/reference/catalog/view_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;

int main() {
  const Catalog data;
  try {
    std::cout << data.view(0, 2) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "view: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
view: Catalog: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`slice`](slice.md): an independent copy
- [`head`](head.md): the first rows

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="var.html">
    <span class="label">Previous</span>
    <span class="title">var</span>
  </a>
  <a class="next-link" href="where.html">
    <span class="label">Next</span>
    <span class="title">where</span>
  </a>
</div>
