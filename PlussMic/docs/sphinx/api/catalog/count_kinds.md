<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: b1e8fed01194 -->

# Catalog::count_kinds

[Back to Catalog API Reference](../../catalog_api_reference)

## Signature

```cpp
pluss::kindle::Catalog pluss::kindle::Catalog::count_kinds() const
```

## What It Does

Counts, for every key, the missing, NaN, positive infinite, negative infinite and finite values, and the total. The first four never overlap.

## Parameters

None.

## Returns

A new `Catalog` with one entry per kind for each key.

## Errors

Raises `pluss::Error` when the catalog was declared without a value.

## Practical Examples

### Example 1

Counts of each kind of value, for every key.

<!-- example: kindle/reference/catalog/count_kinds_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"score", Stream(pluss::make_series({3.0, std::numeric_limits<double>::quiet_NaN(), -std::numeric_limits<double>::infinity(), std::numeric_limits<double>::infinity(), 5.0}))},
      {"visits", Stream(pluss::make_series({10.0, 20.0, 30.0, 40.0, 50.0}), pluss::make_series({true, true, false, true, true}))},
  });
  std::cout << data.count_kinds() << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=6
keys: [null, nan, posinf, neginf, finite, total]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
null                     | Series       | Series[int64]    | 2       | [0, 1]                                           
nan                      | Series       | Series[int64]    | 2       | [1, 0]                                           
posinf                   | Series       | Series[int64]    | 2       | [1, 0]                                           
neginf                   | Series       | Series[int64]    | 2       | [1, 0]                                           
finite                   | Series       | Series[int64]    | 2       | [2, 4]                                           
total                    | Series       | Series[int64]    | 2       | [5, 5]                                           
========================================================================================================================
```
<!-- /example -->

### Example 2

A clean catalog has only finite values.

<!-- example: kindle/reference/catalog/count_kinds_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"x", Stream(pluss::make_series({1.0, 2.0, 3.0}))},
  });
  std::cout << data.count_kinds() << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=6
keys: [null, nan, posinf, neginf, finite, total]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
null                     | Series       | Series[int64]    | 1       | [0]                                              
nan                      | Series       | Series[int64]    | 1       | [0]                                              
posinf                   | Series       | Series[int64]    | 1       | [0]                                              
neginf                   | Series       | Series[int64]    | 1       | [0]                                              
finite                   | Series       | Series[int64]    | 1       | [3]                                              
total                    | Series       | Series[int64]    | 1       | [3]                                              
========================================================================================================================
```
<!-- /example -->

### Example 3

An error: a catalog declared without a value cannot be used.

<!-- example: kindle/reference/catalog/count_kinds_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;

int main() {
  const Catalog data;
  try {
    std::cout << data.count_kinds() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "count_kinds: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
count_kinds: Catalog: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`isnull`](isnull.md): mark missing values
- [`invalid`](invalid.md): mark all unusable values

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="count.html">
    <span class="label">Previous</span>
    <span class="title">count</span>
  </a>
  <a class="next-link" href="covar.html">
    <span class="label">Next</span>
    <span class="title">covar</span>
  </a>
</div>
