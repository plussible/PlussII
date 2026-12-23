<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 7b0f4592afc2 -->

# ArchiveTimeSeriesAccessor::ewm

[Back to ArchiveTimeSeriesAccessor API Reference](../../archive_ts_accessor_api_reference)

## Signature

```cpp
pluss::kindle::Archive pluss::kindle::ArchiveTimeSeriesAccessor::ewm(double alpha, pluss::table::WindowStatistic statistic = pluss::table::WindowStatistic::Mean, bool adjusted = true, bool bias_corrected = true, std::int64_t min_count = 1, bool ignore_nulls = false) const
```

## What It Does

Computes an exponentially weighted statistic, in every catalog: recent records weigh more, by the smoothing factor `alpha`.

## Parameters

| Parameter | Meaning |
|---|---|
| `alpha` | The smoothing factor, greater than 0 and at most 1. |
| `statistic` | A `WindowStatistic` (default `Mean`). |
| `adjusted` | True (default) divides by the weights seen so far; false uses the recursive form. |
| `bias_corrected` | True (default) corrects the bias of `Var` and `Std`. |
| `min_count` | Fewest present values needed before a result is given (default 1). |
| `ignore_nulls` | False (default) lets a missing value count as a gap in the weights; true skips it. |

## Returns

An `Archive` of the same shape holding the weighted statistic.

## Errors

Raises `pluss::Error` when `alpha` is not in (0, 1], when a catalog has no numeric key (a key that is not numeric is left out of the result), and when the archive was declared without a value.

## Practical Examples

### Example 1

An exponentially weighted mean.

<!-- example: kindle/reference/archive_ts/ewm_1.cpp -->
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
  std::cout << data.ts().ewm(0.5) << "\n";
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

A variance rather than a mean.

<!-- example: kindle/reference/archive_ts/ewm_2.cpp -->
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
  std::cout << data.ts().ewm(0.5, pluss::table::WindowStatistic::Var) << "\n";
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

`adjusted` false uses the recursive form.

<!-- example: kindle/reference/archive_ts/ewm_3.cpp -->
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
  std::cout << data.ts().ewm(0.5, pluss::table::WindowStatistic::Mean, false) << "\n";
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

`min_count` makes the first results missing.

<!-- example: kindle/reference/archive_ts/ewm_4.cpp -->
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
  std::cout << data.ts().ewm(0.5, pluss::table::WindowStatistic::Mean, true, true, 3) << "\n";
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

### Example 5

`ignore_nulls` skips missing values instead of weighting across them.

<!-- example: kindle/reference/archive_ts/ewm_5.cpp -->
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
  std::cout << data.ts().ewm(0.5, pluss::table::WindowStatistic::Mean, true, true, 1, true) << "\n";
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

### Example 6

An error: alpha must be in (0, 1].

<!-- example: kindle/reference/archive_ts/ewm_6.cpp -->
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
  try {
    std::cout << data.ts().ewm(0.0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "ewm: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
ewm: Archive::ts().ewm: alpha must be in (0, 1]
```
<!-- /example -->

### Example 7

A key that is not numeric is left out of the result.

<!-- example: kindle/reference/archive_ts/ewm_7.cpp -->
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
  std::cout << data.ts().ewm(0.5) << "\n";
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

### Example 8

An error: no key is numeric.

<!-- example: kindle/reference/archive_ts/ewm_8.cpp -->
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
    std::cout << data.ts().ewm(0.5) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "ewm: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
ewm: Archive::ts: no numeric key to treat as a time series; select value keys with keys({...}).ts()
```
<!-- /example -->

### Example 9

An error: an archive declared without a value cannot be used.

<!-- example: kindle/reference/archive_ts/ewm_9.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;

int main() {
  const Archive data;
  try {
    std::cout << data.ts().ewm(0.5) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "ewm: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
ewm: Archive: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`returns`](returns.md): a neighbour
- [`log_returns`](log_returns.md): a neighbour
- [`diff`](diff.md): a neighbour
- [`lag`](lag.md): a neighbour
- [`lead`](lead.md): a neighbour

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="diff.html">
    <span class="label">Previous</span>
    <span class="title">diff</span>
  </a>
  <a class="next-link" href="expanding.html">
    <span class="label">Next</span>
    <span class="title">expanding</span>
  </a>
</div>
