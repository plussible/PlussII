<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 8ac8f9c59bde -->

# Catalog::zoom

[Back to Catalog API Reference](../../catalog_api_reference)

## Signature

```cpp
pluss::kindle::Catalog pluss::kindle::Catalog::zoom(std::int64_t entry_start, std::int64_t entry_stop, std::int64_t key_start, std::int64_t key_stop) const
```

## What It Does

Cuts a block: some entries of some keys, the keys chosen by position.

## Parameters

| Parameter | Meaning |
|---|---|
| `entry_start, entry_stop` | The entries kept: from `entry_start` up to but not including `entry_stop`. |
| `key_start, key_stop` | The keys kept, by position, in the same way. |

## Returns

A new `Catalog`. The original is unchanged.

## Errors

Raises `pluss::Error` when the catalog was declared without a value.

## Practical Examples

### Example 1

A block of entries and keys: entries 1 up to 3, keys 0 up to 1.

<!-- example: kindle/reference/catalog/zoom_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"score", Stream(pluss::make_series({3.0, 1.0, 4.0, 2.0}))},
      {"visits", Stream(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  std::cout << data.zoom(1, 3, 0, 1) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=1
keys: [score]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
score                    | Series       | Series[float64]  | 2       | [1, 4]                                           
========================================================================================================================
```
<!-- /example -->

### Example 2

Every key, some entries.

<!-- example: kindle/reference/catalog/zoom_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"score", Stream(pluss::make_series({3.0, 1.0, 4.0, 2.0}))},
      {"visits", Stream(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  std::cout << data.zoom(0, 2, 0, 2) << "\n";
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
score                    | Series       | Series[float64]  | 2       | [3, 1]                                           
visits                   | Series       | Series[float64]  | 2       | [10, 20]                                         
========================================================================================================================
```
<!-- /example -->

### Example 3

A stop past the end is cut to the end.

<!-- example: kindle/reference/catalog/zoom_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"score", Stream(pluss::make_series({3.0, 1.0, 4.0, 2.0}))},
      {"visits", Stream(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  std::cout << data.zoom(2, 10, 1, 5) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=1
keys: [visits]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
visits                   | Series       | Series[float64]  | 2       | [30, 40]                                         
========================================================================================================================
```
<!-- /example -->

### Example 4

An empty range gives an empty catalog.

<!-- example: kindle/reference/catalog/zoom_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"score", Stream(pluss::make_series({3.0, 1.0, 4.0, 2.0}))},
      {"visits", Stream(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  std::cout << data.zoom(2, 2, 0, 2) << "\n";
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
score                    | Series       | Series[float64]  | 0       | []                                               
visits                   | Series       | Series[float64]  | 0       | []                                               
========================================================================================================================
```
<!-- /example -->

### Example 5

An error: a catalog declared without a value cannot be used.

<!-- example: kindle/reference/catalog/zoom_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;

int main() {
  const Catalog data;
  try {
    std::cout << data.zoom(0, 1, 0, 1) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "zoom: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
zoom: Catalog: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`slice`](slice.md): entries of every key
- [`keys`](keys.md): keys by name

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="where.html">
    <span class="label">Previous</span>
    <span class="title">where</span>
  </a>
</div>
