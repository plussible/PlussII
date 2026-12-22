<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 738f9c09c40f -->

# Archive::nkeys

[Back to Archive API Reference](../../archive_api_reference)

## Signature

```cpp
std::int64_t pluss::kindle::Archive::nkeys() const
```

## What It Does

Counts the keys every catalog holds. It asks for a stack whose catalogs agree: when one catalog has more keys than another there is no single answer, and the call refuses. Use [`minkeys`](minkeys.md) or [`maxkeys`](maxkeys.md) when the catalogs may differ.

## Parameters

None.

## Returns

An `int64_t`: the common number of keys, 0 for an archive with no catalogs.

## Errors

Raises `pluss::Error` when the catalogs have different key counts, and when the archive was declared without a value.

## Practical Examples

### Example 1

A two-date archive.

<!-- example: kindle/reference/archive/nkeys_1.cpp -->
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
  std::cout << data.nkeys() << "\n";
  return 0;
}
```

Output

```text
2
```
<!-- /example -->

### Example 2

An error: catalogs of different sizes have no single count.

<!-- example: kindle/reference/archive/nkeys_2.cpp -->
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
  try {
    std::cout << data.nkeys() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "nkeys: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
nkeys: Archive::nkeys: catalogs have different key counts
```
<!-- /example -->

### Example 3

An archive with no catalogs.

<!-- example: kindle/reference/archive/nkeys_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;
using pluss::kindle::Catalog;

int main() {
  const auto data = Archive(std::vector<Catalog>{});
  std::cout << data.nkeys() << "\n";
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

<!-- example: kindle/reference/archive/nkeys_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;

int main() {
  const Archive data;
  try {
    std::cout << data.nkeys() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "nkeys: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
nkeys: Archive: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`depth`](depth.md): a related count
- [`nrecords`](nrecords.md): a related count
- [`shape`](shape.md): a related count
- [`minkeys`](minkeys.md): a related count

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="ndistinct.html">
    <span class="label">Previous</span>
    <span class="title">ndistinct</span>
  </a>
  <a class="next-link" href="notinf.html">
    <span class="label">Next</span>
    <span class="title">notinf</span>
  </a>
</div>
