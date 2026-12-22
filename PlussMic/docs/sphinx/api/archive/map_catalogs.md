<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 51bbcdb9779d -->

# Archive::map_catalogs

[Back to Archive API Reference](../../archive_api_reference)

## Signature

```cpp
pluss::kindle::Archive pluss::kindle::Archive::map_catalogs(const std::function<pluss::kindle::Catalog(const pluss::kindle::Catalog&)>& fn) const
```

## What It Does

Applies a function to each catalog and collects the results into a new archive, keeping the depth labels. It is the general tool for a change that the named methods do not cover.

## Parameters

| Parameter | Meaning |
|---|---|
| `fn` | Called once per catalog, in depth order, with a `const Catalog&`; returns the new `Catalog`. |

## Returns

An `Archive` of the returned catalogs.

## Errors

Raises `pluss::Error` when the function is empty, and when the archive was declared without a value. Errors raised by the function are passed on.

## Practical Examples

### Example 1

Keep one key of each catalog.

<!-- example: kindle/reference/archive/map_catalogs_1.cpp -->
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
  std::cout << data.map_catalogs([](const Catalog& c) { return c.keys({"score"}); }) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
Archive
------------------------------------------------------------------------------------------------------------------------
fact            | value
------------------------------------------------------------------------------------------------------------------------
depth           | 2 catalogs
keys            | 1 each
entries per key | 3 each
key names       | the same in every catalog
ptypes          | Series × 2
depth labels    | none
========================================================================================================================
```
<!-- /example -->

### Example 2

Return a changed catalog, here the first two records.

<!-- example: kindle/reference/archive/map_catalogs_2.cpp -->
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
  std::cout << data.map_catalogs([](const Catalog& c) { return c.head(2); }) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
Archive
------------------------------------------------------------------------------------------------------------------------
fact            | value
------------------------------------------------------------------------------------------------------------------------
depth           | 2 catalogs
keys            | 2 each
entries per key | 2 each
key names       | the same in every catalog
ptypes          | Series × 4
depth labels    | none
========================================================================================================================
```
<!-- /example -->

### Example 3

Depth labels are kept.

<!-- example: kindle/reference/archive/map_catalogs_3.cpp -->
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
      Catalog({{"score", Stream(pluss::make_series({5.0, 5.0, 9.0}))}, {"visits", Stream(pluss::make_series({70.0, 80.0, 90.0}))}}),
  },
      Stream(pluss::make_note({"mon", "tue", "wed"})));
  std::cout << data.map_catalogs([](const Catalog& c) { return c.head(1); }).label().values() << "\n";
  return 0;
}
```

Output

```text
0  mon
1  tue
2  wed
ptype: Note
```
<!-- /example -->

### Example 4

An error: an empty function.

<!-- example: kindle/reference/archive/map_catalogs_4.cpp -->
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
  try {
    std::cout << data.map_catalogs(std::function<Catalog(const Catalog&)>{}) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "map_catalogs: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
map_catalogs: Archive::map_catalogs: mapper function is empty. Pass a function here, such as a lambda: [](const auto& x) { return ...; }.
```
<!-- /example -->

### Example 5

An error: an archive declared without a value cannot be used.

<!-- example: kindle/reference/archive/map_catalogs_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;
using pluss::kindle::Catalog;

int main() {
  const Archive data;
  try {
    std::cout << data.map_catalogs([](const Catalog& c) { return c; }) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "map_catalogs: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
map_catalogs: Archive: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`map`](map.md): change every value
- [`flow`](flow.md): a function of the whole archive
- [`aggregate_depth`](aggregate_depth.md): combine the catalogs into one

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="map.html">
    <span class="label">Previous</span>
    <span class="title">map</span>
  </a>
  <a class="next-link" href="max_depth.html">
    <span class="label">Next</span>
    <span class="title">max_depth</span>
  </a>
</div>
