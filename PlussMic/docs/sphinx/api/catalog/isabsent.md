<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 49759628436f -->

# Catalog::isabsent

[Back to Catalog API Reference](../../catalog_api_reference)

## Signature

```cpp
pluss::kindle::Catalog pluss::kindle::Catalog::isabsent(const TabelizePolicy& policy = {.align = Align::Outer}) const
```

## What It Does

Marks the entries a shorter key does not have. A missing value inside a key is not absent.

## Parameters

| Parameter | Meaning |
|---|---|
| `policy` | How the keys line up; default `Outer` pads to the longest. |

## Returns

A new `Catalog` of true and false.

## Errors

Raises `pluss::Error` when the catalog was declared without a value.

## Practical Examples

### Example 1

Entries a shorter key does not have are true.

<!-- example: kindle/reference/catalog/isabsent_1.cpp -->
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
  std::cout << data.isabsent() << "\n";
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
score                    | Series       | Series[bool]     | 4       | [false, false, false, false]                     
visits                   | Series       | Series[bool]     | 4       | [false, false, true, true]                       
========================================================================================================================
```
<!-- /example -->

### Example 2

Equal lengths: nothing is absent.

<!-- example: kindle/reference/catalog/isabsent_2.cpp -->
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
  std::cout << data.isabsent() << "\n";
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
a                        | Series       | Series[bool]     | 2       | [false, false]                                   
b                        | Series       | Series[bool]     | 2       | [false, false]                                   
========================================================================================================================
```
<!-- /example -->

### Example 3

A missing value is not absent.

<!-- example: kindle/reference/catalog/isabsent_3.cpp -->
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
  std::cout << data.isabsent() << "\n";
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
score                    | Series       | Series[bool]     | 4       | [false, false, false, false]                     
visits                   | Series       | Series[bool]     | 4       | [false, false, false, false]                     
========================================================================================================================
```
<!-- /example -->

### Example 4

`Inner` keeps only the rows every key has.

<!-- example: kindle/reference/catalog/isabsent_4.cpp -->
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
  std::cout << data.isabsent(policy) << "\n";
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
score                    | Series       | Series[bool]     | 2       | [false, false]                                   
visits                   | Series       | Series[bool]     | 2       | [false, false]                                   
========================================================================================================================
```
<!-- /example -->

### Example 5

An error: a catalog declared without a value cannot be used.

<!-- example: kindle/reference/catalog/isabsent_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;

int main() {
  const Catalog data;
  try {
    std::cout << data.isabsent() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "isabsent: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
isabsent: Catalog: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`isnull`](isnull.md): missing values
- [`fillabsent`](fillabsent.md): fill the absent entries

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="invalid.html">
    <span class="label">Previous</span>
    <span class="title">invalid</span>
  </a>
  <a class="next-link" href="isinf.html">
    <span class="label">Next</span>
    <span class="title">isinf</span>
  </a>
</div>
