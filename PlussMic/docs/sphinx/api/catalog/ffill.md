<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 1be5cf8689a7 -->

# Catalog::ffill

[Back to Catalog API Reference](../../catalog_api_reference)

## Signature

```cpp
pluss::kindle::Catalog pluss::kindle::Catalog::ffill() const
```

## What It Does

Fills each missing value with the last present value before it, key by key.

## Parameters

None.

## Returns

A new `Catalog`. The original is unchanged.

## Errors

Raises `pluss::Error` when the catalog was declared without a value.

## Practical Examples

### Example 1

Carry the last present value forward.

<!-- example: kindle/reference/catalog/ffill_1.cpp -->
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
  std::cout << data.ffill() << "\n";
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
score                    | Series       | Series[float64]  | 4       | [3, 3, 4, 2]                                     
visits                   | Series       | Series[float64]  | 4       | [10, 20, 30, 40]                                 
========================================================================================================================
```
<!-- /example -->

### Example 2

A leading gap stays missing: there is nothing before it.

<!-- example: kindle/reference/catalog/ffill_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"x", Stream(pluss::make_series({1.0, 2.0, 3.0, 4.0}), pluss::make_series({false, true, false, true}))},
  });
  std::cout << data.ffill() << "\n";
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
x                        | Series       | Series[float64]  | 4       | [NULL, 2, 2, 4]                                  
========================================================================================================================
```
<!-- /example -->

### Example 3

Each key is filled on its own.

<!-- example: kindle/reference/catalog/ffill_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"x", Stream(pluss::make_series({1.0, 2.0, 3.0, 4.0}), pluss::make_series({true, false, true, true}))},
      {"y", Stream(pluss::make_series({5.0, 6.0, 7.0, 8.0}), pluss::make_series({true, true, false, true}))},
  });
  std::cout << data.ffill() << "\n";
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
x                        | Series       | Series[float64]  | 4       | [1, 1, 3, 4]                                     
y                        | Series       | Series[float64]  | 4       | [5, 6, 6, 8]                                     
========================================================================================================================
```
<!-- /example -->

### Example 4

An error: a catalog declared without a value cannot be used.

<!-- example: kindle/reference/catalog/ffill_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;

int main() {
  const Catalog data;
  try {
    std::cout << data.ffill() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "ffill: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
ffill: Catalog: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`bfill`](bfill.md): fill from after
- [`fillnull`](fillnull.md): fill with a fixed value
- [`interp`](interp.md): fill by interpolation

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="featurize.html">
    <span class="label">Previous</span>
    <span class="title">featurize</span>
  </a>
  <a class="next-link" href="fillabsent.html">
    <span class="label">Next</span>
    <span class="title">fillabsent</span>
  </a>
</div>
