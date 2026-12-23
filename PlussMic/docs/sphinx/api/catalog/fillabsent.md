<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 5f679e479894 -->

# Catalog::fillabsent

[Back to Catalog API Reference](../../catalog_api_reference)

## Signature

```cpp
pluss::kindle::Catalog pluss::kindle::Catalog::fillabsent(const pluss::mic::FillValue& value, const TabelizePolicy& policy = {.align = Align::Outer}) const
```

## What It Does

Fills the entries a shorter key does not have, so every key reaches the same length. An absent entry is not a missing value: it is past the end of the key.

## Parameters

| Parameter | Meaning |
|---|---|
| `value` | What goes into an absent entry: a number, text or other `pluss::mic::FillValue`. |
| `policy` | How the keys line up first: `align` (`Outer`, the default, uses the longest; other values are refused, since filling needs every entry kept), `align_by`, `fill`, `fill_scalar`, `fills` and the other fields of the tabelize policy. |

## Returns

A new `Catalog` with equal-length keys. The original is unchanged.

## Errors

Raises `pluss::Error` when the catalog was declared without a value.

## Practical Examples

### Example 1

A shorter key is padded to the longest with a value.

<!-- example: kindle/reference/catalog/fillabsent_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"score", Stream(pluss::make_series({3.0, 1.0, 4.0, 2.0}))},
      {"visits", Stream(pluss::make_series({10.0, 20.0}))},
  });
  std::cout << data.fillabsent(0.0) << "\n";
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
visits                   | Series       | Series[float64]  | 4       | [10, 20, 0, 0]                                   
========================================================================================================================
```
<!-- /example -->

### Example 2

Aligned from the tail: the front is padded.

<!-- example: kindle/reference/catalog/fillabsent_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"score", Stream(pluss::make_series({3.0, 1.0, 4.0, 2.0}))},
      {"visits", Stream(pluss::make_series({10.0, 20.0}))},
  });
  pluss::kindle::TabelizePolicy policy;
  policy.align = pluss::kindle::Align::Outer;
  std::cout << data.fillabsent(-1.0, policy) << "\n";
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
visits                   | Series       | Series[float64]  | 4       | [10, 20, -1, -1]                                 
========================================================================================================================
```
<!-- /example -->

### Example 3

An error: `Inner` drops entries instead of keeping them, so filling is refused.

<!-- example: kindle/reference/catalog/fillabsent_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"score", Stream(pluss::make_series({3.0, 1.0, 4.0, 2.0}))},
      {"visits", Stream(pluss::make_series({10.0, 20.0}))},
  });
  pluss::kindle::TabelizePolicy policy;
  policy.align = pluss::kindle::Align::Inner;
  try {
    std::cout << data.fillabsent(0.0, policy) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "fillabsent: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
fillabsent: Catalog::fillabsent: outer alignment is required to retain all entries
```
<!-- /example -->

### Example 4

Equal lengths: nothing to fill.

<!-- example: kindle/reference/catalog/fillabsent_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"a", Stream(pluss::make_series({1.0, 2.0}))},
      {"b", Stream(pluss::make_series({3.0, 4.0}))},
  });
  std::cout << data.fillabsent(0.0) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=2
keys: [a, b]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
a                        | Series       | Series[float64]  | 2       | [1, 2]                                           
b                        | Series       | Series[float64]  | 2       | [3, 4]                                           
========================================================================================================================
```
<!-- /example -->

### Example 5

An error: a catalog declared without a value cannot be used.

<!-- example: kindle/reference/catalog/fillabsent_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;

int main() {
  const Catalog data;
  try {
    std::cout << data.fillabsent(0.0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "fillabsent: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
fillabsent: Catalog: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`isabsent`](isabsent.md): mark the absent entries
- [`fillnull`](fillnull.md): fill missing values

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="ffill.html">
    <span class="label">Previous</span>
    <span class="title">ffill</span>
  </a>
  <a class="next-link" href="fillinf.html">
    <span class="label">Next</span>
    <span class="title">fillinf</span>
  </a>
</div>
