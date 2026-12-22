<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: ae1c531eeba0 -->

# Archive::keys

[Back to Archive API Reference](../../archive_api_reference)

## Signature

```cpp
pluss::kindle::Archive pluss::kindle::Archive::keys(std::span<const std::string_view> keys) const
pluss::kindle::Archive pluss::kindle::Archive::keys(std::initializer_list<std::string_view> keys) const
template <typename NameRange> pluss::kindle::Archive pluss::kindle::Archive::keys(const NameRange& keys) const
```

## What It Does

Keeps only the named keys in every catalog, in the order given. A name cannot be empty or repeated. The keys can be a braced list, a span of names or any range of names.

## Parameters

| Parameter | Meaning |
|---|---|
| `keys` | The key names to keep: `std::initializer_list<std::string_view>`, `std::span<const std::string_view>` or any range of strings. Each must exist in every catalog. |

## Returns

An `Archive` whose catalogs hold just those keys.

## Errors

Raises `pluss::Error` when a name is empty, appears twice, or is not a key of a catalog, and when the archive was declared without a value.

## Practical Examples

Every overload and option below appears in at least one example:

- Braced list
- Vector of names (the range overload)
- Span of names
- Unknown key
- Duplicate key
- Undefined archive

### Example 1

A braced list of key names.

<!-- example: kindle/reference/archive/keys_1.cpp -->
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
  std::cout << data.keys({"visits"}) << "\n";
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

A vector of names, in the order wanted.

<!-- example: kindle/reference/archive/keys_2.cpp -->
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
  const std::vector<std::string_view> wanted{"visits", "score"};
  std::cout << data.keys(wanted) << "\n";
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

### Example 3

A span of names.

<!-- example: kindle/reference/archive/keys_3.cpp -->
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
  const std::vector<std::string_view> wanted{"score"};
  std::cout << data.keys(std::span<const std::string_view>(wanted)) << "\n";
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

### Example 4

An error: a key that is not there.

<!-- example: kindle/reference/archive/keys_4.cpp -->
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
    std::cout << data.keys({"price"}) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "keys: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
keys: Archive::keys: unknown key 'price'
```
<!-- /example -->

### Example 5

An error: a key named twice.

<!-- example: kindle/reference/archive/keys_5.cpp -->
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
    std::cout << data.keys({"score", "score"}) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "keys: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
keys: Archive::keys: duplicate key 'score'. Each name may appear only once: rename one of them, or drop the extra one.
```
<!-- /example -->

### Example 6

An error: an archive declared without a value cannot be used.

<!-- example: kindle/reference/archive/keys_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;

int main() {
  const Archive data;
  try {
    std::cout << data.keys({"score"}) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "keys: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
keys: Archive: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`drop`](drop.md): keep everything but some keys
- [`has`](has.md): whether a key is present
- [`rename`](rename.md): change key names

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="keyaxis.html">
    <span class="label">Previous</span>
    <span class="title">keyaxis</span>
  </a>
  <a class="next-link" href="label.html">
    <span class="label">Next</span>
    <span class="title">label</span>
  </a>
</div>
