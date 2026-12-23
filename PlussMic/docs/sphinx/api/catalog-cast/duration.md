<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: a0a7b382808a -->

# CatalogCastAccessor::duration

[Back to CatalogCastAccessor API Reference](../../catalog_cast_accessor_api_reference)

## Signature

```cpp
pluss::kindle::Catalog pluss::kindle::CatalogCastAccessor::duration() const
```

## What It Does

Turns the chosen keys into lengths of time. Numbers and text are both read as whole nanoseconds, so no unit is guessed.

## Parameters

| Parameter | Meaning |
|---|---|
| `(options)` | As for `series`. |

## Returns

A new `Catalog`.

## Errors

Raises `pluss::Error` when the catalog was declared without a value.

## Practical Examples

### Example 1

Numbers and text are read as whole nanoseconds.

<!-- example: kindle/reference/catalog_cast/duration_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({{"ns", Stream(pluss::make_note({"1000000000", "2000"}))}, {"n", Stream(pluss::make_series(std::vector<std::int64_t>{5, 6}))}});
  std::cout << data.cast().duration() << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=2
keys: [ns, n]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
ns                       | Duration     | duration64[ns]   | 2       | [PT1S, PT0.000002S]                              
n                        | Duration     | duration64[ns]   | 2       | [PT0.000000005S, PT0.000000006S]                 
========================================================================================================================
```
<!-- /example -->

### Example 2

An error: numbers that are not whole raise.

<!-- example: kindle/reference/catalog_cast/duration_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({{"n", Stream(pluss::make_series({1.5, 2.0}))}});
  try {
    std::cout << data.cast().duration() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "duration: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
duration: Catalog::cast(Duration): Series source must have Int64 dtype
```
<!-- /example -->

### Example 3

With `invalid` set to `Null`, text that is not a count of nanoseconds becomes missing.

<!-- example: kindle/reference/catalog_cast/duration_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({{"ns", Stream(pluss::make_note({"1500", "pear"}))}});
  pluss::table::ShelfCastOptions options;
  options.invalid = pluss::table::ParseInvalid::Null;
  std::cout << data.cast(options).duration() << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=1
keys: [ns]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
ns                       | Duration     | duration64[ns]   | 2       | [PT0.0000015S, NULL]                             
========================================================================================================================
```
<!-- /example -->

### Example 4

An error: text that is not a count raises with the default options.

<!-- example: kindle/reference/catalog_cast/duration_4.cpp -->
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
    std::cout << data.keys({"n"}).cast().duration() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "duration: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
duration: Catalog::cast(Duration): could not parse exact signed nanoseconds from 'x'
```
<!-- /example -->

### Example 5

An error: a catalog declared without a value cannot be used.

<!-- example: kindle/reference/catalog_cast/duration_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;

int main() {
  Catalog none;
  try {
    std::cout << none.cast().duration() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "duration: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
duration: Catalog: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`series`](series.md): to numbers
- [`timeline`](timeline.md): to points in time

<div class="pluss-inline-prev-next">
  <a class="next-link" href="note.html">
    <span class="label">Next</span>
    <span class="title">note</span>
  </a>
</div>
