<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 62bf86d0fb06 -->

# Archive::nrecords

[Back to Archive API Reference](../../archive_api_reference)

## Signature

```cpp
std::int64_t pluss::kindle::Archive::nrecords() const
```

## What It Does

Counts the records (entries) every catalog holds. It asks for a stack whose catalogs agree on the count; [`minrecords`](minrecords.md) and [`maxrecords`](maxrecords.md) answer for a ragged stack.

## Parameters

None.

## Returns

An `int64_t`: the common number of records, 0 for an archive with no catalogs.

## Errors

Raises `pluss::Error` when the catalogs have different record counts, and when the archive was declared without a value.

## Practical Examples

### Example 1

A two-date archive.

<!-- example: kindle/reference/archive/nrecords_1.cpp -->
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
  std::cout << data.nrecords() << "\n";
  return 0;
}
```

Output

```text
3
```
<!-- /example -->

### Example 2

An error: catalogs of different sizes have no single count.

<!-- example: kindle/reference/archive/nrecords_2.cpp -->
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
  try {
    std::cout << data.nrecords() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "nrecords: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
nrecords: Archive::nrecords: catalogs have different record counts
```
<!-- /example -->

### Example 3

An archive with no catalogs.

<!-- example: kindle/reference/archive/nrecords_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;
using pluss::kindle::Catalog;

int main() {
  const auto data = Archive(std::vector<Catalog>{});
  std::cout << data.nrecords() << "\n";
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

<!-- example: kindle/reference/archive/nrecords_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;

int main() {
  const Archive data;
  try {
    std::cout << data.nrecords() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "nrecords: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
nrecords: Archive: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`depth`](depth.md): a related count
- [`nkeys`](nkeys.md): a related count
- [`shape`](shape.md): a related count
- [`minkeys`](minkeys.md): a related count

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="notnull.html">
    <span class="label">Previous</span>
    <span class="title">notnull</span>
  </a>
  <a class="next-link" href="plot.html">
    <span class="label">Next</span>
    <span class="title">plot</span>
  </a>
</div>
