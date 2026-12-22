<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 1e3a139f0908 -->

# Archive::ndistinct

[Back to Archive API Reference](../../archive_api_reference)

## Signature

```cpp
pluss::kindle::Archive pluss::kindle::Archive::ndistinct(pluss::kindle::DistinctOptions options = {}) const
```

## What It Does

Counts the distinct values of each key, in every catalog on its own. The result has one record per key.

## Parameters

| Parameter | Meaning |
|---|---|
| `options` | A `DistinctOptions`: `dropnull` (default true) leaves missing values out of the count; false counts them as one more value. |

## Returns

An `Archive` of the same depth holding the counts.

## Errors

Raises `pluss::Error` when the archive was declared without a value.

## Practical Examples

### Example 1

Count the distinct values per key and date.

<!-- example: kindle/reference/archive/ndistinct_1.cpp -->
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
  std::cout << data.ndistinct() << "\n";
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
entries per key | 1 each
key names       | the same in every catalog
ptypes          | Series × 4
depth labels    | none
========================================================================================================================
```
<!-- /example -->

### Example 2

Missing values are not counted by default.

<!-- example: kindle/reference/archive/ndistinct_2.cpp -->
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
  std::cout << data.ndistinct() << "\n";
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
entries per key | 1 each
key names       | the same in every catalog
ptypes          | Series × 1
depth labels    | none
========================================================================================================================
```
<!-- /example -->

### Example 3

With `dropnull` false the missing value counts as one more.

<!-- example: kindle/reference/archive/ndistinct_3.cpp -->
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
  std::cout << data.ndistinct(options) << "\n";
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
entries per key | 1 each
key names       | the same in every catalog
ptypes          | Series × 1
depth labels    | none
========================================================================================================================
```
<!-- /example -->

### Example 4

An error: an archive declared without a value cannot be used.

<!-- example: kindle/reference/archive/ndistinct_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;

int main() {
  const Archive data;
  try {
    std::cout << data.ndistinct() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "ndistinct: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
ndistinct: Archive: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`distinct`](distinct.md): the values themselves
- [`freq`](freq.md): how often each occurs

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="minrecords.html">
    <span class="label">Previous</span>
    <span class="title">minrecords</span>
  </a>
  <a class="next-link" href="nkeys.html">
    <span class="label">Next</span>
    <span class="title">nkeys</span>
  </a>
</div>
