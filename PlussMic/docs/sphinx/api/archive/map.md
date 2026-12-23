<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: d13300e28285 -->

# Archive::map

[Back to Archive API Reference](../../archive_api_reference)

## Signature

```cpp
pluss::kindle::Archive pluss::kindle::Archive::map(const std::function<pluss::kindle::StreamValue(const pluss::kindle::StreamValue&)>& fn) const
```

## What It Does

Applies a function to the value of every key of every catalog and gathers the results into a new archive of the same depth. The function receives a `StreamValue` and returns the replacement.

## Parameters

| Parameter | Meaning |
|---|---|
| `fn` | Called once for every key of every catalog with its `StreamValue`; returns the replacement value. |

## Returns

An `Archive` with the same depth and labels, holding the returned values.

## Errors

Raises `pluss::Error` when the function is empty, and when the archive was declared without a value. Errors raised by the function are passed on.

## Practical Examples

### Example 1

Double every number.

<!-- example: kindle/reference/archive/map_1.cpp -->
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
  const auto twice = [](const pluss::kindle::StreamValue& value) {
    return pluss::kindle::StreamValue(Stream(value.as_series() * 2.0));
  };
  std::cout << data.map(twice) << "\n";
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
entries per key | 3 each
key names       | the same in every catalog
ptypes          | Series × 4
depth labels    | none
========================================================================================================================
```
<!-- /example -->

### Example 2

The depth labels are kept.

<!-- example: kindle/reference/archive/map_2.cpp -->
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
  const auto twice = [](const pluss::kindle::StreamValue& value) {
    return pluss::kindle::StreamValue(Stream(value.as_series() * 2.0));
  };
  std::cout << data.map(twice).label().values() << "\n";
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

### Example 3

The function is applied to every key, so it must accept all of them; here a function that reads numbers meets a text key.

<!-- example: kindle/reference/archive/map_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Archive({
      Catalog({{"city", Stream(pluss::make_note({"Accra", "Tema"}))}}),
  });
  const auto twice = [](const pluss::kindle::StreamValue& value) {
    return pluss::kindle::StreamValue(Stream(value.as_series() * 2.0));
  };
  try {
    std::cout << data.map(twice) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "map: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
map: Archive payload is not Series
```
<!-- /example -->

### Example 4

An error: an empty function.

<!-- example: kindle/reference/archive/map_4.cpp -->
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
    std::cout << data.map(std::function<pluss::kindle::StreamValue(const pluss::kindle::StreamValue&)>{}) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "map: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
map: Archive::map: callback is empty. Pass a function here, such as a lambda: [](const auto& x) { return ...; }.
```
<!-- /example -->

### Example 5

An error: an archive declared without a value cannot be used.

<!-- example: kindle/reference/archive/map_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;
using pluss::kindle::Stream;

int main() {
  const Archive data;
  const auto twice = [](const pluss::kindle::StreamValue& value) {
    return pluss::kindle::StreamValue(Stream(value.as_series() * 2.0));
  };
  try {
    std::cout << data.map(twice) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "map: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
map: Archive: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`map_catalogs`](map_catalogs.md): work catalog by catalog
- [`flow`](flow.md): a function of the whole archive

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="loc.html">
    <span class="label">Previous</span>
    <span class="title">loc</span>
  </a>
  <a class="next-link" href="map_catalogs.html">
    <span class="label">Next</span>
    <span class="title">map_catalogs</span>
  </a>
</div>
