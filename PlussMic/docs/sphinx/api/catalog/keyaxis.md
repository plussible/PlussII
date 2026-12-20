<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: edb2adc5ba27 -->

# Catalog::keyaxis

[Back to Catalog API Reference](../../catalog_api_reference)

## Signature

```cpp
pluss::kindle::CatalogKeyAxisAccessor pluss::kindle::Catalog::keyaxis() const
```

## What It Does

Starts a selection of keys by their name or kind. The eight selections (`like`, `match`, `prefix`, `suffix`, `series`, `note`, `timeline`, `duration`) are on their own pages.

## Parameters

None.

## Returns

A `CatalogKeyAxisAccessor`.

## Errors

Raises `pluss::Error` when the catalog was declared without a value.

## Practical Examples

### Example 1

The accessor works on the names and kinds of keys.

<!-- example: kindle/reference/catalog/keyaxis_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"user_id", Stream(pluss::make_series({1.0}))},
      {"score", Stream(pluss::make_series({2.0}))},
  });
  const auto picked = data.keyaxis().prefix("user");
  for (const auto& key : picked.keys()) std::cout << key << " ";
  std::cout << "\n";
  return 0;
}
```

Output

```text
user_id 
```
<!-- /example -->

### Example 2

Choose keys by the kind of value they hold.

<!-- example: kindle/reference/catalog/keyaxis_2.cpp -->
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
  const auto picked = data.keyaxis().note();
  for (const auto& key : picked.keys()) std::cout << key << " ";
  std::cout << "\n";
  return 0;
}
```

Output

```text
city 
```
<!-- /example -->

### Example 3

An error: a catalog declared without a value cannot be used.

<!-- example: kindle/reference/catalog/keyaxis_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;

int main() {
  Catalog none;
  try {
    const auto picked = none.keyaxis().like("a");
  for (const auto& key : picked.keys()) std::cout << key << " ";
  std::cout << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "keyaxis: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
keyaxis: Catalog::keyaxis: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`match`](match.md): name matches a pattern

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="join_detailed.html">
    <span class="label">Previous</span>
    <span class="title">join_detailed</span>
  </a>
  <a class="next-link" href="keys.html">
    <span class="label">Next</span>
    <span class="title">keys</span>
  </a>
</div>
