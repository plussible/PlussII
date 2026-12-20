<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 693bbbbd387b -->

# Catalog::query

[Back to Catalog API Reference](../../catalog_api_reference)

## Signature

```cpp
pluss::kindle::Catalog pluss::kindle::Catalog::query(const QueryFn& fn) const
```

## What It Does

Keeps the entries for which a function of the catalog gives true.

## Parameters

| Parameter | Meaning |
|---|---|
| `fn` | A function that takes the catalog and returns a `pluss::Series` of true and false, one for each entry. |

## Returns

A new `Catalog`.

## Errors

Raises `pluss::Error` when the catalog was declared without a value.

## Practical Examples

### Example 1

Keep the entries where a test on the catalog is true.

<!-- example: kindle/reference/catalog/query_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"v", Stream(pluss::make_series({1.0, 5.0, 9.0, 12.0}))},
      {"w", Stream(pluss::make_series({2.0, 4.0, 6.0, 8.0}))},
  });
  std::cout << data.query([](const Catalog& c) { return c.get("v")->to_shelf().as_series() > 4.0; }) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=2
keys: [v, w]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
v                        | Series       | Series[float64]  | 3       | [5, 9, 12]                                       
w                        | Series       | Series[float64]  | 3       | [4, 6, 8]                                        
========================================================================================================================
```
<!-- /example -->

### Example 2

The test may use several keys.

<!-- example: kindle/reference/catalog/query_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"v", Stream(pluss::make_series({1.0, 5.0, 9.0, 12.0}))},
      {"w", Stream(pluss::make_series({2.0, 4.0, 6.0, 8.0}))},
  });
  std::cout << data.query([](const Catalog& c) {
      return (c.get("v")->to_shelf().as_series() > 4.0).logical_and(c.get("w")->to_shelf().as_series() < 8.0);
    }) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=2
keys: [v, w]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
v                        | Series       | Series[float64]  | 2       | [5, 9]                                           
w                        | Series       | Series[float64]  | 2       | [4, 6]                                           
========================================================================================================================
```
<!-- /example -->

### Example 3

An error: the test must give true and false, not numbers.

<!-- example: kindle/reference/catalog/query_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"v", Stream(pluss::make_series({1.0, 5.0, 9.0, 12.0}))},
      {"w", Stream(pluss::make_series({2.0, 4.0, 6.0, 8.0}))},
  });
  try {
    std::cout << data.query([](const Catalog& c) { return c.get("v")->to_shelf().as_series(); }) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "query: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
query: Catalog::query: bool mask dtype must be Bool
```
<!-- /example -->

### Example 4

An error: a catalog declared without a value cannot be used.

<!-- example: kindle/reference/catalog/query_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;

int main() {
  Catalog none;
  try {
    std::cout << none.query([](const Catalog&) { return pluss::make_series({true}); }) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "query: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
query: Catalog: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`filter`](filter.md): give the flags yourself
- [`where`](where.md): keep the catalog's shape

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="put_.html">
    <span class="label">Previous</span>
    <span class="title">put_</span>
  </a>
  <a class="next-link" href="radd.html">
    <span class="label">Next</span>
    <span class="title">radd</span>
  </a>
</div>
