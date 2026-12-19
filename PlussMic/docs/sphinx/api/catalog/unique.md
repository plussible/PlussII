<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 405866cfe223 -->

# Catalog::unique

[Back to Catalog API Reference](../../catalog_api_reference)

## Signature

```cpp
bool pluss::kindle::Catalog::unique() const noexcept
```

## What It Does

Tells whether this handle is the only one on its storage, so an edit would not be seen by another handle.

## Parameters

None.

## Returns

`true` when the storage is not shared.

## Errors

Never raises.

## Practical Examples

### Example 1

A new catalog is the only handle on its storage.

<!-- example: kindle/reference/catalog/unique_1.cpp -->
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
  std::cout << std::boolalpha << data.unique() << "\n";
  return 0;
}
```

Output

```text
true
```
<!-- /example -->

### Example 2

A copy of the handle shares the storage.

<!-- example: kindle/reference/catalog/unique_2.cpp -->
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
  std::cout << std::boolalpha << data.unique() << "\n";
  return 0;
}
```

Output

```text
false
```
<!-- /example -->

### Example 3

A deep copy takes its own storage, so the original is still the only handle on its own.

<!-- example: kindle/reference/catalog/unique_3.cpp -->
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
  const auto deep = data.copy();
  std::cout << std::boolalpha << data.unique() << "\n";
  return 0;
}
```

Output

```text
true
```
<!-- /example -->

### Example 4

A catalog without a value is not unique; nothing is raised.

<!-- example: kindle/reference/catalog/unique_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;

int main() {
  Catalog data;
  std::cout << std::boolalpha << data.unique() << "\n";
  return 0;
}
```

Output

```text
false
```
<!-- /example -->

## See Also

- [`copy`](copy.md): make a separate copy
- [`identity`](identity.md): tell handles apart

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="unify.html">
    <span class="label">Previous</span>
    <span class="title">unify</span>
  </a>
  <a class="next-link" href="unsqueeze.html">
    <span class="label">Next</span>
    <span class="title">unsqueeze</span>
  </a>
</div>
