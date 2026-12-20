<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 0801a50b1e05 -->

# CatalogKeyAxisAccessor::match

[Back to CatalogKeyAxisAccessor API Reference](../../catalog_keyaxis_accessor_api_reference)

## Signature

```cpp
pluss::kindle::Catalog pluss::kindle::CatalogKeyAxisAccessor::match(std::string_view pattern) const
```

## What It Does

Keeps the keys whose name matches a regular expression anywhere in the name. Use `^` and `$` to match the whole name.

## Parameters

| Parameter | Meaning |
|---|---|
| `pattern` | An ECMAScript regular expression. |

## Returns

A new `Catalog` with the keys that match.

## Errors

Raises `pluss::Error` when the catalog was declared without a value.

## Practical Examples

### Example 1

Keys whose name ends in `_id` or `_raw`.

<!-- example: kindle/reference/catalog_keyaxis/match_1.cpp -->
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
  const auto picked = data.keyaxis().match("_(id|raw)$");
  if (picked.keys().empty()) std::cout << "(no keys)";
  for (const auto& key : picked.keys()) std::cout << key << " ";
  std::cout << "\n";
  return 0;
}
```

Output

```text
user_id Score_raw 
```
<!-- /example -->

### Example 2

Keys whose name starts with `user`.

<!-- example: kindle/reference/catalog_keyaxis/match_2.cpp -->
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
  const auto picked = data.keyaxis().match("^user");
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

### Example 3

A pattern that is not a valid expression raises.

<!-- example: kindle/reference/catalog_keyaxis/match_3.cpp -->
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
  try {
    const auto picked = data.keyaxis().match("(");
  if (picked.keys().empty()) std::cout << "(no keys)";
  for (const auto& key : picked.keys()) std::cout << key << " ";
  std::cout << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "match: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
match: Catalog::keyaxis().match: invalid regex '(': The expression contained mismatched ( and ).
```
<!-- /example -->

### Example 4

An error: a catalog declared without a value cannot be used.

<!-- example: kindle/reference/catalog_keyaxis/match_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;

int main() {
  Catalog none;
  try {
    const auto picked = none.keyaxis().match("a");
  if (picked.keys().empty()) std::cout << "(no keys)";
  for (const auto& key : picked.keys()) std::cout << key << " ";
  std::cout << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "match: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
match: Catalog::keyaxis: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`like`](like.md): match plain text
- [`prefix`](prefix.md): names that start with text

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="like.html">
    <span class="label">Previous</span>
    <span class="title">like</span>
  </a>
  <a class="next-link" href="note.html">
    <span class="label">Next</span>
    <span class="title">note</span>
  </a>
</div>
