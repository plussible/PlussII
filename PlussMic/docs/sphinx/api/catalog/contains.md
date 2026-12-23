<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 3561bd21dc24 -->

# Catalog::contains

[Back to Catalog API Reference](../../catalog_api_reference)

## Signature

```cpp
bool pluss::kindle::Catalog::contains(std::string_view key) const
```

## What It Does

Tells whether the catalog has a key of this name.

## Parameters

| Parameter | Meaning |
|---|---|
| `key` | The name to look for; case counts. |

## Returns

`true` when the key exists.

## Errors

Raises `pluss::Error` when the catalog was declared without a value.

## Practical Examples

### Example 1

A key that exists.

<!-- example: kindle/reference/catalog/contains_1.cpp -->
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
  std::cout << std::boolalpha << data.contains("score") << "\n";
  return 0;
}
```

Output

```text
true
```
<!-- /example -->

### Example 2

A key that does not.

<!-- example: kindle/reference/catalog/contains_2.cpp -->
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
  std::cout << std::boolalpha << data.contains("height") << "\n";
  return 0;
}
```

Output

```text
false
```
<!-- /example -->

### Example 3

Names are exact: case counts.

<!-- example: kindle/reference/catalog/contains_3.cpp -->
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
  std::cout << std::boolalpha << data.contains("Score") << "\n";
  return 0;
}
```

Output

```text
false
```
<!-- /example -->

### Example 4

An error: a catalog declared without a value cannot be used.

<!-- example: kindle/reference/catalog/contains_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;

int main() {
  const Catalog data;
  try {
    std::cout << std::boolalpha << data.contains("score") << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "contains: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
contains: Catalog: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`get`](get.md): read it if present
- [`has`](has.md): test the values, not the names

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="conform.html">
    <span class="label">Previous</span>
    <span class="title">conform</span>
  </a>
  <a class="next-link" href="contingency.html">
    <span class="label">Next</span>
    <span class="title">contingency</span>
  </a>
</div>
