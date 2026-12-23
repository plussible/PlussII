<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 61903ba4f235 -->

# ArchiveTimelineAccessor::span

[Back to ArchiveTimelineAccessor API Reference](../../archive_timeline_accessor_api_reference)

## Signature

```cpp
pluss::kindle::Archive pluss::kindle::ArchiveTimelineAccessor::span(const pluss::kindle::Stream& other, const pluss::table::TimelineSpanOptions& options = {}) const
pluss::kindle::Archive pluss::kindle::ArchiveTimelineAccessor::span(const pluss::kindle::Stream& other, pluss::table::TimeUnit unit) const
pluss::kindle::Archive pluss::kindle::ArchiveTimelineAccessor::span(const pluss::Timeline& other, const pluss::table::TimelineSpanOptions& options = {}) const
pluss::kindle::Archive pluss::kindle::ArchiveTimelineAccessor::span(const pluss::Timeline& other, pluss::table::TimeUnit unit) const
```

## What It Does

Replaces each timeline key with the distance between it and `other`, counted in a unit, as numbers. `other` can be a stream or a single `pluss::Timeline`; the unit is given directly or through options.

## Parameters

| Parameter | Meaning |
|---|---|
| `other` | What to measure from: a `Stream` of timestamps or a scalar `pluss::Timeline`. |
| `unit` | The `TimeUnit`: `Nanos`, `Micros`, `Millis`, `Seconds`, `Days`, `Weeks`, `Months`, `Years` or `BusinessDays`. |
| `options` | A `TimelineSpanOptions`; its fields are listed below. |

### TimelineSpanOptions fields

| Field | Type | Default | Effect and when to change it |
|---|---|---|---|
| `unit` | `TimeUnit` | `Days` | The unit the distance is counted in. |
| `mode` | `TimelineSpanMode` | `Complete` | For `Months` and `Years`: `Complete` counts whole calendar periods that have passed; `Boundary` counts the calendar labels crossed. |
| `anchor` | `TimelineSpanAnchor` | `DayOfMonth` | For `Months` and `Years`: `DayOfMonth` needs the day of the month to be reached; `MonthEnd` treats the last days of two months as the same. |
| `signed_result` | `bool` | `true` | True gives a negative distance when `other` is earlier; false gives the size only. |
| `calendar` | `BusinessCalendar` | `Monday to Friday, no holidays` | Which days count for `BusinessDays`. |
| `closed` | `TimelineSpanClosed` | `Right` | Which end of the interval counts when days are counted. |

## Returns

An `Archive` of numbers: each timestamp's distance from `other`.

## Errors

Raises `pluss::Error` when a key of the archive is not a timeline, and when the archive was declared without a value.

## Practical Examples

Every overload and option below appears in at least one example:

- Stream and `Timeline` other
- Unit form and options form
- Calendar units with both `mode` values
- `signed_result`
- A key that is not a timeline
- Undefined archive

### Example 1

Days from a fixed date (a `Timeline`, with a unit).

<!-- example: kindle/reference/archive_timeline/span_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Archive({
      Catalog({{"when", Stream(pluss::make_timeline({"2024-01-31T09:15:30Z", "2024-02-29T23:45:00Z"}))}}),
      Catalog({{"when", Stream(pluss::make_timeline({"2025-03-01T00:00:00Z", "2025-12-31T12:00:00Z"}))}}),
  });
  const auto other = pluss::make_timeline({"2024-01-01T00:00:00Z"});
  std::cout << data.tl().span(other, pluss::table::TimeUnit::Days) << "\n";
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

### Example 2

Hours are not a unit here; seconds are.

<!-- example: kindle/reference/archive_timeline/span_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Archive({
      Catalog({{"when", Stream(pluss::make_timeline({"2024-01-31T09:15:30Z", "2024-02-29T23:45:00Z"}))}}),
      Catalog({{"when", Stream(pluss::make_timeline({"2025-03-01T00:00:00Z", "2025-12-31T12:00:00Z"}))}}),
  });
  const auto other = pluss::make_timeline({"2024-01-01T00:00:00Z"});
  std::cout << data.tl().span(other, pluss::table::TimeUnit::Seconds) << "\n";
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

Months, counting completed months.

<!-- example: kindle/reference/archive_timeline/span_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Archive({
      Catalog({{"when", Stream(pluss::make_timeline({"2024-01-31T09:15:30Z", "2024-02-29T23:45:00Z"}))}}),
      Catalog({{"when", Stream(pluss::make_timeline({"2025-03-01T00:00:00Z", "2025-12-31T12:00:00Z"}))}}),
  });
  const auto other = pluss::make_timeline({"2024-01-01T00:00:00Z"});
  pluss::table::TimelineSpanOptions options;
  options.unit = pluss::table::TimeUnit::Months;
  std::cout << data.tl().span(other, options) << "\n";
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

### Example 4

Months counted as boundaries crossed (`mode` Boundary).

<!-- example: kindle/reference/archive_timeline/span_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Archive({
      Catalog({{"when", Stream(pluss::make_timeline({"2024-01-31T09:15:30Z", "2024-02-29T23:45:00Z"}))}}),
      Catalog({{"when", Stream(pluss::make_timeline({"2025-03-01T00:00:00Z", "2025-12-31T12:00:00Z"}))}}),
  });
  const auto other = pluss::make_timeline({"2024-01-01T00:00:00Z"});
  pluss::table::TimelineSpanOptions options;
  options.unit = pluss::table::TimeUnit::Months;
  options.mode = pluss::table::TimelineSpanMode::Boundary;
  std::cout << data.tl().span(other, options) << "\n";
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

### Example 5

`signed_result` false gives the size of the distance only.

<!-- example: kindle/reference/archive_timeline/span_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Archive({
      Catalog({{"when", Stream(pluss::make_timeline({"2024-01-31T09:15:30Z", "2024-02-29T23:45:00Z"}))}}),
      Catalog({{"when", Stream(pluss::make_timeline({"2025-03-01T00:00:00Z", "2025-12-31T12:00:00Z"}))}}),
  });
  const auto other = pluss::make_timeline({"2030-01-01T00:00:00Z"});
  pluss::table::TimelineSpanOptions options;
  options.signed_result = false;
  std::cout << data.tl().span(other, options) << "\n";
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

### Example 6

The other side as a stream of timestamps.

<!-- example: kindle/reference/archive_timeline/span_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Archive({
      Catalog({{"when", Stream(pluss::make_timeline({"2024-01-31T09:15:30Z", "2024-02-29T23:45:00Z"}))}}),
      Catalog({{"when", Stream(pluss::make_timeline({"2025-03-01T00:00:00Z", "2025-12-31T12:00:00Z"}))}}),
  });
  const auto other = Stream(pluss::make_timeline({"2024-01-01T00:00:00Z", "2024-01-02T00:00:00Z"}));
  std::cout << data.tl().span(other, pluss::table::TimeUnit::Days) << "\n";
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

The stream with options.

<!-- example: kindle/reference/archive_timeline/span_7.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Archive({
      Catalog({{"when", Stream(pluss::make_timeline({"2024-01-31T09:15:30Z", "2024-02-29T23:45:00Z"}))}}),
      Catalog({{"when", Stream(pluss::make_timeline({"2025-03-01T00:00:00Z", "2025-12-31T12:00:00Z"}))}}),
  });
  const auto other = Stream(pluss::make_timeline({"2024-01-01T00:00:00Z", "2024-01-02T00:00:00Z"}));
  pluss::table::TimelineSpanOptions options;
  options.unit = pluss::table::TimeUnit::Weeks;
  std::cout << data.tl().span(other, options) << "\n";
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

### Example 8

An error: a key that is not a timeline.

<!-- example: kindle/reference/archive_timeline/span_8.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Archive({
      Catalog({{"when", Stream(pluss::make_timeline({"2024-01-31T09:15:30Z", "2024-02-29T23:45:00Z"}))}, {"score", Stream(pluss::make_series({1.0, 2.0}))}}),
  });
  try {
    std::cout << data.tl().span(pluss::make_timeline({"2024-01-01T00:00:00Z"}), pluss::table::TimeUnit::Days) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "span: " << e.message() << "\n";
  }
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

### Example 9

An error: an archive declared without a value cannot be used.

<!-- example: kindle/reference/archive_timeline/span_9.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;

int main() {
  const Archive data;
  try {
    std::cout << data.tl().span(pluss::make_timeline({"2024-01-01T00:00:00Z"}), pluss::table::TimeUnit::Days) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "span: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
span: Archive: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`isnat`](isnat.md): a neighbour
- [`valid`](valid.md): a neighbour
- [`year`](year.md): a neighbour
- [`month`](month.md): a neighbour
- [`day`](day.md): a neighbour

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="shift.html">
    <span class="label">Previous</span>
    <span class="title">shift</span>
  </a>
  <a class="next-link" href="time.html">
    <span class="label">Next</span>
    <span class="title">time</span>
  </a>
</div>
