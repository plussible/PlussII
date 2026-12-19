<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 58495b6b10cb -->

# Catalog::get

[Back to Catalog API Reference](../../catalog_api_reference)

## Signature

```cpp
std::optional<pluss::kindle::Stream> pluss::kindle::Catalog::get(std::string_view key) const
```

## What It Does

Looks a key up and gives its stream, or nothing when the key is not there.

## Parameters

| Parameter | Meaning |
|---|---|
| `key` | The name to look up. |

## Returns

A `std::optional<Stream>`: the stream, or empty.

## Errors

Raises `pluss::Error` when the catalog was declared without a value.

## Practical Examples

### Example 1

A key that exists gives its stream.

<!-- example: kindle/reference/catalog/get_1.cpp -->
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
  std::cout << std::boolalpha << data.get("score").has_value() << "\n";
  std::cout << *data.get("score") << "\n";
  return 0;
}
```

Output

```text
true
0  3
1  1
2  4
3  2
ptype: Series
```
<!-- /example -->

### Example 2

A key that does not exist gives nothing, not an error.

<!-- example: kindle/reference/catalog/get_2.cpp -->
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
  std::cout << std::boolalpha << data.get("height").has_value() << "\n";
  return 0;
}
```

Output

```text
false
```
<!-- /example -->

### Example 3

An error: a catalog declared without a value cannot be used.

<!-- example: kindle/reference/catalog/get_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;

int main() {
  const Catalog data;
  try {
    std::cout << std::boolalpha << data.get("score").has_value() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "get: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
false
```
<!-- /example -->

## See Also

- [`keys`](keys.md): the same, but an unknown key is an error
- [`contains`](contains.md): only test for the key

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="ge.html">
    <span class="label">Previous</span>
    <span class="title">ge</span>
  </a>
  <a class="next-link" href="grep.html">
    <span class="label">Next</span>
    <span class="title">grep</span>
  </a>
</div>
