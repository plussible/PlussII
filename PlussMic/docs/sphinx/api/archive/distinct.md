<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: b46761567d97 -->

# Archive::distinct

[Back to Archive API Reference](../../archive_api_reference)

## Signature

```cpp
pluss::kindle::Archive pluss::kindle::Archive::distinct(pluss::kindle::DistinctOptions options = {}) const
```

## What It Does

Keeps the distinct values of each key, in the order first seen, in every catalog on its own. The keys of a catalog can end up with different lengths.

## Parameters

| Parameter | Meaning |
|---|---|
| `options` | A `DistinctOptions`: `dropnull` (default true) leaves missing values out; false keeps one missing value as a value of its own. |

## Returns

An `Archive` of the same depth whose keys hold each value once.

## Errors

Raises `pluss::Error` when the archive was declared without a value.

## Practical Examples

### Example 1

Repeated values go; the first of each stays.

<!-- example: kindle/reference/archive/distinct_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Archive({
      Catalog({{"city", Stream(pluss::make_note({"Accra", "Tema", "Accra", "Tema", "Ho"}))}, {"score", Stream(pluss::make_series({1.0, 2.0, 1.0, 1.0, 3.0}))}}),
      Catalog({{"city", Stream(pluss::make_note({"Wa", "Wa", "Ho"}))}, {"score", Stream(pluss::make_series({5.0, 5.0, 6.0}))}}),
  });
  std::cout << data.distinct() << "\n";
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
entries per key | 2 to 3 (10 in all)
key names       | the same in every catalog
ptypes          | Note × 2, Series × 2
depth labels    | none
========================================================================================================================
```
<!-- /example -->

### Example 2

Missing values are left out by default.

<!-- example: kindle/reference/archive/distinct_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Archive({
      Catalog({{"score", Stream(pluss::make_series({1.0, 2.0, 1.0, 9.0, 9.0}), pluss::make_series({true, true, true, false, false}))}}),
  });
  std::cout << data.distinct() << "\n";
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
depth           | 1 catalogs
keys            | 1 each
entries per key | 2 each
key names       | the same in every catalog
ptypes          | Series × 1
depth labels    | none
========================================================================================================================
```
<!-- /example -->

### Example 3

With `dropnull` false one missing value stays as a value of its own.

<!-- example: kindle/reference/archive/distinct_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Archive({
      Catalog({{"score", Stream(pluss::make_series({1.0, 2.0, 1.0, 9.0, 9.0}), pluss::make_series({true, true, true, false, false}))}}),
  });
  pluss::kindle::DistinctOptions options;
  options.dropnull = false;
  std::cout << data.distinct(options) << "\n";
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
depth           | 1 catalogs
keys            | 1 each
entries per key | 3 each
key names       | the same in every catalog
ptypes          | Series × 1
depth labels    | none
========================================================================================================================
```
<!-- /example -->

### Example 4

An error: an archive declared without a value cannot be used.

<!-- example: kindle/reference/archive/distinct_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;

int main() {
  const Archive data;
  try {
    std::cout << data.distinct() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "distinct: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
distinct: Archive: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`freq`](freq.md): count each value
- [`ndistinct`](ndistinct.md): count the distinct values

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="depth.html">
    <span class="label">Previous</span>
    <span class="title">depth</span>
  </a>
  <a class="next-link" href="dloc.html">
    <span class="label">Next</span>
    <span class="title">dloc</span>
  </a>
</div>
