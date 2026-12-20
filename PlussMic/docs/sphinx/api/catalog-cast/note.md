<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: eee14176ef52 -->

# CatalogCastAccessor::note

[Back to CatalogCastAccessor API Reference](../../catalog_cast_accessor_api_reference)

## Signature

```cpp
pluss::kindle::Catalog pluss::kindle::CatalogCastAccessor::note() const
```

## What It Does

Turns the chosen keys into text. Every value has a text form, so this never fails.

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

Numbers become text.

<!-- example: kindle/reference/catalog_cast/note_1.cpp -->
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
  std::cout << data.keys({"v"}).cast().note() << "\n";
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
v                        | Note         | Note             | 3       | [1, 2, 3]                                        
========================================================================================================================
```
<!-- /example -->

### Example 2

Every key at once.

<!-- example: kindle/reference/catalog_cast/note_2.cpp -->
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
  std::cout << data.cast().note() << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=3
keys: [n, v, when]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
n                        | Note         | Note             | 3       | [1, 2, x]                                        
v                        | Note         | Note             | 3       | [1, 2, 3]                                        
when                     | Note         | Note             | 3       | [2024-01-01, 2024-02-01, 2024-03-01]             
========================================================================================================================
```
<!-- /example -->

### Example 3

Dates become text in their usual form.

<!-- example: kindle/reference/catalog_cast/note_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({{"d", Stream(pluss::make_note({"2024-01-01"}))}});
  const auto when = data.cast().timeline();
  std::cout << when.cast().note() << "\n";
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
d                        | Note         | Note             | 1       | [2024-01-01T00:00:00.000~]                       
========================================================================================================================
```
<!-- /example -->

### Example 4

An error: a catalog declared without a value cannot be used.

<!-- example: kindle/reference/catalog_cast/note_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;

int main() {
  Catalog none;
  try {
    std::cout << none.cast().note() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "note: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
note: Catalog: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`series`](series.md): to numbers
- [`timeline`](timeline.md): to points in time

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="duration.html">
    <span class="label">Previous</span>
    <span class="title">duration</span>
  </a>
  <a class="next-link" href="series.html">
    <span class="label">Next</span>
    <span class="title">series</span>
  </a>
</div>
