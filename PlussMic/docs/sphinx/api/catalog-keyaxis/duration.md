<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: a0a7b382808a -->

# CatalogKeyAxisAccessor::duration

[Back to CatalogKeyAxisAccessor API Reference](../../catalog_keyaxis_accessor_api_reference)

## Signature

```cpp
pluss::kindle::Catalog pluss::kindle::CatalogKeyAxisAccessor::duration() const
```

## What It Does

Keeps the keys whose values are lengths of time.

## Parameters

None.

## Returns

A new `Catalog` with the keys of that kind.

## Errors

Raises `pluss::Error` when the catalog was declared without a value.

## Practical Examples

### Example 1

Keep the keys that hold lengths of time.

<!-- example: kindle/reference/catalog_keyaxis/duration_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"id", Stream(pluss::make_series({1.0}))},
      {"ns", Stream(pluss::make_note({"1000"}))},
  });
  const auto spans = data.keys({"ns"}).cast().duration();
  const auto picked = spans.keyaxis().duration();
  if (picked.keys().empty()) std::cout << "(no keys)";
  for (const auto& key : picked.keys()) std::cout << key << " ";
  std::cout << "\n";
  return 0;
}
```

Output

```text
ns 
```
<!-- /example -->

### Example 2

A catalog with none gives an empty catalog.

<!-- example: kindle/reference/catalog_keyaxis/duration_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"user_id", Stream(pluss::make_series({1.0, 2.0}))},
      {"user_name", Stream(pluss::make_note({"Ama", "Kofi"}))},
      {"Score_raw", Stream(pluss::make_series({7.0, 8.0}))},
  });
  const auto picked = data.keyaxis().duration();
  if (picked.keys().empty()) std::cout << "(no keys)";
  for (const auto& key : picked.keys()) std::cout << key << " ";
  std::cout << "\n";
  return 0;
}
```

Output

```text
(no keys)
```
<!-- /example -->

### Example 3

An error: a catalog declared without a value cannot be used.

<!-- example: kindle/reference/catalog_keyaxis/duration_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;

int main() {
  Catalog none;
  try {
    const auto picked = none.keyaxis().duration();
  if (picked.keys().empty()) std::cout << "(no keys)";
  for (const auto& key : picked.keys()) std::cout << key << " ";
  std::cout << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "duration: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
duration: Catalog::keyaxis: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`timeline`](timeline.md): points in time
- [`series`](series.md): numbers

<div class="pluss-inline-prev-next">
  <a class="next-link" href="like.html">
    <span class="label">Next</span>
    <span class="title">like</span>
  </a>
</div>
