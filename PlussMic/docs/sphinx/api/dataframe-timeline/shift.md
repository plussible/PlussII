<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 66362b45516d -->

# DataFrameTimelineAccessor::shift

[Back to DataFrameTimelineAccessor API Reference](../../dataframe_timeline_accessor_api_reference)

## Signature

```cpp
DataFrame DataFrameTimelineAccessor::shift(std::int64_t periods, std::string_view freq) const
```

## What It Does

Replaces every selected `Timeline` feature with each row shifted
forward (or backward, if `periods` is negative) by `periods * freq` — same
feature name, still `Timeline`-kind, same row order.
Month/year shifts are calendar-aware: a day-of-month that doesn't exist in
the target month is clamped down to that month's last valid day (never
rolls over into the next month).

- `freq` accepts calendar units (`years`/`months`) and fixed units
  (`days`/`hours`/`minutes`/`seconds`) — there's no `"week"` frequency.
- Calendar-unit shifts (`years`/`months`) clamp the day-of-month rather than
  overflowing into a later month; fixed-unit shifts (`days` and finer) are
  exact elapsed-time arithmetic with no clamping concern.
- `freq` cannot be empty, and an unrecognized string throws
  (`"Timeline::shift: unsupported frequency"`).
- `DataFrame::tl()` requires **every** feature on the calling frame to already
  be `Timeline`-kind — narrow with
  [`features()`](../dataframe/features.md) first if needed.
- A `NaT` row stays `NaT` regardless of `periods`/`freq`.

## Parameters

**periods** (`std::int64_t`)

How many `freq` units to shift by. Positive moves forward in time, negative
moves backward.

**freq** (`std::string_view`)

One of `"y"`/`"yr"`/`"year"`/`"years"`/`"annual"`,
`"mo"`/`"mth"`/`"month"`/`"months"`, `"d"`/`"day"`/`"days"`,
`"h"`/`"hr"`/`"hour"`/`"hours"`, `"t"`/`"min"`/`"minute"`/`"minutes"`, or
`"s"`/`"sec"`/`"second"`/`"seconds"` (case-insensitive). Cannot be empty.

## Returns

`DataFrame`
    A new frame with each selected time feature shifted by `periods * freq`.

## Errors

Raises `pluss::Error` when the frame was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Shift forward one calendar month, showing day-of-month clamping.

<!-- example: table/reference/dataframe_timeline/shift_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto events = DataFrame(
      {{"ts", Shelf(pluss::make_timeline({
            "2024-01-31T09:00:00Z",
            "2024-02-29T09:00:00Z",
        }))}});
  std::cout << events; std::cout << "\n";

  auto out = events.tl().shift(1, "months");
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
==========================
     | ts                 
--------------------------
0    | 2024-01-31 09:00:00
1    | 2024-02-29 09:00:00
--------------------------
[2 cs x 1 feat]
==========================
     | ts                 
--------------------------
0    | 2024-02-29 09:00:00
1    | 2024-03-29 09:00:00
--------------------------
[2 cs x 1 feat]
```
<!-- /example -->

### Example 2

Shift forward one calendar **year** across a leap boundary, to see the same day-of-month clamp apply at year granularity.

<!-- example: table/reference/dataframe_timeline/shift_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto events = DataFrame(
      {{"ts", Shelf(pluss::make_timeline({"2024-02-29T09:00:00Z"}))}});
  std::cout << events; std::cout << "\n";

  auto out = events.tl().shift(1, "years");
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
==========================
     | ts                 
--------------------------
0    | 2024-02-29 09:00:00
--------------------------
[1 cs x 1 feat]
==========================
     | ts                 
--------------------------
0    | 2025-02-28 09:00:00
--------------------------
[1 cs x 1 feat]
```
<!-- /example -->

### Example 3

Shift forward by `"days"`, which is exact elapsed-time arithmetic with no clamping — contrast with the calendar-aware `months`/`years` above.

<!-- example: table/reference/dataframe_timeline/shift_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto events = DataFrame(
      {{"ts", Shelf(pluss::make_timeline({"2024-01-30T09:00:00Z"}))}});
  std::cout << events; std::cout << "\n";

  auto out = events.tl().shift(3, "days");
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
==========================
     | ts                 
--------------------------
0    | 2024-01-30 09:00:00
--------------------------
[1 cs x 1 feat]
==========================
     | ts                 
--------------------------
0    | 2024-02-02 09:00:00
--------------------------
[1 cs x 1 feat]
```
<!-- /example -->

### Example 4

Shift by `"hours"` in both directions to see `periods` go negative.

<!-- example: table/reference/dataframe_timeline/shift_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto forward_base = DataFrame(
      {{"ts", Shelf(pluss::make_timeline({"2024-01-01T23:00:00Z"}))}});
  auto backward_base = DataFrame(
      {{"ts", Shelf(pluss::make_timeline({"2024-01-02T01:00:00Z"}))}});

  auto forward_out = forward_base.tl().shift(3, "hours");
  std::cout << forward_out; std::cout << "\n";

  auto backward_out = backward_base.tl().shift(-3, "hours");
  std::cout << backward_out; std::cout << "\n";
  return 0;
}
```

Output

```text
==========================
     | ts                 
--------------------------
0    | 2024-01-02 02:00:00
--------------------------
[1 cs x 1 feat]
==========================
     | ts                 
--------------------------
0    | 2024-01-01 22:00:00
--------------------------
[1 cs x 1 feat]
```
<!-- /example -->

### Example 5

Shift backward by `"minutes"`, crossing both an hour and a day boundary in one call.

<!-- example: table/reference/dataframe_timeline/shift_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto events = DataFrame(
      {{"ts", Shelf(pluss::make_timeline({"2024-01-02T00:20:00Z"}))}});
  std::cout << events; std::cout << "\n";

  auto out = events.tl().shift(-90, "minutes");
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
==========================
     | ts                 
--------------------------
0    | 2024-01-02 00:20:00
--------------------------
[1 cs x 1 feat]
==========================
     | ts                 
--------------------------
0    | 2024-01-01 22:50:00
--------------------------
[1 cs x 1 feat]
```
<!-- /example -->

### Example 6

Pass an unrecognized frequency string to see the call throw.

<!-- example: table/reference/dataframe_timeline/shift_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto events = DataFrame(
      {{"ts", Shelf(pluss::make_timeline({"2024-01-01T00:00:00Z"}))}});

  try {
    auto out = events.tl().shift(1, "week");
  } catch (const pluss::Error& e) {
    std::string msg(e.message());
    std::cout << msg.substr(0, msg.find('\n')) << "\n";
  }
  return 0;
}
```

Output

```text
Timeline::shift: unsupported frequency
```
<!-- /example -->

### Example 7

An error: a frame without a value cannot be used.

<!-- example: table/reference/dataframe_timeline/shift_7.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto events = DataFrame(
      {{"ts", Shelf(pluss::make_timeline({
            "2024-01-31T09:00:00Z",
            "2024-02-29T09:00:00Z",
        }))}});
  DataFrame bad;
  try {
    auto out = bad.tl().shift(1, "months");
  } catch (const pluss::Error& e) {
    std::cout << "shift: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
shift: DataFrame: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`DataFrameTimelineAccessor::period`](period.md): truncate to the *start*
  of a calendar period instead of shifting by a fixed number of them.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="second.html">
    <span class="label">Previous</span>
    <span class="title">second</span>
  </a>
  <a class="next-link" href="span.html">
    <span class="label">Next</span>
    <span class="title">span</span>
  </a>
</div>

