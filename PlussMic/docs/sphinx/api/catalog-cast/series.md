<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: ca2320a990ce -->

# CatalogCastAccessor::series

[Back to CatalogCastAccessor API Reference](../../catalog_cast_accessor_api_reference)

## Signature

```cpp
pluss::kindle::Catalog pluss::kindle::CatalogCastAccessor::series() const
```

## What It Does

Turns the chosen keys into numbers. A key already made of numbers keeps its values (and takes `series_dtype` when given); text is read as a number, and text that is not a number becomes missing.

## Parameters

| Parameter | Meaning |
|---|---|
| `(options)` | Given to `Catalog::cast` or `keys(...).cast`: `series_dtype` picks the number type, `invalid` chooses `Raise` (default) or `Null` for text that cannot be read as a date or a duration (it has no effect on `series`), `format` gives the layout for dates. |

## Returns

A new `Catalog` with those keys as numbers.

## Errors

Raises `pluss::Error` when the catalog was declared without a value.

## Practical Examples

### Example 1

Cast the keys of text to numbers.

<!-- example: kindle/reference/catalog_cast/series_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({{"n", Stream(pluss::make_note({"1", "2.5"}))}});
  std::cout << data.cast().series() << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=1
keys: [n]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
n                        | Series       | Series[float64]  | 2       | [1, 2.5]                                         
========================================================================================================================
```
<!-- /example -->

### Example 2

Text that is not a number becomes missing; it never raises.

<!-- example: kindle/reference/catalog_cast/series_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"n", Stream(pluss::make_note({"1", "2", "x"}))},
      {"v", Stream(pluss::make_series({1.0, 2.0, 3.0}))},
      {"when", Stream(pluss::make_note({"2024-01-01", "2024-02-01", "2024-03-01"}))},
  });
  std::cout << data.keys({"n"}).cast().series() << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=1
keys: [n]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
n                        | Series       | Series[float64]  | 3       | [1, 2, NULL]                                     
========================================================================================================================
```
<!-- /example -->

### Example 3

Choose the number type with `series_dtype`.

<!-- example: kindle/reference/catalog_cast/series_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"n", Stream(pluss::make_note({"1", "2", "x"}))},
      {"v", Stream(pluss::make_series({1.0, 2.0, 3.0}))},
      {"when", Stream(pluss::make_note({"2024-01-01", "2024-02-01", "2024-03-01"}))},
  });
  pluss::table::ShelfCastOptions options;
  options.series_dtype = pluss::ScalarType::Int64;
  std::cout << data.keys({"v"}).cast(options).series() << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=1
keys: [v]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
v                        | Series       | Series[int64]    | 3       | [1, 2, 3]                                        
========================================================================================================================
```
<!-- /example -->

### Example 4

Only the chosen keys are cast; the others are kept.

<!-- example: kindle/reference/catalog_cast/series_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"n", Stream(pluss::make_note({"1", "2", "x"}))},
      {"v", Stream(pluss::make_series({1.0, 2.0, 3.0}))},
      {"when", Stream(pluss::make_note({"2024-01-01", "2024-02-01", "2024-03-01"}))},
  });
  std::cout << data.keys({"n"}).cast().series() << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=1
keys: [n]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
n                        | Series       | Series[float64]  | 3       | [1, 2, NULL]                                     
========================================================================================================================
```
<!-- /example -->

### Example 5

An error: a catalog declared without a value cannot be used.

<!-- example: kindle/reference/catalog_cast/series_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;

int main() {
  Catalog none;
  try {
    std::cout << none.cast().series() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "series: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
series: Catalog: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`note`](note.md): to text
- [`timeline`](timeline.md): to points in time
- [`duration`](duration.md): to lengths of time

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="note.html">
    <span class="label">Previous</span>
    <span class="title">note</span>
  </a>
  <a class="next-link" href="timeline.html">
    <span class="label">Next</span>
    <span class="title">timeline</span>
  </a>
</div>
