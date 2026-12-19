<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 3685d9f2e68b -->

# Catalog::defined

[Back to Catalog API Reference](../../catalog_api_reference)

## Signature

```cpp
bool pluss::kindle::Catalog::defined() const noexcept
```

## What It Does

Tells whether the catalog has a value. A catalog declared without one, or moved from, is not defined and raises an error when used.

## Parameters

None.

## Returns

`true` when the catalog has a value.

## Errors

Never raises.

## Practical Examples

### Example 1

A catalog built from keys.

<!-- example: kindle/reference/catalog/defined_1.cpp -->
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
  std::cout << std::boolalpha << data.defined() << "\n";
  return 0;
}
```

Output

```text
true
```
<!-- /example -->

### Example 2

A catalog declared without a value.

<!-- example: kindle/reference/catalog/defined_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;

int main() {
  Catalog data;
  std::cout << std::boolalpha << data.defined() << "\n";
  return 0;
}
```

Output

```text
false
```
<!-- /example -->

### Example 3

A moved-from catalog has no value.

<!-- example: kindle/reference/catalog/defined_3.cpp -->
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
  const auto moved = std::move(data);
  std::cout << std::boolalpha << data.defined() << "\n";
  return 0;
}
```

Output

```text
true
```
<!-- /example -->

### Example 4

A catalog with no keys is still defined.

<!-- example: kindle/reference/catalog/defined_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog(std::vector<std::pair<std::string, Stream>>{});
  std::cout << std::boolalpha << data.defined() << "\n";
  return 0;
}
```

Output

```text
true
```
<!-- /example -->

## See Also

- [`empty`](empty.md): whether it holds data

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="cumsum.html">
    <span class="label">Previous</span>
    <span class="title">cumsum</span>
  </a>
  <a class="next-link" href="derive.html">
    <span class="label">Next</span>
    <span class="title">derive</span>
  </a>
</div>
