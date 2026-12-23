<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 148ab5181847 -->

# Catalog::identity

[Back to Catalog API Reference](../../catalog_api_reference)

## Signature

```cpp
const void* pluss::kindle::Catalog::identity() const noexcept
```

## What It Does

Gives an opaque address that is equal for copies of the same handle. Use it only to tell whether two catalogs are one handle; it is valid as a cache key only while a copy is kept alive.

## Parameters

None.

## Returns

An opaque pointer.

## Errors

Never raises.

## Practical Examples

### Example 1

A handle and its copy are the same handle.

<!-- example: kindle/reference/catalog/identity_1.cpp -->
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
  const auto same = data;
  std::cout << std::boolalpha << (data.identity() == same.identity()) << "\n";
  return 0;
}
```

Output

```text
true
```
<!-- /example -->

### Example 2

A deep copy is a different handle.

<!-- example: kindle/reference/catalog/identity_2.cpp -->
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
  std::cout << std::boolalpha << (data.identity() == data.copy().identity()) << "\n";
  return 0;
}
```

Output

```text
false
```
<!-- /example -->

### Example 3

A catalog without a value has no handle, so its identity is null; nothing is raised.

<!-- example: kindle/reference/catalog/identity_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;

int main() {
  Catalog data;
  std::cout << std::boolalpha << (data.identity() == nullptr) << "\n";
  return 0;
}
```

Output

```text
true
```
<!-- /example -->

## See Also

- [`stamp`](stamp.md): a token for the storage
- [`unique`](unique.md): whether the handle is the only one

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="head.html">
    <span class="label">Previous</span>
    <span class="title">head</span>
  </a>
  <a class="next-link" href="info.html">
    <span class="label">Next</span>
    <span class="title">info</span>
  </a>
</div>
