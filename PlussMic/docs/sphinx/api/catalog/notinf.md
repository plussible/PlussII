<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 7cada38afe69 -->

# Catalog::notinf

[Back to Catalog API Reference](../../catalog_api_reference)

## Signature

```cpp
pluss::kindle::Catalog pluss::kindle::Catalog::notinf() const
```

## What It Does

Gives true where a value is not infinite, for every key.

## Parameters

None.

## Returns

A new `Catalog` of true and false with the same keys.

## Errors

Raises `pluss::Error` when the catalog was declared without a value.

## Practical Examples

### Example 1

True where a value is not infinite.

<!-- example: kindle/reference/catalog/notinf_1.cpp -->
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
  std::cout << data.notinf() << "\n";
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
score                    | Series       | Series[bool]     | 4       | [true, true, false, false]                       
visits                   | Series       | Series[bool]     | 4       | [true, true, true, true]                         
========================================================================================================================
```
<!-- /example -->

### Example 2

A key that is not numbers gives all true.

<!-- example: kindle/reference/catalog/notinf_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"city", Stream(pluss::make_note({"a", "b"}))},
  });
  std::cout << data.notinf() << "\n";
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
city                     | Series       | Series[bool]     | 2       | [true, true]                                     
========================================================================================================================
```
<!-- /example -->

### Example 3

An error: a catalog declared without a value cannot be used.

<!-- example: kindle/reference/catalog/notinf_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;

int main() {
  const Catalog data;
  try {
    std::cout << data.notinf() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "notinf: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
notinf: Catalog: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`isinf`](isinf.md): the opposite
- [`isnull`](isnull.md): missing values

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="nkeys.html">
    <span class="label">Previous</span>
    <span class="title">nkeys</span>
  </a>
  <a class="next-link" href="notnan.html">
    <span class="label">Next</span>
    <span class="title">notnan</span>
  </a>
</div>
