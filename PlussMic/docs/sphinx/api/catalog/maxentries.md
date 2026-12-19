<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 2e6ff46e1add -->

# Catalog::maxentries

[Back to Catalog API Reference](../../catalog_api_reference)

## Signature

```cpp
std::int64_t pluss::kindle::Catalog::maxentries() const
```

## What It Does

Gives the number of entries of the longest key.

## Parameters

None.

## Returns

A whole number.

## Errors

Raises `pluss::Error` when the catalog was declared without a value.

## Practical Examples

### Example 1

The number of entries of the longest key.

<!-- example: kindle/reference/catalog/maxentries_1.cpp -->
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
  std::cout << data.maxentries() << "\n";
  return 0;
}
```

Output

```text
4
```
<!-- /example -->

### Example 2

Keys of different lengths.

<!-- example: kindle/reference/catalog/maxentries_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"score", Stream(pluss::make_series({3.0, 1.0, 4.0, 2.0}))},
      {"visits", Stream(pluss::make_series({10.0, 20.0}))},
  });
  std::cout << data.maxentries() << "\n";
  return 0;
}
```

Output

```text
4
```
<!-- /example -->

### Example 3

One key.

<!-- example: kindle/reference/catalog/maxentries_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"x", Stream(pluss::make_series({1.0, 2.0, 3.0}))},
  });
  std::cout << data.maxentries() << "\n";
  return 0;
}
```

Output

```text
3
```
<!-- /example -->

### Example 4

An error: a catalog declared without a value cannot be used.

<!-- example: kindle/reference/catalog/maxentries_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;

int main() {
  const Catalog data;
  try {
    std::cout << data.maxentries() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "maxentries: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
maxentries: Catalog: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`shape`](shape.md): both counts
- [`empty`](empty.md): whether there is nothing

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="max.html">
    <span class="label">Previous</span>
    <span class="title">max</span>
  </a>
  <a class="next-link" href="mean.html">
    <span class="label">Next</span>
    <span class="title">mean</span>
  </a>
</div>
