<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 0ae330b7d3cb -->

# CatalogKeyAxisAccessor::timeline

[Back to CatalogKeyAxisAccessor API Reference](../../catalog_keyaxis_accessor_api_reference)

## Signature

```cpp
pluss::kindle::Catalog pluss::kindle::CatalogKeyAxisAccessor::timeline() const
```

## What It Does

Keeps the keys whose values are points in time.

## Parameters

None.

## Returns

A new `Catalog` with the keys of that kind.

## Errors

Raises `pluss::Error` when the catalog was declared without a value.

## Practical Examples

### Example 1

Keep the keys that hold points in time.

<!-- example: kindle/reference/catalog_keyaxis/timeline_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"id", Stream(pluss::make_series({1.0}))},
      {"when", Stream(pluss::make_note({"2024-01-01"}))},
  });
  const auto dated = data.keys({"when"}).cast().timeline();
  const auto picked = dated.keyaxis().timeline();
  if (picked.keys().empty()) std::cout << "(no keys)";
  for (const auto& key : picked.keys()) std::cout << key << " ";
  std::cout << "\n";
  return 0;
}
```

Output

```text
when 
```
<!-- /example -->

### Example 2

A catalog with none gives an empty catalog.

<!-- example: kindle/reference/catalog_keyaxis/timeline_2.cpp -->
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
  const auto picked = data.keyaxis().timeline();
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

<!-- example: kindle/reference/catalog_keyaxis/timeline_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;

int main() {
  Catalog none;
  try {
    const auto picked = none.keyaxis().timeline();
  if (picked.keys().empty()) std::cout << "(no keys)";
  for (const auto& key : picked.keys()) std::cout << key << " ";
  std::cout << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "timeline: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
timeline: Catalog::keyaxis: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`duration`](duration.md): lengths of time
- [`series`](series.md): numbers

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="suffix.html">
    <span class="label">Previous</span>
    <span class="title">suffix</span>
  </a>
</div>
