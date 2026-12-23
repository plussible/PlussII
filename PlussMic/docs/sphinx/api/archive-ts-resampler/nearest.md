<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 2acfb47c00f5 -->

# ArchiveTsResampler::nearest

[Back to ArchiveTsResampler API Reference](../../archive_ts_resampler_api_reference)

## Signature

```cpp
pluss::kindle::Archive pluss::kindle::ArchiveTsResampler::nearest() const
```

## What It Does

Puts the records on a regular calendar and fills each empty period with the record closest to it in time.

## Parameters

None.

## Returns

An `Archive` on the regular calendar.

## Errors

Raises `pluss::Error` when the frequency text is empty or the step is not positive (when `resample` is called), when a key has no time labels, and when the archive was declared without a value.

## Practical Examples

### Example 1

Daily periods, where a day without records is filled.

<!-- example: kindle/reference/archive_ts_resampler/nearest_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Archive({
      Catalog({{"price", Stream(pluss::make_series({1.0, 2.0, 3.0, 4.0, 5.0, 6.0}), std::nullopt, pluss::table::Shelf(pluss::make_timeline({"2024-01-01T00:00:00Z", "2024-01-01T12:00:00Z", "2024-01-02T00:00:00Z", "2024-01-02T12:00:00Z", "2024-01-04T00:00:00Z", "2024-01-04T12:00:00Z"})))}}),
      Catalog({{"price", Stream(pluss::make_series({10.0, 20.0, 30.0, 40.0, 50.0, 60.0}), std::nullopt, pluss::table::Shelf(pluss::make_timeline({"2024-01-01T00:00:00Z", "2024-01-01T12:00:00Z", "2024-01-02T00:00:00Z", "2024-01-02T12:00:00Z", "2024-01-04T00:00:00Z", "2024-01-04T12:00:00Z"})))}}),
  });
  std::cout << data.ts().resample("D").nearest() << "\n";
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

Two-day periods.

<!-- example: kindle/reference/archive_ts_resampler/nearest_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Archive({
      Catalog({{"price", Stream(pluss::make_series({1.0, 2.0, 3.0, 4.0, 5.0, 6.0}), std::nullopt, pluss::table::Shelf(pluss::make_timeline({"2024-01-01T00:00:00Z", "2024-01-01T12:00:00Z", "2024-01-02T00:00:00Z", "2024-01-02T12:00:00Z", "2024-01-04T00:00:00Z", "2024-01-04T12:00:00Z"})))}}),
      Catalog({{"price", Stream(pluss::make_series({10.0, 20.0, 30.0, 40.0, 50.0, 60.0}), std::nullopt, pluss::table::Shelf(pluss::make_timeline({"2024-01-01T00:00:00Z", "2024-01-01T12:00:00Z", "2024-01-02T00:00:00Z", "2024-01-02T12:00:00Z", "2024-01-04T00:00:00Z", "2024-01-04T12:00:00Z"})))}}),
  });
  std::cout << data.ts().resample("D", 2).nearest() << "\n";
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
entries per key | 2 each
key names       | the same in every catalog
ptypes          | Series × 2
depth labels    | none
========================================================================================================================
```
<!-- /example -->

### Example 3

Each catalog is resampled on its own.

<!-- example: kindle/reference/archive_ts_resampler/nearest_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Archive({
      Catalog({{"price", Stream(pluss::make_series({1.0, 2.0, 3.0, 4.0, 5.0, 6.0}), std::nullopt, pluss::table::Shelf(pluss::make_timeline({"2024-01-01T00:00:00Z", "2024-01-01T12:00:00Z", "2024-01-02T00:00:00Z", "2024-01-02T12:00:00Z", "2024-01-04T00:00:00Z", "2024-01-04T12:00:00Z"})))}}),
      Catalog({{"price", Stream(pluss::make_series({10.0, 20.0, 30.0, 40.0, 50.0, 60.0}), std::nullopt, pluss::table::Shelf(pluss::make_timeline({"2024-01-01T00:00:00Z", "2024-01-01T12:00:00Z", "2024-01-02T00:00:00Z", "2024-01-02T12:00:00Z", "2024-01-04T00:00:00Z", "2024-01-04T12:00:00Z"})))}}),
  });
  std::cout << data.ts().resample("D").nearest().catalog(1) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=1
keys: [price]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
price                    | Series       | Series[float64]  | 4       | [10, 30, 40, 50]                                 
========================================================================================================================
```
<!-- /example -->

### Example 4

An error: an archive declared without a value cannot be used.

<!-- example: kindle/reference/archive_ts_resampler/nearest_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;

int main() {
  const Archive data;
  try {
    std::cout << data.ts().resample("D").nearest() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "nearest: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
nearest: Archive: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`mean`](mean.md): another way to combine
- [`sum`](sum.md): another way to combine
- [`min`](min.md): another way to combine
- [`max`](max.md): another way to combine
- [`first`](first.md): another way to combine

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="min.html">
    <span class="label">Previous</span>
    <span class="title">min</span>
  </a>
  <a class="next-link" href="sum.html">
    <span class="label">Next</span>
    <span class="title">sum</span>
  </a>
</div>
