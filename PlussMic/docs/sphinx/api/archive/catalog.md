<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 3fc8b8551733 -->

# Archive::catalog

[Back to Archive API Reference](../../archive_api_reference)

## Signature

```cpp
pluss::kindle::Catalog pluss::kindle::Archive::catalog(std::int64_t i) const
```

## What It Does

Returns one catalog of the stack by its position (its depth index). A negative index counts from the end, so `-1` is the last catalog.

## Parameters

| Parameter | Meaning |
|---|---|
| `i` | The depth index. Negative values count from the end; the valid range is `-depth()` to `depth() - 1`. |

## Returns

A `Catalog`: the catalog at that depth.

## Errors

Raises `pluss::Error` when the index is outside the stack, and when the archive was declared without a value.

## Practical Examples

### Example 1

The first catalog.

<!-- example: kindle/reference/archive/catalog_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Archive({
      Catalog({{"score", Stream(pluss::make_series({3.0, 1.0, 4.0}))}, {"visits", Stream(pluss::make_series({10.0, 20.0, 30.0}))}}),
      Catalog({{"score", Stream(pluss::make_series({2.0, 7.0, 1.0}))}, {"visits", Stream(pluss::make_series({40.0, 50.0, 60.0}))}}),
  });
  std::cout << data.catalog(0) << "\n";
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
score                    | Series       | Series[float64]  | 3       | [3, 1, 4]                                        
visits                   | Series       | Series[float64]  | 3       | [10, 20, 30]                                     
========================================================================================================================
```
<!-- /example -->

### Example 2

A negative index counts from the end.

<!-- example: kindle/reference/archive/catalog_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Archive({
      Catalog({{"score", Stream(pluss::make_series({3.0, 1.0, 4.0}))}, {"visits", Stream(pluss::make_series({10.0, 20.0, 30.0}))}}),
      Catalog({{"score", Stream(pluss::make_series({2.0, 7.0, 1.0}))}, {"visits", Stream(pluss::make_series({40.0, 50.0, 60.0}))}}),
  });
  std::cout << data.catalog(-1) << "\n";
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
score                    | Series       | Series[float64]  | 3       | [2, 7, 1]                                        
visits                   | Series       | Series[float64]  | 3       | [40, 50, 60]                                     
========================================================================================================================
```
<!-- /example -->

### Example 3

The catalog is an ordinary `Catalog`, so its own methods apply.

<!-- example: kindle/reference/archive/catalog_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Archive({
      Catalog({{"score", Stream(pluss::make_series({3.0, 1.0, 4.0}))}, {"visits", Stream(pluss::make_series({10.0, 20.0, 30.0}))}}),
      Catalog({{"score", Stream(pluss::make_series({2.0, 7.0, 1.0}))}, {"visits", Stream(pluss::make_series({40.0, 50.0, 60.0}))}}),
  });
  std::cout << data.catalog(1).nkeys() << "\n";
  return 0;
}
```

Output

```text
2
```
<!-- /example -->

### Example 4

An error: the index is outside the stack.

<!-- example: kindle/reference/archive/catalog_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Archive({
      Catalog({{"score", Stream(pluss::make_series({3.0, 1.0, 4.0}))}, {"visits", Stream(pluss::make_series({10.0, 20.0, 30.0}))}}),
      Catalog({{"score", Stream(pluss::make_series({2.0, 7.0, 1.0}))}, {"visits", Stream(pluss::make_series({40.0, 50.0, 60.0}))}}),
  });
  try {
    std::cout << data.catalog(5) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "catalog: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
catalog: Archive: index out of bounds. A position counts from 0 up to the length minus 1; size() gives the length.
```
<!-- /example -->

### Example 5

An error: an archive declared without a value cannot be used.

<!-- example: kindle/reference/archive/catalog_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;

int main() {
  const Archive data;
  try {
    std::cout << data.catalog(0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "catalog: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
catalog: Archive: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`dloc`](dloc.md): the same call under the name used with `loc`
- [`loc`](loc.md): read a catalog by its label
- [`catalogs`](catalogs.md): every catalog at once
- [`squeeze`](squeeze.md): the only catalog of a depth-1 archive

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="cast.html">
    <span class="label">Previous</span>
    <span class="title">cast</span>
  </a>
  <a class="next-link" href="catalogs.html">
    <span class="label">Next</span>
    <span class="title">catalogs</span>
  </a>
</div>
