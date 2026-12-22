<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 4dbc7d06a045 -->

# ArchiveTimeSeriesAccessor::log_returns

[Back to ArchiveTimeSeriesAccessor API Reference](../../archive_ts_accessor_api_reference)

## Signature

```cpp
pluss::kindle::Archive pluss::kindle::ArchiveTimeSeriesAccessor::log_returns(std::int64_t periods = 1) const
```

## What It Does

Gives the logarithmic return of each record against the record `periods` positions earlier: `log(x[i] / x[i - periods])`. The first `periods` records of each catalog are missing.

## Parameters

| Parameter | Meaning |
|---|---|
| `periods` | How many positions to look back (default 1). Must be positive. |

## Returns

An `Archive` of the same shape holding the log returns.

## Errors

Raises `pluss::Error` when a catalog has no numeric key (a key that is not numeric is left out of the result), and when the archive was declared without a value.

## Practical Examples

### Example 1

One-step log returns, the default.

<!-- example: kindle/reference/archive_ts/log_returns_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Archive({
      Catalog({{"price", Stream(pluss::make_series({100.0, 110.0, 99.0, 120.0}))}}),
      Catalog({{"price", Stream(pluss::make_series({50.0, 55.0, 60.0, 54.0}))}}),
  });
  std::cout << data.ts().log_returns() << "\n";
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

Two-step log returns.

<!-- example: kindle/reference/archive_ts/log_returns_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Archive({
      Catalog({{"price", Stream(pluss::make_series({100.0, 110.0, 99.0, 120.0}))}}),
      Catalog({{"price", Stream(pluss::make_series({50.0, 55.0, 60.0, 54.0}))}}),
  });
  std::cout << data.ts().log_returns(2) << "\n";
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

A missing value makes the returns that use it missing.

<!-- example: kindle/reference/archive_ts/log_returns_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Archive({
      Catalog({{"price", Stream(pluss::make_series({100.0, 110.0, 99.0, 120.0}), pluss::make_series({true, false, true, true}))}}),
      Catalog({{"price", Stream(pluss::make_series({50.0, 55.0, 60.0, 54.0}))}}),
  });
  std::cout << data.ts().log_returns() << "\n";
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

A key that is not numeric is left out of the result.

<!-- example: kindle/reference/archive_ts/log_returns_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Archive({
      Catalog({{"price", Stream(pluss::make_series({100.0, 110.0}))}, {"city", Stream(pluss::make_note({"a", "b"}))}}),
  });
  std::cout << data.ts().log_returns(1) << "\n";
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

### Example 5

An error: no key is numeric.

<!-- example: kindle/reference/archive_ts/log_returns_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Archive({
      Catalog({{"city", Stream(pluss::make_note({"a", "b"}))}}),
  });
  try {
    std::cout << data.ts().log_returns(1) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "log_returns: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
log_returns: Archive::ts: no numeric key to treat as a time series; select value keys with keys({...}).ts()
```
<!-- /example -->

### Example 6

An error: an archive declared without a value cannot be used.

<!-- example: kindle/reference/archive_ts/log_returns_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;

int main() {
  const Archive data;
  try {
    std::cout << data.ts().log_returns(1) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "log_returns: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
log_returns: Archive: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`returns`](returns.md): a neighbour
- [`diff`](diff.md): a neighbour
- [`lag`](lag.md): a neighbour
- [`lead`](lead.md): a neighbour
- [`rolling`](rolling.md): a neighbour

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="lead.html">
    <span class="label">Previous</span>
    <span class="title">lead</span>
  </a>
  <a class="next-link" href="resample.html">
    <span class="label">Next</span>
    <span class="title">resample</span>
  </a>
</div>
