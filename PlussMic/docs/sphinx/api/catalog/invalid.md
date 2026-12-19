<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: e26049f9eb49 -->

# Catalog::invalid

[Back to Catalog API Reference](../../catalog_api_reference)

## Signature

```cpp
pluss::kindle::Catalog pluss::kindle::Catalog::invalid() const
```

## What It Does

Gives true where a value cannot be used as a number: missing, NaN or infinite.

## Parameters

None.

## Returns

A new `Catalog` of true and false.

## Errors

Raises `pluss::Error` when the catalog was declared without a value.

## Practical Examples

### Example 1

True where a value is missing, NaN or infinite.

<!-- example: kindle/reference/catalog/invalid_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"score", Stream(pluss::make_series({3.0, std::numeric_limits<double>::quiet_NaN(), -std::numeric_limits<double>::infinity(), 4.0}))},
      {"visits", Stream(pluss::make_series({10.0, 20.0, 30.0, 40.0}), pluss::make_series({true, true, true, false}))},
  });
  std::cout << data.invalid() << "\n";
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
score                    | Series       | Series[bool]     | 4       | [false, true, true, false]                       
visits                   | Series       | Series[bool]     | 4       | [false, false, false, true]                      
========================================================================================================================
```
<!-- /example -->

### Example 2

An error: a catalog declared without a value cannot be used.

<!-- example: kindle/reference/catalog/invalid_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;

int main() {
  const Catalog data;
  try {
    std::cout << data.invalid() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "invalid: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
invalid: Catalog: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`dropinvalid`](dropinvalid.md): drop those rows
- [`fillinvalid`](fillinvalid.md): fill them

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="interp.html">
    <span class="label">Previous</span>
    <span class="title">interp</span>
  </a>
  <a class="next-link" href="isabsent.html">
    <span class="label">Next</span>
    <span class="title">isabsent</span>
  </a>
</div>
