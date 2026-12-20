<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 8e022be0fde4 -->

# Catalog::cast

[Back to Catalog API Reference](../../catalog_api_reference)

## Signature

```cpp
pluss::kindle::CatalogCastAccessor pluss::kindle::Catalog::cast() const
pluss::kindle::CatalogCastAccessor pluss::kindle::Catalog::cast(const pluss::table::ShelfCastOptions& options) const
pluss::kindle::Catalog pluss::kindle::Catalog::cast(pluss::table::ShelfCastTarget target, const pluss::table::ShelfCastOptions& options = {}) const
```

## What It Does

Starts a conversion of the keys to another kind of value. `cast()` gives an accessor on which you choose the target; the form with a target does it in one call. The accessor and its four targets are described on their own pages.

## Parameters

| Parameter | Meaning |
|---|---|
| `options` | Conversion settings: `series_dtype`, `format` and `invalid` (`Raise` or `Null`). |
| `target` | `Series`, `Note`, `Timeline` or `Duration`, for the one-call form. |

## Returns

A `CatalogCastAccessor`, or with a target a new `Catalog`.

## Errors

Raises `pluss::Error` when the catalog was declared without a value.

## Practical Examples

### Example 1

Every key to numbers, through the accessor.

<!-- example: kindle/reference/catalog/cast_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"a", Stream(pluss::make_note({"1", "2.5"}))},
  });
  std::cout << data.cast().series() << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=1
keys: [a]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
a                        | Series       | Series[float64]  | 2       | [1, 2.5]                                         
========================================================================================================================
```
<!-- /example -->

### Example 2

With options for the conversion.

<!-- example: kindle/reference/catalog/cast_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"a", Stream(pluss::make_note({"1", "x"}))},
  });
  pluss::table::ShelfCastOptions options;
  options.invalid = pluss::table::ParseInvalid::Null;
  std::cout << data.cast(options).series() << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=1
keys: [a]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
a                        | Series       | Series[float64]  | 2       | [1, NULL]                                        
========================================================================================================================
```
<!-- /example -->

### Example 3

The direct form names the target.

<!-- example: kindle/reference/catalog/cast_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"v", Stream(pluss::make_series({1.0, 2.0}))},
  });
  std::cout << data.cast(pluss::table::ShelfCastTarget::Note) << "\n";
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
v                        | Note         | Note             | 2       | [1, 2]                                           
========================================================================================================================
```
<!-- /example -->

### Example 4

The direct form with options.

<!-- example: kindle/reference/catalog/cast_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"v", Stream(pluss::make_series({1.0, 2.0}))},
  });
  pluss::table::ShelfCastOptions options;
  options.series_dtype = pluss::ScalarType::Int64;
  std::cout << data.cast(pluss::table::ShelfCastTarget::Series, options) << "\n";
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
v                        | Series       | Series[int64]    | 2       | [1, 2]                                           
========================================================================================================================
```
<!-- /example -->

### Example 5

Only some keys are cast through `keys`.

<!-- example: kindle/reference/catalog/cast_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"a", Stream(pluss::make_note({"1"}))},
      {"b", Stream(pluss::make_note({"2"}))},
  });
  std::cout << data.keys({"a"}).cast().series() << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=1
keys: [a]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
a                        | Series       | Series[float64]  | 1       | [1]                                              
========================================================================================================================
```
<!-- /example -->

### Example 6

An error: a text that is not a date raises.

<!-- example: kindle/reference/catalog/cast_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"a", Stream(pluss::make_note({"x"}))},
  });
  try {
    std::cout << data.cast(pluss::table::ShelfCastTarget::Timeline) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "cast: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
cast: Catalog::cast: moment: failed to parse datetime
```
<!-- /example -->

### Example 7

An error: a catalog declared without a value cannot be used.

<!-- example: kindle/reference/catalog/cast_7.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;

int main() {
  Catalog none;
  try {
    std::cout << none.cast().series() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "cast: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
cast: Catalog: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="cache_stats.html">
    <span class="label">Previous</span>
    <span class="title">cache_stats</span>
  </a>
  <a class="next-link" href="clean.html">
    <span class="label">Next</span>
    <span class="title">clean</span>
  </a>
</div>
