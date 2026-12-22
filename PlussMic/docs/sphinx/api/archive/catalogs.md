<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: ff0686f0323f -->

# Archive::catalogs

[Back to Archive API Reference](../../archive_api_reference)

## Signature

```cpp
const std::vector<pluss::kindle::Catalog>& pluss::kindle::Archive::catalogs() const
```

## What It Does

Gives all the catalogs of the stack, in depth order, as a vector. Use it to loop over the stack with ordinary C++.

## Parameters

None.

## Returns

A `const std::vector<Catalog>&` that stays valid while the archive is alive.

## Errors

Raises `pluss::Error` when the archive was declared without a value.

## Practical Examples

### Example 1

Loop over every catalog.

<!-- example: kindle/reference/archive/catalogs_1.cpp -->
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
  for (const auto& catalog : data.catalogs()) {
    std::cout << catalog.nkeys() << " keys, " << catalog.nentries() << " records\n";
  }
  return 0;
}
```

Output

```text
2 keys, 3 records
2 keys, 3 records
```
<!-- /example -->

### Example 2

The count is the depth.

<!-- example: kindle/reference/archive/catalogs_2.cpp -->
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
  std::cout << data.catalogs().size() << "\n";
  return 0;
}
```

Output

```text
2
```
<!-- /example -->

### Example 3

An archive with no catalogs gives an empty vector.

<!-- example: kindle/reference/archive/catalogs_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;
using pluss::kindle::Catalog;

int main() {
  const auto data = Archive(std::vector<Catalog>{});
  std::cout << std::boolalpha << (data.catalogs().empty()) << "\n";
  return 0;
}
```

Output

```text
true
```
<!-- /example -->

### Example 4

An error: an archive declared without a value cannot be used.

<!-- example: kindle/reference/archive/catalogs_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;

int main() {
  const Archive data;
  try {
    std::cout << data.catalogs().size() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "catalogs: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
catalogs: Archive: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`catalog`](catalog.md): one catalog
- [`map_catalogs`](map_catalogs.md): change every catalog

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="catalog.html">
    <span class="label">Previous</span>
    <span class="title">catalog</span>
  </a>
  <a class="next-link" href="count_kinds.html">
    <span class="label">Next</span>
    <span class="title">count_kinds</span>
  </a>
</div>
