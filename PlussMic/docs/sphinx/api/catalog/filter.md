<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: fc87e631b81d -->

# Catalog::filter

[Back to Catalog API Reference](../../catalog_api_reference)

## Signature

```cpp
pluss::kindle::Catalog pluss::kindle::Catalog::filter(const pluss::Series& condition) const
```

## What It Does

Keeps the entries where the condition is true, from every key at once. Same result as `where`.

## Parameters

| Parameter | Meaning |
|---|---|
| `condition` | A Bool `Series` with one flag per entry. |

## Returns

A new `Catalog`. The original is unchanged.

## Errors

Raises `pluss::Error` when the catalog was declared without a value.

## Practical Examples

### Example 1

Entries where the flag is true.

<!-- example: kindle/reference/catalog/filter_1.cpp -->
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
  const auto flags = pluss::make_series({true, false, true, false});
  std::cout << data.filter(flags) << "\n";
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
score                    | Series       | Series[float64]  | 2       | [3, 4]                                           
visits                   | Series       | Series[float64]  | 2       | [10, 30]                                         
========================================================================================================================
```
<!-- /example -->

### Example 2

A condition built from the data itself.

<!-- example: kindle/reference/catalog/filter_2.cpp -->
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
  const auto flags = data.keys("score").to_shelf().as_series() > 1.5;
  std::cout << data.filter(flags) << "\n";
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
score                    | Series       | Series[float64]  | 3       | [3, 4, 2]                                        
visits                   | Series       | Series[float64]  | 3       | [10, 30, 40]                                     
========================================================================================================================
```
<!-- /example -->

### Example 3

All false gives empty keys.

<!-- example: kindle/reference/catalog/filter_3.cpp -->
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
  const auto flags = pluss::make_series({false, false, false, false});
  std::cout << data.filter(flags) << "\n";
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

### Example 4

An error: the condition must have as many entries as the catalog.

<!-- example: kindle/reference/catalog/filter_4.cpp -->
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
  const auto flags = pluss::make_series({true, false});
  try {
    std::cout << data.filter(flags) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "filter: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
filter: Catalog::filter: the condition needs one flag per row
```
<!-- /example -->

### Example 5

An error: a catalog declared without a value cannot be used.

<!-- example: kindle/reference/catalog/filter_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;

int main() {
  const Catalog data;
  try {
    const auto flags = pluss::make_series({true});
    std::cout << data.filter(flags) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "filter: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
filter: Catalog: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`where`](where.md): the same
- [`mask`](mask.md): keep the shape, blank the rest

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="fillposinf.html">
    <span class="label">Previous</span>
    <span class="title">fillposinf</span>
  </a>
  <a class="next-link" href="fingerprint.html">
    <span class="label">Next</span>
    <span class="title">fingerprint</span>
  </a>
</div>
