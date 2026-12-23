<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: c0975b7f06c4 -->

# Catalog::isnull

[Back to Catalog API Reference](../../catalog_api_reference)

## Signature

```cpp
pluss::kindle::Catalog pluss::kindle::Catalog::isnull() const
pluss::kindle::Catalog pluss::kindle::Catalog::isnull(const pluss::kindle::TabelizePolicy& policy) const
```

## What It Does

Gives true where a value is missing and false elsewhere, for every key.

## Parameters

| Parameter | Meaning |
|---|---|
| `policy` | How ragged keys line up before the test; without it the keys are tested as they are. Fields as in `fillabsent`. |

## Returns

A new `Catalog` of true and false with the same keys.

## Errors

Raises `pluss::Error` when the catalog was declared without a value.

## Practical Examples

### Example 1

True where a value is missing.

<!-- example: kindle/reference/catalog/isnull_1.cpp -->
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
  std::cout << data.isnull() << "\n";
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
score                    | Series       | Series[bool]     | 4       | [false, true, false, false]                      
visits                   | Series       | Series[bool]     | 4       | [false, false, false, false]                     
========================================================================================================================
```
<!-- /example -->

### Example 2

A catalog without missing values gives all false.

<!-- example: kindle/reference/catalog/isnull_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"x", Stream(pluss::make_series({1.0, 2.0}))},
  });
  std::cout << data.isnull() << "\n";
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
x                        | Series       | Series[bool]     | 2       | [false, false]                                   
========================================================================================================================
```
<!-- /example -->

### Example 3

A policy lines up ragged keys first; the padding is absent, not missing, so it gives false.

<!-- example: kindle/reference/catalog/isnull_3.cpp -->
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
  std::cout << data.isnull(policy) << "\n";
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

An error: a catalog declared without a value cannot be used.

<!-- example: kindle/reference/catalog/isnull_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;

int main() {
  const Catalog data;
  try {
    std::cout << data.isnull() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "isnull: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
isnull: Catalog: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`notnull`](notnull.md): the opposite
- [`isabsent`](isabsent.md): entries a key does not have
- [`shownull`](shownull.md): only the rows that have one

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="isneginf.html">
    <span class="label">Previous</span>
    <span class="title">isneginf</span>
  </a>
  <a class="next-link" href="isposinf.html">
    <span class="label">Next</span>
    <span class="title">isposinf</span>
  </a>
</div>
