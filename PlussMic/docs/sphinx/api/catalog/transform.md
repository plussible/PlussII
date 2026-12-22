<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: c2acd568a7be -->

# Catalog::transform

[Back to Catalog API Reference](../../catalog_api_reference)

## Signature

```cpp
pluss::kindle::Catalog pluss::kindle::Catalog::transform(const std::function<pluss::kindle::Stream(const pluss::kindle::Stream&)>& fn) const
```

## What It Does

Applies a function to every key and gives a new catalog of the results; the same as `map`.

## Parameters

| Parameter | Meaning |
|---|---|
| `fn` | A function from a `Stream` to a `Stream`, called once for each key. |

## Returns

A new `Catalog` with the same keys. The original is unchanged.

## Errors

Raises `pluss::Error` when the catalog was declared without a value.

## Practical Examples

### Example 1

Double every key.

<!-- example: kindle/reference/catalog/transform_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"score", Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0}))},
      {"visits", Stream(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  std::cout << data.transform([](const pluss::kindle::Stream& s) { return s * 2.0; }) << "\n";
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
score                    | Series       | Series[float64]  | 4       | [6, 2, 8, 2]                                     
visits                   | Series       | Series[float64]  | 4       | [20, 40, 60, 80]                                 
========================================================================================================================
```
<!-- /example -->

### Example 2

The function sees one whole key at a time, so it can use running values.

<!-- example: kindle/reference/catalog/transform_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"score", Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0}))},
      {"visits", Stream(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  std::cout << data.transform([](const pluss::kindle::Stream& s) { return s.cumsum(); }) << "\n";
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
score                    | Series       | Series[float64]  | 4       | [3, 4, 8, 9]                                     
visits                   | Series       | Series[float64]  | 4       | [10, 30, 60, 100]                                
========================================================================================================================
```
<!-- /example -->

### Example 3

An error: the results must keep the length of the key.

<!-- example: kindle/reference/catalog/transform_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"score", Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0}))},
      {"visits", Stream(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  try {
    std::cout << data.transform([](const pluss::kindle::Stream& s) { return s.head(2); }) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "transform: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
transform: Catalog::transform: output stream length must match input stream length
```
<!-- /example -->

### Example 4

An error: a catalog declared without a value cannot be used.

<!-- example: kindle/reference/catalog/transform_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const Catalog data;
  try {
    std::cout << data.transform([](const pluss::kindle::Stream& s) { return s; }) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "transform: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
transform: Catalog: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`map`](map.md): the same
- [`assign`](assign.md): add one computed key

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="top.html">
    <span class="label">Previous</span>
    <span class="title">top</span>
  </a>
  <a class="next-link" href="transpose.html">
    <span class="label">Next</span>
    <span class="title">transpose</span>
  </a>
</div>
