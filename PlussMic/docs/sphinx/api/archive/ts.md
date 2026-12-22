<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: e987523bf266 -->

# Archive::ts

[Back to Archive API Reference](../../archive_api_reference)

## Signature

```cpp
pluss::kindle::ArchiveTimeSeriesAccessor pluss::kindle::Archive::ts() const
```

## What It Does

Returns the accessor for time-series operations: returns, differences, lags, rolling and expanding windows, resampling and the rest, each applied to every catalog. See [`ArchiveTimeSeriesAccessor`](../../archive_ts_accessor_api_reference).

## Parameters

None.

## Returns

An `ArchiveTimeSeriesAccessor` bound to the keys of the first catalog.

## Errors

Raises `pluss::Error` when the archive was declared without a value.

## Practical Examples

### Example 1

The one-step difference of each series.

<!-- example: kindle/reference/archive/ts_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Archive({
      Catalog({{"price", Stream(pluss::make_series({100.0, 101.0, 103.0, 102.0}))}}),
      Catalog({{"price", Stream(pluss::make_series({50.0, 51.0, 55.0, 54.0}))}}),
  });
  std::cout << data.ts().diff() << "\n";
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
entries per key | 4 each
key names       | the same in every catalog
ptypes          | Series × 2
depth labels    | none
========================================================================================================================
```
<!-- /example -->

### Example 2

The value one step earlier.

<!-- example: kindle/reference/archive/ts_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Archive({
      Catalog({{"price", Stream(pluss::make_series({100.0, 101.0, 103.0, 102.0}))}}),
      Catalog({{"price", Stream(pluss::make_series({50.0, 51.0, 55.0, 54.0}))}}),
  });
  std::cout << data.ts().lag() << "\n";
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
entries per key | 4 each
key names       | the same in every catalog
ptypes          | Series × 2
depth labels    | none
========================================================================================================================
```
<!-- /example -->

### Example 3

A rolling mean over two records.

<!-- example: kindle/reference/archive/ts_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Archive({
      Catalog({{"price", Stream(pluss::make_series({100.0, 101.0, 103.0, 102.0}))}}),
      Catalog({{"price", Stream(pluss::make_series({50.0, 51.0, 55.0, 54.0}))}}),
  });
  std::cout << data.ts().rolling(2) << "\n";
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
entries per key | 4 each
key names       | the same in every catalog
ptypes          | Series × 2
depth labels    | none
========================================================================================================================
```
<!-- /example -->

### Example 4

An error: an archive declared without a value cannot be used.

<!-- example: kindle/reference/archive/ts_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;

int main() {
  const Archive data;
  try {
    std::cout << data.ts().diff() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "ts: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
ts: Archive: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`tl`](tl.md): time features
- [`cast`](cast.md): read text as numbers

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="to_string.html">
    <span class="label">Previous</span>
    <span class="title">to_string</span>
  </a>
  <a class="next-link" href="unique.html">
    <span class="label">Next</span>
    <span class="title">unique</span>
  </a>
</div>
