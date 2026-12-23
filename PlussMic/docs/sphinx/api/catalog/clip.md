<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 5d70e445c55d -->

# Catalog::clip

[Back to Catalog API Reference](../../catalog_api_reference)

## Signature

```cpp
pluss::kindle::Catalog pluss::kindle::Catalog::clip(double min_value, double max_value) const
```

## What It Does

Limits every number to the range from `min_value` to `max_value`: smaller values become the minimum and larger ones the maximum.

## Parameters

| Parameter | Meaning |
|---|---|
| `min_value` | The lowest value kept. |
| `max_value` | The highest value kept. |

## Returns

A new `Catalog`. The original is unchanged.

## Errors

Raises `pluss::Error` when `min_value` is above `max_value`, and when the catalog was declared without a value. Keys that are not numbers are kept as they are.

## Practical Examples

### Example 1

Values outside the range are moved to its edge.

<!-- example: kindle/reference/catalog/clip_1.cpp -->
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
  std::cout << data.clip(2.0, 30.0) << "\n";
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
score                    | Series       | Series[float64]  | 4       | [3, 2, 4, 2]                                     
visits                   | Series       | Series[float64]  | 4       | [10, 20, 30, 30]                                 
========================================================================================================================
```
<!-- /example -->

### Example 2

A range wide enough changes nothing.

<!-- example: kindle/reference/catalog/clip_2.cpp -->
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
  std::cout << data.clip(0.0, 100.0) << "\n";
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
score                    | Series       | Series[float64]  | 4       | [3, 1, 4, 2]                                     
visits                   | Series       | Series[float64]  | 4       | [10, 20, 30, 40]                                 
========================================================================================================================
```
<!-- /example -->

### Example 3

A missing value stays missing.

<!-- example: kindle/reference/catalog/clip_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"x", Stream(pluss::make_series({1.0, 50.0, 9.0}), pluss::make_series({true, false, true}))},
  });
  std::cout << data.clip(2.0, 8.0) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=1
keys: [x]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
x                        | Series       | Series[float64]  | 3       | [2, NULL, 8]                                     
========================================================================================================================
```
<!-- /example -->

### Example 4

An error: the lower limit must not be above the upper.

<!-- example: kindle/reference/catalog/clip_4.cpp -->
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
  try {
    std::cout << data.clip(5.0, 1.0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "clip: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
clip: Catalog::clip: min_value must not be above max_value
```
<!-- /example -->

### Example 5

An error: a catalog declared without a value cannot be used.

<!-- example: kindle/reference/catalog/clip_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;

int main() {
  const Catalog data;
  try {
    std::cout << data.clip(0.0, 1.0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "clip: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
clip: Catalog: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`round`](round.md): round to decimals
- [`abs`](abs.md): absolute value

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="clear_cache.html">
    <span class="label">Previous</span>
    <span class="title">clear_cache</span>
  </a>
  <a class="next-link" href="combine.html">
    <span class="label">Next</span>
    <span class="title">combine</span>
  </a>
</div>
