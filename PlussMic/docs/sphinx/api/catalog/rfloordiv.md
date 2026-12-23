<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 5ae35e419dd4 -->

# Catalog::rfloordiv

[Back to Catalog API Reference](../../catalog_api_reference)

## Signature

```cpp
pluss::kindle::Catalog pluss::kindle::Catalog::rfloordiv(double other) const
```

## What It Does

The number divided by each value, rounded down, for every key. The reflected form of `floordiv`: use it when the number comes first.

## Parameters

| Parameter | Meaning |
|---|---|
| `other` | The number that stands on the left of the operation. |

## Returns

A new `Catalog`. The original is unchanged.

## Errors

Raises `pluss::Error` when the catalog was declared without a value.

## Practical Examples

### Example 1

The number goes on the left of the operation.

<!-- example: kindle/reference/catalog/rfloordiv_1.cpp -->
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
  std::cout << data.rfloordiv(10.0) << "\n";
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
score                    | Series       | Series[float64]  | 4       | [3, 10, 2, 5]                                    
visits                   | Series       | Series[float64]  | 4       | [1, 0, 0, 0]                                     
========================================================================================================================
```
<!-- /example -->

### Example 2

Compare with the method of the same name without the `r`, which puts the number on the right.

<!-- example: kindle/reference/catalog/rfloordiv_2.cpp -->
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
  std::cout << data.floordiv(10.0) << "\n";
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
score                    | Series       | Series[float64]  | 4       | [0, 0, 0, 0]                                     
visits                   | Series       | Series[float64]  | 4       | [1, 2, 3, 4]                                     
========================================================================================================================
```
<!-- /example -->

### Example 3

A missing value stays missing.

<!-- example: kindle/reference/catalog/rfloordiv_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"score", Stream(pluss::make_series({3.0, 1.0, 4.0}), pluss::make_series({true, false, true}))},
  });
  std::cout << data.rfloordiv(10.0) << "\n";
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
score                    | Series       | Series[float64]  | 3       | [3, NULL, 2]                                     
========================================================================================================================
```
<!-- /example -->

### Example 4

A ragged catalog keeps each key's own length.

<!-- example: kindle/reference/catalog/rfloordiv_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"score", Stream(pluss::make_series({3.0, 1.0, 4.0, 2.0}))},
      {"visits", Stream(pluss::make_series({10.0, 20.0, 30.0}))},
  });
  std::cout << data.rfloordiv(10.0) << "\n";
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
score                    | Series       | Series[float64]  | 4       | [3, 10, 2, 5]                                    
visits                   | Series       | Series[float64]  | 3       | [1, 0, 0]                                        
========================================================================================================================
```
<!-- /example -->

### Example 5

An error: a catalog declared without a value cannot be used.

<!-- example: kindle/reference/catalog/rfloordiv_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;

int main() {
  const Catalog data;
  try {
    std::cout << data.rfloordiv(10.0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "rfloordiv: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
rfloordiv: Catalog: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`floordiv`](floordiv.md): the number on the right

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="reshuffle.html">
    <span class="label">Previous</span>
    <span class="title">reshuffle</span>
  </a>
  <a class="next-link" href="rmod.html">
    <span class="label">Next</span>
    <span class="title">rmod</span>
  </a>
</div>
