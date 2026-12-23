<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: e56a6b70b9f1 -->

# Catalog::notnull

[Back to Catalog API Reference](../../catalog_api_reference)

## Signature

```cpp
pluss::kindle::Catalog pluss::kindle::Catalog::notnull(const pluss::kindle::TabelizePolicy& policy) const
pluss::kindle::Catalog pluss::kindle::Catalog::notnull() const
```

## What It Does

Gives true where a value is present and false where it is missing, for every key.

## Parameters

| Parameter | Meaning |
|---|---|
| `policy` | How ragged keys line up before the test; without it the keys are tested as they are. |

## Returns

A new `Catalog` of true and false with the same keys.

## Errors

Raises `pluss::Error` when the catalog was declared without a value.

## Practical Examples

### Example 1

True where a value is present.

<!-- example: kindle/reference/catalog/notnull_1.cpp -->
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
  std::cout << data.notnull() << "\n";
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
score                    | Series       | Series[bool]     | 4       | [true, false, true, true]                        
visits                   | Series       | Series[bool]     | 4       | [true, true, true, true]                         
========================================================================================================================
```
<!-- /example -->

### Example 2

A policy lines up ragged keys first; padding is absent, so it is neither missing nor present, and gives false.

<!-- example: kindle/reference/catalog/notnull_2.cpp -->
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
  std::cout << data.notnull(policy) << "\n";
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
score                    | Series       | Series[bool]     | 4       | [true, true, true, true]                         
visits                   | Series       | Series[bool]     | 4       | [true, true, false, false]                       
========================================================================================================================
```
<!-- /example -->

### Example 3

An error: a catalog declared without a value cannot be used.

<!-- example: kindle/reference/catalog/notnull_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;

int main() {
  const Catalog data;
  try {
    std::cout << data.notnull() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "notnull: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
notnull: Catalog: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`isnull`](isnull.md): the opposite

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="notnan.html">
    <span class="label">Previous</span>
    <span class="title">notnan</span>
  </a>
  <a class="next-link" href="nt.html">
    <span class="label">Next</span>
    <span class="title">nt</span>
  </a>
</div>
