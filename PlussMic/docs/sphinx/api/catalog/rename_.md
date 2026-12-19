<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 061245b4b47e -->

# Catalog::rename_

[Back to Catalog API Reference](../../catalog_api_reference)

## Signature

```cpp
pluss::kindle::Catalog& pluss::kindle::Catalog::rename_(std::string_view from, std::string_view to)
```

## What It Does

Gives a key a new name in place, like `rename` but changing this catalog and returning it.

## Parameters

| Parameter | Meaning |
|---|---|
| `from, to` | The old name and the new one. |

## Returns

A reference to this catalog.

## Errors

Raises `pluss::Error` when the catalog was declared without a value.

## Practical Examples

### Example 1

Rename in place; the catalog itself changes.

<!-- example: kindle/reference/catalog/rename__1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  auto data = Catalog({
      {"score", Stream(pluss::make_series({3.0, 1.0, 4.0, 2.0}))},
      {"visits", Stream(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  data.rename_("score", "points");
  std::cout << data << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=2
keys: [points, visits]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
points                   | Series       | Series[float64]  | 4       | [3, 1, 4, 2]                                     
visits                   | Series       | Series[float64]  | 4       | [10, 20, 30, 40]                                 
========================================================================================================================
```
<!-- /example -->

### Example 2

The call returns the catalog, so it chains.

<!-- example: kindle/reference/catalog/rename__2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  auto data = Catalog({
      {"score", Stream(pluss::make_series({3.0, 1.0, 4.0, 2.0}))},
      {"visits", Stream(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  data.rename_("score", "points").rename_("visits", "views");
  std::cout << data << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=2
keys: [points, views]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
points                   | Series       | Series[float64]  | 4       | [3, 1, 4, 2]                                     
views                    | Series       | Series[float64]  | 4       | [10, 20, 30, 40]                                 
========================================================================================================================
```
<!-- /example -->

### Example 3

An error: the old name must exist.

<!-- example: kindle/reference/catalog/rename__3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  auto data = Catalog({
      {"score", Stream(pluss::make_series({3.0, 1.0, 4.0, 2.0}))},
      {"visits", Stream(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  try {
    data.rename_("height", "tall");
  } catch (const pluss::Error& e) {
    std::cout << "rename_: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
rename_: Catalog::rename_: unknown key 'height'
```
<!-- /example -->

### Example 4

An error: a catalog declared without a value cannot be used.

<!-- example: kindle/reference/catalog/rename__4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;

int main() {
  Catalog data;
  try {
    data.rename_("a", "b");
  } catch (const pluss::Error& e) {
    std::cout << "rename_: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
rename_: Catalog: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`rename`](rename.md): a new catalog instead

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="rename.html">
    <span class="label">Previous</span>
    <span class="title">rename</span>
  </a>
  <a class="next-link" href="reorder.html">
    <span class="label">Next</span>
    <span class="title">reorder</span>
  </a>
</div>
