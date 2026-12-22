<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 607d1b4c7311 -->

# Archive::shape

[Back to Archive API Reference](../../archive_api_reference)

## Signature

```cpp
std::tuple<std::int64_t, std::int64_t, std::int64_t> pluss::kindle::Archive::shape() const
```

## What It Does

Gives the three extents of the stack at once: the depth, the longest record count and the largest key count. A ragged stack reports its largest extent in each direction.

## Parameters

None.

## Returns

A `std::tuple<std::int64_t, std::int64_t, std::int64_t>` of depth, `maxrecords()` and `maxkeys()`.

## Errors

Raises `pluss::Error` when the archive was declared without a value.

## Practical Examples

### Example 1

A two-date archive.

<!-- example: kindle/reference/archive/shape_1.cpp -->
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
  const auto [depth, records, keys] = data.shape();
  std::cout << depth << " " << records << " " << keys << "\n";
  return 0;
}
```

Output

```text
2 3 2
```
<!-- /example -->

### Example 2

Catalogs of different sizes.

<!-- example: kindle/reference/archive/shape_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Archive({
      Catalog({{"score", Stream(pluss::make_series({3.0, 1.0, 4.0}))}, {"visits", Stream(pluss::make_series({10.0, 20.0, 30.0}))}}),
      Catalog({{"score", Stream(pluss::make_series({2.0, 7.0}))}, {"visits", Stream(pluss::make_series({40.0, 50.0}))}}),
  });
  const auto [depth, records, keys] = data.shape();
  std::cout << depth << " " << records << " " << keys << "\n";
  return 0;
}
```

Output

```text
2 3 2
```
<!-- /example -->

### Example 3

An archive with no catalogs.

<!-- example: kindle/reference/archive/shape_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;
using pluss::kindle::Catalog;

int main() {
  const auto data = Archive(std::vector<Catalog>{});
  const auto [depth, records, keys] = data.shape();
  std::cout << depth << " " << records << " " << keys << "\n";
  return 0;
}
```

Output

```text
0 0 0
```
<!-- /example -->

### Example 4

An error: an archive declared without a value cannot be used.

<!-- example: kindle/reference/archive/shape_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;

int main() {
  const Archive data;
  try {
    const auto [depth, records, keys] = data.shape();
    std::cout << depth << " " << records << " " << keys << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "shape: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
shape: Archive: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`depth`](depth.md): a related count
- [`nkeys`](nkeys.md): a related count
- [`nrecords`](nrecords.md): a related count
- [`minkeys`](minkeys.md): a related count

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="scribbelize.html">
    <span class="label">Previous</span>
    <span class="title">scribbelize</span>
  </a>
  <a class="next-link" href="show.html">
    <span class="label">Next</span>
    <span class="title">show</span>
  </a>
</div>
