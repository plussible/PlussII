<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 179cd19254b4 -->

# ArchiveTimeSeriesAccessor::asfreq

[Back to ArchiveTimeSeriesAccessor API Reference](../../archive_ts_accessor_api_reference)

## Signature

```cpp
pluss::kindle::Archive pluss::kindle::ArchiveTimeSeriesAccessor::asfreq(std::string_view freq, std::int64_t step = 1, pluss::subsp::stats::ts::GapFillMode fill_mode = pluss::subsp::stats::ts::GapFillMode::Forward, std::optional<double> constant = std::nullopt, pluss::subsp::stats::ts::ResampleOp op = pluss::subsp::stats::ts::ResampleOp::Last) const
```

## What It Does

Puts the records of every catalog on a regular calendar in one call: periods that have a record keep it (the `op` chooses among several), and a period without one is filled by `fill_mode`. It is `resample(freq, step)` followed by a combine and a fill.

## Parameters

| Parameter | Meaning |
|---|---|
| `freq` | The period unit as text. |
| `step` | Units per period (default 1). |
| `fill_mode` | A `GapFillMode`: `Forward` (default), `Backward`, `Zero` or `Constant`. |
| `constant` | The value for `Constant`. |
| `op` | A `ResampleOp` for combining the records of one period: `Mean`, `Sum`, `Min`, `Max`, `First`, `Last` (default) or `Count`. |

## Returns

An `Archive` on the regular calendar.

## Errors

Raises `pluss::Error` when the frequency is empty, when the step is not positive, when the fill mode is `Constant` without a constant, when a key has no time labels, and when the archive was declared without a value.

## Practical Examples

### Example 1

Daily, forward-filled by default, taking the last record of a day.

<!-- example: kindle/reference/archive_ts/asfreq_1.cpp -->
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
  std::cout << data.ts().asfreq("D") << "\n";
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

Fill the empty days with zero.

<!-- example: kindle/reference/archive_ts/asfreq_2.cpp -->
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
  std::cout << data.ts().asfreq("D", 1, pluss::subsp::stats::ts::GapFillMode::Zero) << "\n";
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

Fill with a constant.

<!-- example: kindle/reference/archive_ts/asfreq_3.cpp -->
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
  std::cout << data.ts().asfreq("D", 1, pluss::subsp::stats::ts::GapFillMode::Constant, 9.5) << "\n";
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

Fill backward.

<!-- example: kindle/reference/archive_ts/asfreq_4.cpp -->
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
  std::cout << data.ts().asfreq("D", 1, pluss::subsp::stats::ts::GapFillMode::Backward) << "\n";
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

Combine the records of a day with the `op`.

<!-- example: kindle/reference/archive_ts/asfreq_5.cpp -->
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
  std::cout << data.ts().asfreq("D", 1, pluss::subsp::stats::ts::GapFillMode::Forward, std::nullopt, pluss::subsp::stats::ts::ResampleOp::Sum) << "\n";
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

Two-day periods with `step`.

<!-- example: kindle/reference/archive_ts/asfreq_6.cpp -->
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
  std::cout << data.ts().asfreq("D", 2) << "\n";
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

### Example 7

An error: a constant fill needs a constant.

<!-- example: kindle/reference/archive_ts/asfreq_7.cpp -->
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
    std::cout << data.ts().asfreq("D", 1, pluss::subsp::stats::ts::GapFillMode::Constant) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "asfreq: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
asfreq: Archive::ts().fill_gaps: constant mode requires a value
```
<!-- /example -->

### Example 8

An error: an archive declared without a value cannot be used.

<!-- example: kindle/reference/archive_ts/asfreq_8.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;

int main() {
  const Archive data;
  try {
    std::cout << data.ts().asfreq("D") << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "asfreq: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
asfreq: Archive: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`returns`](returns.md): a neighbour
- [`diff`](diff.md): a neighbour
- [`rolling`](rolling.md): a neighbour
- [`fill_gaps`](fill_gaps.md): a neighbour
- [`sort`](sort.md): a neighbour
- [`resample`](resample.md): combine with a resampler

<div class="pluss-inline-prev-next">
  <a class="next-link" href="diff.html">
    <span class="label">Next</span>
    <span class="title">diff</span>
  </a>
</div>
