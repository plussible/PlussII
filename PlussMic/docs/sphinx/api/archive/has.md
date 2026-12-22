<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 63e705043173 -->

# Archive::has

[Back to Archive API Reference](../../archive_api_reference)

## Signature

```cpp
bool pluss::kindle::Archive::has(std::string_view key) const
```

## What It Does

Tells whether every catalog holds a key. A key that is in some catalogs only is not "had" by the archive.

## Parameters

| Parameter | Meaning |
|---|---|
| `key` | The key name to look for. |

## Returns

A `bool`: true when the key is present in all the catalogs.

## Errors

Raises `pluss::Error` when the archive was declared without a value.

## Practical Examples

### Example 1

A key in both catalogs.

<!-- example: kindle/reference/archive/has_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Archive({
      Catalog({{"score", Stream(pluss::make_series({3.0, 1.0, 4.0}))}, {"visits", Stream(pluss::make_series({10.0, 20.0, 30.0}))}}),
      Catalog({{"score", Stream(pluss::make_series({2.0, 7.0, 1.0}))}, {"visits", Stream(pluss::make_series({40.0, 50.0, 60.0}))}}),
  });
  std::cout << std::boolalpha << (data.has("score")) << "\n";
  return 0;
}
```

Output

```text
true
```
<!-- /example -->

### Example 2

A key that is missing.

<!-- example: kindle/reference/archive/has_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Archive({
      Catalog({{"score", Stream(pluss::make_series({3.0, 1.0, 4.0}))}, {"visits", Stream(pluss::make_series({10.0, 20.0, 30.0}))}}),
      Catalog({{"score", Stream(pluss::make_series({2.0, 7.0, 1.0}))}, {"visits", Stream(pluss::make_series({40.0, 50.0, 60.0}))}}),
  });
  std::cout << std::boolalpha << (data.has("price")) << "\n";
  return 0;
}
```

Output

```text
false
```
<!-- /example -->

### Example 3

A key in one catalog only.

<!-- example: kindle/reference/archive/has_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Archive({
      Catalog({{"a", Stream(pluss::make_series({1.0, 2.0}))}}),
      Catalog({{"a", Stream(pluss::make_series({1.0, 2.0}))}, {"b", Stream(pluss::make_series({3.0, 4.0}))}}),
  });
  std::cout << std::boolalpha << (data.has("b")) << "\n";
  return 0;
}
```

Output

```text
false
```
<!-- /example -->

### Example 4

An error: an archive declared without a value cannot be used.

<!-- example: kindle/reference/archive/has_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;

int main() {
  const Archive data;
  try {
    std::cout << std::boolalpha << (data.has("score")) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "has: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
has: Archive: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`keys`](keys.md): keep named keys
- [`drop`](drop.md): remove keys

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="freq.html">
    <span class="label">Previous</span>
    <span class="title">freq</span>
  </a>
  <a class="next-link" href="head.html">
    <span class="label">Next</span>
    <span class="title">head</span>
  </a>
</div>
