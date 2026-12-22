<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 6e8678436b11 -->

# Archive::depth

[Back to Archive API Reference](../../archive_api_reference)

## Signature

```cpp
std::int64_t pluss::kindle::Archive::depth() const
```

## What It Does

Counts the catalogs in the stack: how many dates, frames or observations the archive holds. It is the first number of [`shape`](shape.md).

## Parameters

None.

## Returns

An `int64_t`: the number of catalogs, 0 for an archive with none.

## Errors

Raises `pluss::Error` when the archive was declared without a value.

## Practical Examples

### Example 1

A two-date archive.

<!-- example: kindle/reference/archive/depth_1.cpp -->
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
  std::cout << data.depth() << "\n";
  return 0;
}
```

Output

```text
2
```
<!-- /example -->

### Example 2

Catalogs of different sizes.

<!-- example: kindle/reference/archive/depth_2.cpp -->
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
  std::cout << data.depth() << "\n";
  return 0;
}
```

Output

```text
2
```
<!-- /example -->

### Example 3

An archive with no catalogs.

<!-- example: kindle/reference/archive/depth_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;
using pluss::kindle::Catalog;

int main() {
  const auto data = Archive(std::vector<Catalog>{});
  std::cout << data.depth() << "\n";
  return 0;
}
```

Output

```text
0
```
<!-- /example -->

### Example 4

An error: an archive declared without a value cannot be used.

<!-- example: kindle/reference/archive/depth_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;

int main() {
  const Archive data;
  try {
    std::cout << data.depth() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "depth: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
depth: Archive: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`nkeys`](nkeys.md): a related count
- [`nrecords`](nrecords.md): a related count
- [`shape`](shape.md): a related count
- [`minkeys`](minkeys.md): a related count

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="defined.html">
    <span class="label">Previous</span>
    <span class="title">defined</span>
  </a>
  <a class="next-link" href="distinct.html">
    <span class="label">Next</span>
    <span class="title">distinct</span>
  </a>
</div>
