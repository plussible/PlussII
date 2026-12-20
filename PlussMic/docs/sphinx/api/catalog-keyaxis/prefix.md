<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 33048dc9d84f -->

# CatalogKeyAxisAccessor::prefix

[Back to CatalogKeyAxisAccessor API Reference](../../catalog_keyaxis_accessor_api_reference)

## Signature

```cpp
pluss::kindle::Catalog pluss::kindle::CatalogKeyAxisAccessor::prefix(std::string_view prefix) const
```

## What It Does

Keeps the keys whose name starts with a piece of text. The keys are not renamed.

## Parameters

| Parameter | Meaning |
|---|---|
| `prefix` | The text the name must start with; capitals matter. |

## Returns

A new `Catalog` with the keys that match.

## Errors

Raises `pluss::Error` when the catalog was declared without a value.

## Practical Examples

### Example 1

Keep the keys whose name starts with text.

<!-- example: kindle/reference/catalog_keyaxis/prefix_1.cpp -->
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
  const auto picked = data.keyaxis().prefix("user");
  if (picked.keys().empty()) std::cout << "(no keys)";
  for (const auto& key : picked.keys()) std::cout << key << " ";
  std::cout << "\n";
  return 0;
}
```

Output

```text
user_id user_name 
```
<!-- /example -->

### Example 2

The match is case sensitive.

<!-- example: kindle/reference/catalog_keyaxis/prefix_2.cpp -->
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
  const auto picked = data.keyaxis().prefix("USER");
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

The keys are kept as they are; the prefix is not removed.

<!-- example: kindle/reference/catalog_keyaxis/prefix_3.cpp -->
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
  const auto users = data.keyaxis().prefix("user");
  std::cout << users.get("user_id")->size() << "\n";
  return 0;
}
```

Output

```text
2
```
<!-- /example -->

### Example 4

An error: a catalog declared without a value cannot be used.

<!-- example: kindle/reference/catalog_keyaxis/prefix_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;

int main() {
  Catalog none;
  try {
    const auto picked = none.keyaxis().prefix("a");
  if (picked.keys().empty()) std::cout << "(no keys)";
  for (const auto& key : picked.keys()) std::cout << key << " ";
  std::cout << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "prefix: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
prefix: Catalog::keyaxis: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`suffix`](suffix.md): names that end with text
- [`like`](like.md): text anywhere in the name

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="note.html">
    <span class="label">Previous</span>
    <span class="title">note</span>
  </a>
  <a class="next-link" href="series.html">
    <span class="label">Next</span>
    <span class="title">series</span>
  </a>
</div>
