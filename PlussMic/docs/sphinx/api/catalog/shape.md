<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 76c25b5d84d4 -->

# Catalog::shape

[Back to Catalog API Reference](../../catalog_api_reference)

## Signature

```cpp
std::pair<std::int64_t, std::int64_t> pluss::kindle::Catalog::shape() const
```

## What It Does

Gives the number of entries and the number of keys as a pair. With keys of different lengths the entries are those of the longest key.

## Parameters

None.

## Returns

A pair: entries first, keys second.

## Errors

Raises `pluss::Error` when the catalog was declared without a value.

## Practical Examples

### Example 1

Entries and keys as a pair.

<!-- example: kindle/reference/catalog/shape_1.cpp -->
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
  const auto [entries, keys] = data.shape();
  std::cout << entries << " " << keys << "\n";
  return 0;
}
```

Output

```text
4 2
```
<!-- /example -->

### Example 2

Keys of different lengths: the entries are those of the longest key.

<!-- example: kindle/reference/catalog/shape_2.cpp -->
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
  const auto [entries, keys] = data.shape();
  std::cout << entries << " " << keys << "\n";
  return 0;
}
```

Output

```text
4 2
```
<!-- /example -->

### Example 3

A catalog with no keys.

<!-- example: kindle/reference/catalog/shape_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog(std::vector<std::pair<std::string, Stream>>{});
  const auto [entries, keys] = data.shape();
  std::cout << entries << " " << keys << "\n";
  return 0;
}
```

Output

```text
0 0
```
<!-- /example -->

### Example 4

An error: a catalog declared without a value cannot be used.

<!-- example: kindle/reference/catalog/shape_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;

int main() {
  const Catalog data;
  try {
    const auto [entries, keys] = data.shape();
    std::cout << entries << keys << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "shape: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
shape: Catalog: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`nkeys`](nkeys.md): keys only
- [`maxentries`](maxentries.md): entries only

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="set.html">
    <span class="label">Previous</span>
    <span class="title">set</span>
  </a>
  <a class="next-link" href="shift.html">
    <span class="label">Next</span>
    <span class="title">shift</span>
  </a>
</div>
