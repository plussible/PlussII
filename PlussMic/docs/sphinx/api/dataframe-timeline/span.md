<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 695168455342 -->

# DataFrameTimelineAccessor::span

[Back to DataFrameTimelineAccessor API Reference](../../dataframe_timeline_accessor_api_reference)

## Signature

```cpp
DataFrame DataFrameTimelineAccessor::span(const DataFrame& other, const TimelineSpanOptions& options = {}) const
DataFrame DataFrameTimelineAccessor::span(const DataFrame& other, TimeUnit unit) const
DataFrame DataFrameTimelineAccessor::span(const pluss::Timeline& other, const TimelineSpanOptions& options = {}) const
DataFrame DataFrameTimelineAccessor::span(const pluss::Timeline& other, TimeUnit unit) const
DataFrame DataFrameTimelineAccessor::span(const Shelf& other, const TimelineSpanOptions& options = {}) const
DataFrame DataFrameTimelineAccessor::span(const Shelf& other, TimeUnit unit) const
```

## What It Does

Replaces every selected `Timeline` feature with the elapsed
distance between it and `other`, in `options.unit` (or plain `unit`) — same
feature name, now a numeric `Series`. `other` can be another `DataFrame`
(paired feature-by-feature, by matching name), a bare `Shelf`, or a
`pluss::Timeline`.

Fixed-duration units (`Nanos`/`Micros`/`Millis`/`Seconds`/`Days`/`Weeks`) are
plain elapsed-time differences. Calendar units (`Months`/`Years`) count
completed calendar periods or crossed calendar boundaries, per
`options.mode`. `BusinessDays` counts business days per `options.calendar`
(default: Monday-Friday, no holidays).

- Calendar units (`Months`/`Years`) and `BusinessDays` require `*this` and
  `other` to share the same timezone — mismatched timezones throw; convert
  one side with [`tz()`](tz.md) first.
- `anchor = TimelineSpanAnchor::MonthEnd` changes `Complete`-mode completion
  so that two month-end dates (e.g. January 31st and February 29th in a leap
  year) count as equivalent, rather than requiring an exact day-of-month
  match.
- `BusinessDays` uses `options.calendar` (default: Monday-Friday, no
  holidays); built-in presets include `BusinessCalendar::monfri()`,
  `usa_federal(...)`, `canada_federal(...)`, `uk_bank(...)`, `target2(...)`,
  and `nyse(...)`. Holidays are local epoch-day labels (e.g. from
  `.tl().epoch(TimeUnit::Days)`), not epoch nanoseconds. See the manual's
  "Timeline spans" section for worked `BusinessDays` examples.
- `signed_result = false` returns the absolute magnitude instead of a
  direction-sensitive (possibly negative) value.
- `DataFrame::tl()` requires **every** feature on the calling frame to already
  be `Timeline`-kind — narrow with
  [`features()`](../dataframe/features.md) first if needed.
- If either side is `NaT` for a row, that row's span displays as `"NULL"`.

## Parameters

**other** (`const DataFrame&` / `const Shelf&` / `const pluss::Timeline&`)

The right-hand timestamp(s). For the `DataFrame` overload, every selected
feature name on `*this` must also exist on `other`; each is paired by name.

**options** (`const TimelineSpanOptions&`)

`unit` (default `TimeUnit::Days`), `mode` (`Complete` — fully elapsed calendar
units, default; or `Boundary` — crossed calendar labels; only affects
`Months`/`Years`), `anchor` (`DayOfMonth` — strict day-of-month completion,
default; or `MonthEnd` — treat matching month-end dates as equivalent),
`signed_result` (default `true` — negative when `other` precedes `*this`;
`false` returns the absolute magnitude), and `calendar` (a `BusinessCalendar`,
only used for `BusinessDays`).

**unit** (`TimeUnit`, convenience overload)

Shorthand for `TimelineSpanOptions{.unit = unit}` with every other option left
at its default.

## Returns

`DataFrame`
    A new frame with each selected time feature replaced by an `Int64` Series
    of elapsed distances to `other`.

## Errors

Raises `pluss::Error` when the frame was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Fixed-duration span in whole days.

<!-- example: table/reference/dataframe_timeline/span_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto starts = DataFrame(
      {{"ts", Shelf(pluss::make_timeline({
            "2024-01-31T00:00:00Z",
            "2024-02-29T00:00:00Z",
            "2024-01-01T00:00:00Z",
        }))}});
  auto ends = DataFrame(
      {{"ts", Shelf(pluss::make_timeline({
            "2024-02-01T00:00:00Z",
            "2025-02-28T00:00:00Z",
            "2024-01-05T00:00:00Z",
        }))}});
  std::cout << starts; std::cout << "\n";
  std::cout << ends; std::cout << "\n";

  auto out = starts.tl().span(ends, TimeUnit::Days);
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
=================
     | ts        
-----------------
0    | 2024-01-31
1    | 2024-02-29
2    | 2024-01-01
-----------------
[3 cs x 1 feat]
=================
     | ts        
-----------------
0    | 2024-02-01
1    | 2025-02-28
2    | 2024-01-05
-----------------
[3 cs x 1 feat]
===========
     | ts  
-----------
0    | 1   
1    | 365 
2    | 4   
-----------
[3 cs x 1 feat]
```
<!-- /example -->

### Example 2

Calendar-month span: `Complete` vs `Boundary` mode.

<!-- example: table/reference/dataframe_timeline/span_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto start = DataFrame({{"ts", Shelf(pluss::make_timeline({"2024-01-31T00:00:00Z"}))}});
  auto end   = DataFrame({{"ts", Shelf(pluss::make_timeline({"2024-02-01T00:00:00Z"}))}});

  TimelineSpanOptions months;
  months.unit = TimeUnit::Months;
  months.mode = TimelineSpanMode::Complete;
  auto complete = start.tl().span(end, months);
  std::cout << complete; std::cout << "\n";

  months.mode = TimelineSpanMode::Boundary;
  auto boundary = start.tl().span(end, months);
  std::cout << boundary; std::cout << "\n";
  return 0;
}
```

Output

```text
===========
     | ts  
-----------
0    | 0   
-----------
[1 cs x 1 feat]
===========
     | ts  
-----------
0    | 1   
-----------
[1 cs x 1 feat]
```
<!-- /example -->

### Example 3

Use `signed_result = false` to get the magnitude when `other` precedes `*this`.

<!-- example: table/reference/dataframe_timeline/span_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto self  = DataFrame({{"ts", Shelf(pluss::make_timeline({"2024-02-01T00:00:00Z"}))}});
  auto other = DataFrame({{"ts", Shelf(pluss::make_timeline({"2024-01-01T00:00:00Z"}))}});
  std::cout << self; std::cout << "\n";
  std::cout << other; std::cout << "\n";

  auto signed_out = self.tl().span(other, TimeUnit::Days);
  std::cout << signed_out; std::cout << "\n";

  TimelineSpanOptions unsigned_opts;
  unsigned_opts.unit = TimeUnit::Days;
  unsigned_opts.signed_result = false;
  auto unsigned_out = self.tl().span(other, unsigned_opts);
  std::cout << unsigned_out; std::cout << "\n";
  return 0;
}
```

Output

```text
=================
     | ts        
-----------------
0    | 2024-02-01
-----------------
[1 cs x 1 feat]
=================
     | ts        
-----------------
0    | 2024-01-01
-----------------
[1 cs x 1 feat]
===========
     | ts  
-----------
0    | -31 
-----------
[1 cs x 1 feat]
===========
     | ts  
-----------
0    | 31  
-----------
[1 cs x 1 feat]
```
<!-- /example -->

### Example 4

Pass `other` as a bare `Shelf` or a raw `pluss::Timeline`, instead of wrapping it in a `DataFrame`.

<!-- example: table/reference/dataframe_timeline/span_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto self = DataFrame({{"ts", Shelf(pluss::make_timeline({"2024-01-01T00:00:00Z"}))}});

  auto via_shelf = self.tl().span(Shelf(pluss::make_timeline({"2024-02-01T00:00:00Z"})), TimeUnit::Days);
  std::cout << via_shelf; std::cout << "\n";

  auto via_timeline = self.tl().span(pluss::make_timeline({"2024-02-01T00:00:00Z"}), TimeUnit::Days);
  std::cout << via_timeline; std::cout << "\n";
  return 0;
}
```

Output

```text
===========
     | ts  
-----------
0    | 31  
-----------
[1 cs x 1 feat]
===========
     | ts  
-----------
0    | 31  
-----------
[1 cs x 1 feat]
```
<!-- /example -->

### Example 5

Count `BusinessDays` between two Mondays-through-Fridays, with and without a holiday in the range.

<!-- example: table/reference/dataframe_timeline/span_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto self  = DataFrame({{"ts", Shelf(pluss::make_timeline({"2024-01-01T00:00:00Z"}))}});
  auto other = DataFrame({{"ts", Shelf(pluss::make_timeline({"2024-01-12T00:00:00Z"}))}});
  std::cout << self; std::cout << "\n";
  std::cout << other; std::cout << "\n";

  TimelineSpanOptions plain;
  plain.unit = TimeUnit::BusinessDays;
  plain.calendar = BusinessCalendar::monfri();
  auto plain_out = self.tl().span(other, plain);
  std::cout << plain_out; std::cout << "\n";

  TimelineSpanOptions with_holiday;
  with_holiday.unit = TimeUnit::BusinessDays;
  with_holiday.calendar = BusinessCalendar::monfri();
  with_holiday.calendar.holidays.push_back(19731); // 2024-01-09, a Tuesday
  auto holiday_out = self.tl().span(other, with_holiday);
  std::cout << holiday_out; std::cout << "\n";
  return 0;
}
```

Output

```text
=================
     | ts        
-----------------
0    | 2024-01-01
-----------------
[1 cs x 1 feat]
=================
     | ts        
-----------------
0    | 2024-01-12
-----------------
[1 cs x 1 feat]
===========
     | ts  
-----------
0    | 9   
-----------
[1 cs x 1 feat]
===========
     | ts  
-----------
0    | 8   
-----------
[1 cs x 1 feat]
```
<!-- /example -->

### Example 6

Use `anchor = TimelineSpanAnchor::MonthEnd` so two month-end dates count as a completed month, even though their days-of-month don't match.

<!-- example: table/reference/dataframe_timeline/span_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto self  = DataFrame({{"ts", Shelf(pluss::make_timeline({"2024-01-31T00:00:00Z"}))}});
  auto other = DataFrame({{"ts", Shelf(pluss::make_timeline({"2024-02-29T00:00:00Z"}))}});
  std::cout << self; std::cout << "\n";
  std::cout << other; std::cout << "\n";

  TimelineSpanOptions day_of_month; // default anchor
  day_of_month.unit = TimeUnit::Months;
  auto strict_out = self.tl().span(other, day_of_month);
  std::cout << strict_out; std::cout << "\n";

  TimelineSpanOptions month_end;
  month_end.unit = TimeUnit::Months;
  month_end.anchor = TimelineSpanAnchor::MonthEnd;
  auto month_end_out = self.tl().span(other, month_end);
  std::cout << month_end_out; std::cout << "\n";
  return 0;
}
```

Output

```text
=================
     | ts        
-----------------
0    | 2024-01-31
-----------------
[1 cs x 1 feat]
=================
     | ts        
-----------------
0    | 2024-02-29
-----------------
[1 cs x 1 feat]
===========
     | ts  
-----------
0    | 0   
-----------
[1 cs x 1 feat]
===========
     | ts  
-----------
0    | 1   
-----------
[1 cs x 1 feat]
```
<!-- /example -->

### Example 7

Span a calendar unit (`Months`) between two timelines with mismatched timezones, to see the call throw.

<!-- example: table/reference/dataframe_timeline/span_7.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto self  = DataFrame({{"ts", Shelf(pluss::make_timeline({"2024-01-31T00:00:00Z"}))}});
  auto other = DataFrame({{"ts", Shelf(pluss::make_timeline({"2024-02-29T00:00:00Z"}))}})
                   .tl().tz("America/New_York");

  try {
    auto out = self.tl().span(other, TimeUnit::Months);
  } catch (const pluss::Error& e) {
    std::string msg(e.message());
    std::cout << msg.substr(0, msg.find('\n')) << "\n";
  }
  return 0;
}
```

Output

```text
Timeline::span: calendar/business spans require matching timezones; convert first
```
<!-- /example -->

### Example 8

An error: a frame without a value cannot be used.

<!-- example: table/reference/dataframe_timeline/span_8.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto starts = DataFrame(
      {{"ts", Shelf(pluss::make_timeline({
            "2024-01-31T00:00:00Z",
            "2024-02-29T00:00:00Z",
            "2024-01-01T00:00:00Z",
        }))}});
  auto ends = DataFrame(
      {{"ts", Shelf(pluss::make_timeline({
            "2024-02-01T00:00:00Z",
            "2025-02-28T00:00:00Z",
            "2024-01-05T00:00:00Z",
        }))}});
  DataFrame bad;
  try {
    auto out = bad.tl().span(ends, TimeUnit::Days);
  } catch (const pluss::Error& e) {
    std::cout << "span: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
span: DataFrame: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`DataFrameTimelineAccessor::epoch`](epoch.md): a fixed-unit distance from
  the Unix epoch to a single timeline, rather than between two timelines.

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

