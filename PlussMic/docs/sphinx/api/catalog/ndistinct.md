<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 74bc79649a5d -->

# Catalog::ndistinct

[Back to Catalog API Reference](../../catalog_api_reference)

## Signature

```cpp
pluss::kindle::Catalog pluss::kindle::Catalog::ndistinct(DistinctOptions options = {}) const
```

## What It Does

Counts the distinct values in each key.

## Parameters

| Parameter | Meaning |
|---|---|
| `options` | `dropnull` (default true) leaves missing values out of the count; false counts them as one more value. |

## Returns

A new `Catalog` with the count for each key.

## Errors

Raises `pluss::Error` when the catalog was declared without a value.

## Practical Examples

### Example 1

How many different values each key holds.

<!-- example: kindle/reference/catalog/ndistinct_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"city", Stream(pluss::make_note({"Accra", "Tema", "Accra", "Ho"}))},
      {"score", Stream(pluss::make_series({3.0, 1.0, 3.0, 2.0}))},
  });
  std::cout << data.ndistinct() << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=2
keys: [city, score]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
city                     | Series       | Series[int64]    | 1       | [3]                                              
score                    | Series       | Series[int64]    | 1       | [3]                                              
========================================================================================================================
```
<!-- /example -->

### Example 2

A missing value is not counted by default.

<!-- example: kindle/reference/catalog/ndistinct_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"x", Stream(pluss::make_series({1.0, 9.0, 1.0, 2.0}), pluss::make_series({true, false, true, true}))},
  });
  std::cout << data.ndistinct() << "\n";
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
x                        | Series       | Series[int64]    | 1       | [2]                                              
========================================================================================================================
```
<!-- /example -->

### Example 3

With `dropnull` false, missing counts as one more.

<!-- example: kindle/reference/catalog/ndistinct_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"x", Stream(pluss::make_series({1.0, 9.0, 1.0, 2.0}), pluss::make_series({true, false, true, true}))},
  });
  pluss::kindle::DistinctOptions options;
  options.dropnull = false;
  std::cout << data.ndistinct(options) << "\n";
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
x                        | Series       | Series[int64]    | 1       | [3]                                              
========================================================================================================================
```
<!-- /example -->

### Example 4

An error: a catalog declared without a value cannot be used.

<!-- example: kindle/reference/catalog/ndistinct_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;

int main() {
  const Catalog data;
  try {
    std::cout << data.ndistinct() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "ndistinct: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
ndistinct: Catalog: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`tally`](tally.md): count each value
- [`count`](count.md): count all values

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="mul.html">
    <span class="label">Previous</span>
    <span class="title">mul</span>
  </a>
  <a class="next-link" href="ne.html">
    <span class="label">Next</span>
    <span class="title">ne</span>
  </a>
</div>
