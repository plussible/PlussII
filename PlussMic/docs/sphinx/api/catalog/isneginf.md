<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 78ccec960bff -->

# Catalog::isneginf

[Back to Catalog API Reference](../../catalog_api_reference)

## Signature

```cpp
pluss::kindle::Catalog pluss::kindle::Catalog::isneginf() const
```

## What It Does

Gives true where a value is negative infinity, for every key.

## Parameters

None.

## Returns

A new `Catalog` of true and false with the same keys.

## Errors

Raises `pluss::Error` when the catalog was declared without a value.

## Practical Examples

### Example 1

True where a value is negative infinity.

<!-- example: kindle/reference/catalog/isneginf_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"score", Stream(pluss::make_series({3.0, std::numeric_limits<double>::quiet_NaN(), -std::numeric_limits<double>::infinity(), std::numeric_limits<double>::infinity()}))},
      {"visits", Stream(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  std::cout << data.isneginf() << "\n";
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
score                    | Series       | Series[bool]     | 4       | [false, false, true, false]                      
visits                   | Series       | Series[bool]     | 4       | [false, false, false, false]                     
========================================================================================================================
```
<!-- /example -->

### Example 2

A key that is not numbers gives all false.

<!-- example: kindle/reference/catalog/isneginf_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"city", Stream(pluss::make_note({"a", "b"}))},
  });
  std::cout << data.isneginf() << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=1
keys: [city]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
city                     | Series       | Series[bool]     | 2       | [false, false]                                   
========================================================================================================================
```
<!-- /example -->

### Example 3

An error: a catalog declared without a value cannot be used.

<!-- example: kindle/reference/catalog/isneginf_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;

int main() {
  const Catalog data;
  try {
    std::cout << data.isneginf() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "isneginf: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
isneginf: Catalog: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`isposinf`](isposinf.md): the opposite
- [`isnull`](isnull.md): missing values

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="isnan.html">
    <span class="label">Previous</span>
    <span class="title">isnan</span>
  </a>
  <a class="next-link" href="isnull.html">
    <span class="label">Next</span>
    <span class="title">isnull</span>
  </a>
</div>
