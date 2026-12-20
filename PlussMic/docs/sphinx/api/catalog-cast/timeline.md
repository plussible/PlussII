<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 0ae330b7d3cb -->

# CatalogCastAccessor::timeline

[Back to CatalogCastAccessor API Reference](../../catalog_cast_accessor_api_reference)

## Signature

```cpp
pluss::kindle::Catalog pluss::kindle::CatalogCastAccessor::timeline() const
```

## What It Does

Turns the chosen keys into points in time.

## Parameters

| Parameter | Meaning |
|---|---|
| `(options)` | As for `series`; `format` is the layout of the text. |

## Returns

A new `Catalog`.

## Errors

Raises `pluss::Error` when the catalog was declared without a value.

## Practical Examples

### Example 1

Text in the date form `YYYY-MM-DD`.

<!-- example: kindle/reference/catalog_cast/timeline_1.cpp -->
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
  std::cout << data.keys({"when"}).cast().timeline() << "\n";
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
when                     | Timeline     | Timeline         | 3       | [2024-01-01T00:00:00.000~, 2024-02-01T00:00:00.0~
========================================================================================================================
```
<!-- /example -->

### Example 2

A format that tells how the text is laid out.

<!-- example: kindle/reference/catalog_cast/timeline_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({{"d", Stream(pluss::make_note({"01/02/2024"}))}});
  pluss::table::ShelfCastOptions options;
  options.format = "%d/%m/%Y";
  std::cout << data.cast(options).timeline() << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=1
keys: [d]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
d                        | Timeline     | Timeline         | 1       | [2024-02-01T00:00:00.000~]                       
========================================================================================================================
```
<!-- /example -->

### Example 3

With `invalid` set to `Null`, text that is not a date becomes missing.

<!-- example: kindle/reference/catalog_cast/timeline_3.cpp -->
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
  options.invalid = pluss::table::ParseInvalid::Null;
  std::cout << data.keys({"n"}).cast(options).timeline() << "\n";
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
n                        | Timeline     | Timeline         | 3       | [NULL, NULL, NULL]                               
========================================================================================================================
```
<!-- /example -->

### Example 4

An error: text that is not a date raises with the default options.

<!-- example: kindle/reference/catalog_cast/timeline_4.cpp -->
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
  try {
    std::cout << data.keys({"n"}).cast().timeline() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "timeline: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
timeline: Catalog::cast(Timeline): moment: failed to parse datetime
```
<!-- /example -->

### Example 5

An error: a catalog declared without a value cannot be used.

<!-- example: kindle/reference/catalog_cast/timeline_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;

int main() {
  Catalog none;
  try {
    std::cout << none.cast().timeline() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "timeline: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
timeline: Catalog: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`series`](series.md): to numbers
- [`duration`](duration.md): to lengths of time

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="series.html">
    <span class="label">Previous</span>
    <span class="title">series</span>
  </a>
</div>
