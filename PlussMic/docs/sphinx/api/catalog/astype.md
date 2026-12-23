<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 9bd0a15ed9f2 -->

# Catalog::astype

[Back to Catalog API Reference](../../catalog_api_reference)

## Signature

```cpp
pluss::kindle::Catalog pluss::kindle::Catalog::astype(pluss::codem::ScalarType dtype) const
pluss::kindle::Catalog pluss::kindle::Catalog::astype(std::initializer_list<std::pair<std::string_view, pluss::codem::ScalarType>> key_dtypes) const
pluss::kindle::Catalog pluss::kindle::Catalog::astype(pluss::msharp::RangeView::Of<std::pair<std::string_view, pluss::codem::ScalarType>> key_dtypes) const
```

## What It Does

Converts the values of every key, or of chosen keys, to another number type.

## Parameters

| Parameter | Meaning |
|---|---|
| `dtype` | The type for every key. |
| `key_dtypes` | Key and type pairs, for chosen keys only. |

## Returns

A new `Catalog`. The original is unchanged.

## Errors

Raises `pluss::Error` when the catalog was declared without a value.

## Practical Examples

### Example 1

Every key to another type.

<!-- example: kindle/reference/catalog/astype_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"score", Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0}))},
      {"visits", Stream(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  const auto converted = data.astype(pluss::codem::ScalarType::Int64);
  std::cout << converted.dtypes() << "\n";
  return 0;
}
```

Output

```text
 score  Series<int64>
visits  Series<int64>
ptype: Note
```
<!-- /example -->

### Example 2

Chosen keys to chosen types.

<!-- example: kindle/reference/catalog/astype_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"score", Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0}))},
      {"visits", Stream(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  const auto converted = data.astype({{"score", pluss::codem::ScalarType::Int64}});
  std::cout << converted.dtypes() << "\n";
  return 0;
}
```

Output

```text
 score  Series<int64>
visits  Series<float64>
ptype: Note
```
<!-- /example -->

### Example 3

Values are converted, not just relabelled.

<!-- example: kindle/reference/catalog/astype_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"x", Stream(pluss::make_series({1.9, 2.1, -0.5}))},
  });
  const auto converted = data.astype(pluss::codem::ScalarType::Int64);
  std::cout << converted << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=1
keys: [x]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
x                        | Series       | Series[int64]    | 3       | [1, 2, 0]                                        
========================================================================================================================
```
<!-- /example -->

### Example 4

An error: a named key must exist.

<!-- example: kindle/reference/catalog/astype_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"score", Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0}))},
      {"visits", Stream(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  try {
    std::cout << data.astype({{"height", pluss::codem::ScalarType::Int64}}) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "astype: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
astype: Catalog::astype: unknown key 'height'
```
<!-- /example -->

### Example 5

An error: a catalog declared without a value cannot be used.

<!-- example: kindle/reference/catalog/astype_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;

int main() {
  const Catalog data;
  try {
    std::cout << data.astype(pluss::codem::ScalarType::Int64) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "astype: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
astype: Catalog: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`dtypes`](dtypes.md): read the types
- [`cast`](cast.md): more conversions

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="assign.html">
    <span class="label">Previous</span>
    <span class="title">assign</span>
  </a>
  <a class="next-link" href="audit_keys.html">
    <span class="label">Next</span>
    <span class="title">audit_keys</span>
  </a>
</div>
