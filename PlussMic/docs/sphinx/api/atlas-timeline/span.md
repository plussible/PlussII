<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: b2389181e7ee -->

# AtlasTimelineAccessor::span

[Back to AtlasTimelineAccessor API Reference](../../atlas_timeline_accessor_api_reference)

## Signature

```cpp
pluss::table::Atlas pluss::table::AtlasTimelineAccessor::span(const pluss::table::Shelf& other, const TimelineSpanOptions& options = {}) const
pluss::table::Atlas pluss::table::AtlasTimelineAccessor::span(const pluss::table::Shelf& other, TimeUnit unit) const
pluss::table::Atlas pluss::table::AtlasTimelineAccessor::span(const pluss::Timeline& other, const TimelineSpanOptions& options = {}) const
pluss::table::Atlas pluss::table::AtlasTimelineAccessor::span(const pluss::Timeline& other, TimeUnit unit) const
```

## What It Does

Replaces each timeline feature with the distance between it and `other`, counted in a unit, as numbers. `other` can be a shelf or a single `pluss::Timeline`; the unit is given directly or through options.

## Parameters

| Parameter | Meaning |
|---|---|
| `other` | What to measure from: a `Shelf` of timestamps or a scalar `pluss::Timeline`. |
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

An `Atlas` of numbers: each timestamp's distance from `other`.

## Errors

Raises `pluss::Error` when a feature of the atlas is not a timeline, and when the atlas was declared without a value.

## Practical Examples

Every overload and option below appears in at least one example:

- Shelf and `Timeline` other
- Unit form and options form
- Calendar units with both `mode` values
- `signed_result`
- A feature that is not a timeline
- Undefined atlas

### Example 1

Days from a fixed date (a `Timeline`, with a unit).

<!-- example: table/reference/atlas_timeline/span_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::table::Atlas;
using pluss::table::DataFrame;
using pluss::table::Shelf;

int main() {
  const auto data = Atlas({
      DataFrame({{"when", Shelf(pluss::make_timeline({"2024-01-31T09:15:30Z", "2024-02-29T23:45:00Z"}))}}),
      DataFrame({{"when", Shelf(pluss::make_timeline({"2025-03-01T00:00:00Z", "2025-12-31T12:00:00Z"}))}}),
  });
  const auto other = pluss::make_timeline({"2024-01-01T00:00:00Z"});
  std::cout << data.tl().span(other, pluss::table::TimeUnit::Days).frame(0) << "\n";
  return 0;
}
```

Output

```text
===========
     | when
-----------
0    | -30 
1    | -59 
-----------
[2 cs x 1 feat]
```
<!-- /example -->

### Example 2

Hours are not a unit here; seconds are.

<!-- example: table/reference/atlas_timeline/span_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::table::Atlas;
using pluss::table::DataFrame;
using pluss::table::Shelf;

int main() {
  const auto data = Atlas({
      DataFrame({{"when", Shelf(pluss::make_timeline({"2024-01-31T09:15:30Z", "2024-02-29T23:45:00Z"}))}}),
      DataFrame({{"when", Shelf(pluss::make_timeline({"2025-03-01T00:00:00Z", "2025-12-31T12:00:00Z"}))}}),
  });
  const auto other = pluss::make_timeline({"2024-01-01T00:00:00Z"});
  std::cout << data.tl().span(other, pluss::table::TimeUnit::Seconds).frame(0) << "\n";
  return 0;
}
```

Output

```text
===============
     | when    
---------------
0    | -2625330
1    | -5183100
---------------
[2 cs x 1 feat]
```
<!-- /example -->

### Example 3

Months, counting completed months.

<!-- example: table/reference/atlas_timeline/span_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::table::Atlas;
using pluss::table::DataFrame;
using pluss::table::Shelf;

int main() {
  const auto data = Atlas({
      DataFrame({{"when", Shelf(pluss::make_timeline({"2024-01-31T09:15:30Z", "2024-02-29T23:45:00Z"}))}}),
      DataFrame({{"when", Shelf(pluss::make_timeline({"2025-03-01T00:00:00Z", "2025-12-31T12:00:00Z"}))}}),
  });
  const auto other = pluss::make_timeline({"2024-01-01T00:00:00Z"});
  pluss::table::TimelineSpanOptions options;
  options.unit = pluss::table::TimeUnit::Months;
  std::cout << data.tl().span(other, options).frame(0) << "\n";
  return 0;
}
```

Output

```text
===========
     | when
-----------
0    |  0  
1    | -1  
-----------
[2 cs x 1 feat]
```
<!-- /example -->

### Example 4

Months counted as boundaries crossed (`mode` Boundary).

<!-- example: table/reference/atlas_timeline/span_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::table::Atlas;
using pluss::table::DataFrame;
using pluss::table::Shelf;

int main() {
  const auto data = Atlas({
      DataFrame({{"when", Shelf(pluss::make_timeline({"2024-01-31T09:15:30Z", "2024-02-29T23:45:00Z"}))}}),
      DataFrame({{"when", Shelf(pluss::make_timeline({"2025-03-01T00:00:00Z", "2025-12-31T12:00:00Z"}))}}),
  });
  const auto other = pluss::make_timeline({"2024-01-01T00:00:00Z"});
  pluss::table::TimelineSpanOptions options;
  options.unit = pluss::table::TimeUnit::Months;
  options.mode = pluss::table::TimelineSpanMode::Boundary;
  std::cout << data.tl().span(other, options).frame(0) << "\n";
  return 0;
}
```

Output

```text
===========
     | when
-----------
0    |  0  
1    | -1  
-----------
[2 cs x 1 feat]
```
<!-- /example -->

### Example 5

`signed_result` false gives the size of the distance only.

<!-- example: table/reference/atlas_timeline/span_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::table::Atlas;
using pluss::table::DataFrame;
using pluss::table::Shelf;

int main() {
  const auto data = Atlas({
      DataFrame({{"when", Shelf(pluss::make_timeline({"2024-01-31T09:15:30Z", "2024-02-29T23:45:00Z"}))}}),
      DataFrame({{"when", Shelf(pluss::make_timeline({"2025-03-01T00:00:00Z", "2025-12-31T12:00:00Z"}))}}),
  });
  const auto other = pluss::make_timeline({"2030-01-01T00:00:00Z"});
  pluss::table::TimelineSpanOptions options;
  options.signed_result = false;
  std::cout << data.tl().span(other, options).frame(0) << "\n";
  return 0;
}
```

Output

```text
===========
     | when
-----------
0    | 2161
1    | 2132
-----------
[2 cs x 1 feat]
```
<!-- /example -->

### Example 6

The other side as a shelf of timestamps.

<!-- example: table/reference/atlas_timeline/span_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::table::Atlas;
using pluss::table::DataFrame;
using pluss::table::Shelf;

int main() {
  const auto data = Atlas({
      DataFrame({{"when", Shelf(pluss::make_timeline({"2024-01-31T09:15:30Z", "2024-02-29T23:45:00Z"}))}}),
      DataFrame({{"when", Shelf(pluss::make_timeline({"2025-03-01T00:00:00Z", "2025-12-31T12:00:00Z"}))}}),
  });
  const auto other = Shelf(pluss::make_timeline({"2024-01-01T00:00:00Z", "2024-01-02T00:00:00Z"}));
  std::cout << data.tl().span(other, pluss::table::TimeUnit::Days).frame(0) << "\n";
  return 0;
}
```

Output

```text
===========
     | when
-----------
0    | -30 
1    | -58 
-----------
[2 cs x 1 feat]
```
<!-- /example -->

### Example 7

The shelf with options.

<!-- example: table/reference/atlas_timeline/span_7.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::table::Atlas;
using pluss::table::DataFrame;
using pluss::table::Shelf;

int main() {
  const auto data = Atlas({
      DataFrame({{"when", Shelf(pluss::make_timeline({"2024-01-31T09:15:30Z", "2024-02-29T23:45:00Z"}))}}),
      DataFrame({{"when", Shelf(pluss::make_timeline({"2025-03-01T00:00:00Z", "2025-12-31T12:00:00Z"}))}}),
  });
  const auto other = Shelf(pluss::make_timeline({"2024-01-01T00:00:00Z", "2024-01-02T00:00:00Z"}));
  pluss::table::TimelineSpanOptions options;
  options.unit = pluss::table::TimeUnit::Weeks;
  std::cout << data.tl().span(other, options).frame(0) << "\n";
  return 0;
}
```

Output

```text
===========
     | when
-----------
0    | -4  
1    | -8  
-----------
[2 cs x 1 feat]
```
<!-- /example -->

### Example 8

An error: a feature that is not a timeline.

<!-- example: table/reference/atlas_timeline/span_8.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::table::Atlas;
using pluss::table::DataFrame;
using pluss::table::Shelf;

int main() {
  const auto data = Atlas({
      DataFrame({{"when", Shelf(pluss::make_timeline({"2024-01-31T09:15:30Z", "2024-02-29T23:45:00Z"}))}, {"score", Shelf(pluss::make_series({1.0, 2.0}))}}),
  });
  try {
    std::cout << data.tl().span(pluss::make_timeline({"2024-01-01T00:00:00Z"}), pluss::table::TimeUnit::Days).frame(0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "span: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
span: Atlas::tl: no features supplied; current frame contains non-Timeline feature 'score'. Select timeline feature(s) first, e.g. atlas.features({"date"}).tl()
```
<!-- /example -->

### Example 9

An error: an atlas declared without a value cannot be used.

<!-- example: table/reference/atlas_timeline/span_9.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::table::Atlas;

int main() {
  const Atlas data;
  try {
    std::cout << data.tl().span(pluss::make_timeline({"2024-01-01T00:00:00Z"}), pluss::table::TimeUnit::Days).frame(0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "span: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
span: Atlas::tl: atlas is undefined. It has no value: it was declared without one, or its value was moved to another variable. Give it a value before passing it.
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
