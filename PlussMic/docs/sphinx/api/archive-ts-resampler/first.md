<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 84893fb9cfe6 -->

# ArchiveTsResampler::first

[Back to ArchiveTsResampler API Reference](../../archive_ts_resampler_api_reference)

## Signature

```cpp
pluss::kindle::Archive pluss::kindle::ArchiveTsResampler::first() const
```

## What It Does

Gives the first record in each period.

## Parameters

None.

## Returns

An `Archive` with one record per period, in every catalog.

## Errors

Raises `pluss::Error` when the frequency text is empty or the step is not positive (when `resample` is called), when a key has no time labels, and when the archive was declared without a value.

## Practical Examples

### Example 1

The first record for each day.

<!-- example: kindle/reference/archive_ts_resampler/first_1.cpp -->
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
  std::cout << data.ts().resample("D").first() << "\n";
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

The first record for each two days (`step` 2).

<!-- example: kindle/reference/archive_ts_resampler/first_2.cpp -->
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
  std::cout << data.ts().resample("D", 2).first() << "\n";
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

The first record for each month, starting on the first.

<!-- example: kindle/reference/archive_ts_resampler/first_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Archive({
      Catalog({{"price", Stream(pluss::make_series({100.0, 104.0, 108.0, 107.0}), std::nullopt, pluss::table::Shelf(pluss::make_timeline({"2024-01-05T00:00:00Z", "2024-01-20T00:00:00Z", "2024-02-03T00:00:00Z", "2024-03-02T00:00:00Z"})))}}),
  });
  std::cout << data.ts().resample("MS").first() << "\n";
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

An error: records with no time labels cannot be put into periods.

<!-- example: kindle/reference/archive_ts_resampler/first_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Archive({
      Catalog({{"price", Stream(pluss::make_series({1.0, 2.0, 3.0}))}}),
  });
  try {
    std::cout << data.ts().resample("D").first() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "first: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
first: Archive::ts().resample: cases must be Timeline. Set a timeline as the labels first (label().set)
```
<!-- /example -->

### Example 5

An error: the step must be positive.

<!-- example: kindle/reference/archive_ts_resampler/first_5.cpp -->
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
  try {
    std::cout << data.ts().resample("D", 0).first() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "first: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
first: Archive::ts().resample: step must be positive
```
<!-- /example -->

### Example 6

An error: an archive declared without a value cannot be used.

<!-- example: kindle/reference/archive_ts_resampler/first_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;

int main() {
  const Archive data;
  try {
    std::cout << data.ts().resample("D").first() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "first: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
first: Archive: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`mean`](mean.md): another way to combine
- [`sum`](sum.md): another way to combine
- [`min`](min.md): another way to combine
- [`max`](max.md): another way to combine
- [`last`](last.md): another way to combine

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="ffill.html">
    <span class="label">Previous</span>
    <span class="title">ffill</span>
  </a>
  <a class="next-link" href="last.html">
    <span class="label">Next</span>
    <span class="title">last</span>
  </a>
</div>
