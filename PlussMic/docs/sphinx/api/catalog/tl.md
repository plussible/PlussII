<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 27e79b76df2e -->

# Catalog::tl

[Back to Catalog API Reference](../../catalog_api_reference)

## Signature

```cpp
CatalogTimelineAccessor pluss::kindle::Catalog::tl() const
```

## What It Does

Starts the reading of points in time: calendar parts, weekday, rounding, time zones and formatting, applied to every key. Every key must hold points in time. The methods of the accessor are listed in its own reference.

## Parameters

None.

## Returns

A `CatalogTimelineAccessor`.

## Errors

Raises `pluss::Error` when the catalog was declared without a value.

## Practical Examples

### Example 1

Calendar parts of every key, which must hold points in time.

<!-- example: kindle/reference/catalog/tl_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({{"when", Stream(pluss::make_note({"2024-05-01", "2023-01-02"}))}}).cast().timeline();
  std::cout << data.tl().year() << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=1
keys: [when]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
when                     | Series       | Series[int32]    | 2       | [2024, 2023]                                     
========================================================================================================================
```
<!-- /example -->

### Example 2

The month.

<!-- example: kindle/reference/catalog/tl_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({{"when", Stream(pluss::make_note({"2024-05-01", "2023-01-02"}))}}).cast().timeline();
  std::cout << data.tl().month() << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=1
keys: [when]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
when                     | Series       | Series[int32]    | 2       | [5, 1]                                           
========================================================================================================================
```
<!-- /example -->

### Example 3

Weekday names.

<!-- example: kindle/reference/catalog/tl_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({{"when", Stream(pluss::make_note({"2024-05-01", "2023-01-02"}))}}).cast().timeline();
  std::cout << data.tl().weekday_name() << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=1
keys: [when]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
when                     | Note         | Note             | 2       | [Wednesday, Monday]                              
========================================================================================================================
```
<!-- /example -->

### Example 4

An error: a key that is not a point in time.

<!-- example: kindle/reference/catalog/tl_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"city", Stream(pluss::make_note({" Accra ", "tema"}))},
      {"v", Stream(pluss::make_series({1.0, 2.0}))},
  });
  try {
    std::cout << data.tl().year() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "tl: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
tl: Catalog::tl: expected Timeline payload
```
<!-- /example -->

### Example 5

An error: a catalog declared without a value cannot be used.

<!-- example: kindle/reference/catalog/tl_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;

int main() {
  Catalog none;
  try {
    std::cout << none.tl().year() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "tl: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
tl: Catalog: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`cast`](cast.md): turn text into points in time
- [`keys`](keys.md): select keys

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="title_.html">
    <span class="label">Previous</span>
    <span class="title">title_</span>
  </a>
  <a class="next-link" href="to_json.html">
    <span class="label">Next</span>
    <span class="title">to_json</span>
  </a>
</div>
