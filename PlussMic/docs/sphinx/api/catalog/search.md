<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 53911f1f69f2 -->

# Catalog::search

[Back to Catalog API Reference](../../catalog_api_reference)

## Signature

```cpp
CatalogSearchAccessor pluss::kindle::Catalog::search() const
```

## What It Does

Starts the choice of entries by position or by label: `at`, `slice`, `take`, `labels` and `span`.

## Parameters

None.

## Returns

A `CatalogSearchAccessor`.

## Errors

Raises `pluss::Error` when the catalog was declared without a value.

## Practical Examples

### Example 1

One entry by position.

<!-- example: kindle/reference/catalog/search_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto flat = Catalog({{"v", Stream(pluss::make_series({1.0, 2.0, 3.0}))}});
  const auto data = flat.labels().set(pluss::make_note({"a", "b", "c"}));
  std::cout << data.search().at(1) << "\n";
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
v                        | Series       | Series[float64]  | 1       | [2]                                              
========================================================================================================================
```
<!-- /example -->

### Example 2

A range of entries.

<!-- example: kindle/reference/catalog/search_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto flat = Catalog({{"v", Stream(pluss::make_series({1.0, 2.0, 3.0}))}});
  const auto data = flat.labels().set(pluss::make_note({"a", "b", "c"}));
  std::cout << data.search().slice(0, 2) << "\n";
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
v                        | Series       | Series[float64]  | 2       | [1, 2]                                           
========================================================================================================================
```
<!-- /example -->

### Example 3

Entries by position, in the order given.

<!-- example: kindle/reference/catalog/search_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto flat = Catalog({{"v", Stream(pluss::make_series({1.0, 2.0, 3.0}))}});
  const auto data = flat.labels().set(pluss::make_note({"a", "b", "c"}));
  std::cout << data.search().take({2, 0}) << "\n";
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
v                        | Series       | Series[float64]  | 2       | [3, 1]                                           
========================================================================================================================
```
<!-- /example -->

### Example 4

Entries by label.

<!-- example: kindle/reference/catalog/search_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto flat = Catalog({{"v", Stream(pluss::make_series({1.0, 2.0, 3.0}))}});
  const auto data = flat.labels().set(pluss::make_note({"a", "b", "c"}));
  std::cout << data.search().labels("b") << "\n";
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
v                        | Series       | Series[float64]  | 1       | [2]                                              
========================================================================================================================
```
<!-- /example -->

### Example 5

Several labels.

<!-- example: kindle/reference/catalog/search_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto flat = Catalog({{"v", Stream(pluss::make_series({1.0, 2.0, 3.0}))}});
  const auto data = flat.labels().set(pluss::make_note({"a", "b", "c"}));
  std::cout << data.search().labels({"a", "c"}) << "\n";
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
v                        | Series       | Series[float64]  | 2       | [1, 3]                                           
========================================================================================================================
```
<!-- /example -->

### Example 6

Entries between two labels.

<!-- example: kindle/reference/catalog/search_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto flat = Catalog({{"v", Stream(pluss::make_series({1.0, 2.0, 3.0}))}});
  const auto data = flat.labels().set(pluss::make_note({"a", "b", "c"}));
  std::cout << data.search().span("a", "b") << "\n";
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
v                        | Series       | Series[float64]  | 2       | [1, 2]                                           
========================================================================================================================
```
<!-- /example -->

### Example 7

An error: a label that does not exist.

<!-- example: kindle/reference/catalog/search_7.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto flat = Catalog({{"v", Stream(pluss::make_series({1.0, 2.0, 3.0}))}});
  const auto data = flat.labels().set(pluss::make_note({"a", "b", "c"}));
  try {
    std::cout << data.search().labels("zz") << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "search: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
search: Catalog::search().labels: label not found 'zz'
```
<!-- /example -->

### Example 8

An error: a catalog declared without a value cannot be used.

<!-- example: kindle/reference/catalog/search_8.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;

int main() {
  Catalog none;
  try {
    std::cout << none.search().at(0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "search: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
search: Catalog: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`slice`](slice.md): a range by position
- [`take`](take.md): entries by position
- [`labels`](labels.md): the labels of the catalog

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="se.html">
    <span class="label">Previous</span>
    <span class="title">se</span>
  </a>
  <a class="next-link" href="select.html">
    <span class="label">Next</span>
    <span class="title">select</span>
  </a>
</div>
