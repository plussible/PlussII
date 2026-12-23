<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 30540e23b517 -->

# Catalog::rand

[Back to Catalog API Reference](../../catalog_api_reference)

## Signature

```cpp
pluss::kindle::Catalog pluss::kindle::Catalog::rand(const pluss::kindle::Catalog& other) const
pluss::kindle::Catalog pluss::kindle::Catalog::rand(const pluss::kindle::Catalog& other, const pluss::mic::Policy::Ragged& policy) const
```

## What It Does

The reflected form of `land`: `a.rand(b)` is `b.land(a)`. The result is the same for these symmetric operations.

## Parameters

| Parameter | Meaning |
|---|---|
| `other` | A catalog of true and false with the same keys. |
| `policy` | How a ragged catalog is lined up with the other. |

## Returns

A new `Catalog`. The original is unchanged.

## Errors

Raises `pluss::Error` when the catalog was declared without a value.

## Practical Examples

### Example 1

The right-hand form of the same operation.

<!-- example: kindle/reference/catalog/rand_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"x", Stream(pluss::make_series({1.0, 0.0, 1.0, 0.0}))},
  });
  const auto other = Catalog({
      {"x", Stream(pluss::make_series({1.0, 1.0, 0.0, 0.0}))},
  });
  const auto a = data.gt(0.5);
  const auto b = other.gt(0.5);
  std::cout << a.rand(b) << "\n";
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
x                        | Series       | Series[bool]     | 4       | [true, false, false, false]                      
========================================================================================================================
```
<!-- /example -->

### Example 2

Same result as the `l` form for these symmetric operations.

<!-- example: kindle/reference/catalog/rand_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"x", Stream(pluss::make_series({1.0, 0.0, 1.0, 0.0}))},
  });
  const auto other = Catalog({
      {"x", Stream(pluss::make_series({1.0, 1.0, 0.0, 0.0}))},
  });
  const auto a = data.gt(0.5);
  const auto b = other.gt(0.5);
  std::cout << a.land(b) << "\n";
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
x                        | Series       | Series[bool]     | 4       | [true, false, false, false]                      
========================================================================================================================
```
<!-- /example -->

### Example 3

A policy for a shorter catalog.

<!-- example: kindle/reference/catalog/rand_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"x", Stream(pluss::make_series({1.0, 0.0, 1.0, 0.0}))},
  });
  const auto other = Catalog({
      {"x", Stream(pluss::make_series({1.0, 1.0}))},
  });
  const auto a = data.gt(0.5);
  const auto b = other.gt(0.5);
  pluss::mic::Policy::Ragged policy;
  policy.absent = pluss::mic::Policy::Absent::Null;
  std::cout << a.rand(b, policy) << "\n";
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
x                        | Series       | Series[bool]     | 4       | [true, false, NULL, NULL]                        
========================================================================================================================
```
<!-- /example -->

### Example 4

An error: a catalog declared without a value cannot be used.

<!-- example: kindle/reference/catalog/rand_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;

int main() {
  const Catalog data;
  try {
    std::cout << data.rand(data) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "rand: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
rand: Catalog::rand: undefined catalog. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`land`](land.md): the plain form

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="ragged.html">
    <span class="label">Previous</span>
    <span class="title">ragged</span>
  </a>
  <a class="next-link" href="rank.html">
    <span class="label">Next</span>
    <span class="title">rank</span>
  </a>
</div>
