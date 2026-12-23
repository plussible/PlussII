<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 01ffcfd303be -->

# DataFrameTimelineAccessor::epoch

[Back to DataFrameTimelineAccessor API Reference](../../dataframe_timeline_accessor_api_reference)

## Signature

```cpp
DataFrame DataFrameTimelineAccessor::epoch(TimeUnit unit = TimeUnit::Nanos) const
```

## What It Does

Replaces every selected `Timeline` feature with its Unix epoch
value in `unit`, as a numeric `Series` — same feature name, same row order.

- The default unit is `Nanos`, not `Seconds` — calling `epoch()` with no
  argument on the same data above would return `[0, 1704067210000000000]`
  instead.
- Only fixed-duration units are accepted (`Nanos`/`Micros`/`Millis`/`Seconds`/
  `Days`); passing `Weeks`, `Months`, `Years`, or `BusinessDays` throws, since
  those units only make sense as a calendar-relative distance between two
  timestamps — see [`span()`](span.md) for that.
- `DataFrame::tl()` requires **every** feature on the calling frame to already
  be `Timeline`-kind — narrow with
  [`features()`](../dataframe/features.md) first if needed.
- A `NaT` row (or one already null on the underlying `Shelf`) displays as
  `"NULL"`, not a sentinel epoch value.

## Parameters

**unit** (`TimeUnit`, default `TimeUnit::Nanos`)

One of the fixed-duration units: `Nanos`, `Micros`, `Millis`, `Seconds`, or
`Days`. Passing a span-only unit (`Weeks`, `Months`, `Years`,
`BusinessDays` — the calendar-relative units meant for
[`span()`](span.md), not a fixed epoch count) throws.

## Returns

`DataFrame`
    A new frame with each selected time feature replaced by an `Int64` Series
    of epoch counts in `unit`.

## Errors

Raises `pluss::Error` when the frame was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Extract the epoch second from every row of a `Timeline` feature.

<!-- example: table/reference/dataframe_timeline/epoch_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto events = DataFrame(
      {{"ts", Shelf(pluss::make_timeline({
            "1970-01-01T00:00:00Z",
            "2024-01-01T00:00:10Z",
        }))}});
  std::cout << events; std::cout << "\n";

  auto out = events.tl().epoch(TimeUnit::Seconds);
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
==========================
     | ts                 
--------------------------
0    | 1970-01-01 00:00:00
1    | 2024-01-01 00:00:10
--------------------------
[2 cs x 1 feat]
=================
     | ts        
-----------------
0    | 0         
1    | 1704067210
-----------------
[2 cs x 1 feat]
```
<!-- /example -->

### Example 2

Call `epoch()` with no argument to confirm the default unit is `Nanos`, not `Seconds`.

<!-- example: table/reference/dataframe_timeline/epoch_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto events = DataFrame(
      {{"ts", Shelf(pluss::make_timeline({
            "1970-01-01T00:00:00Z",
            "2024-01-01T00:00:10Z",
        }))}});

  auto out = events.tl().epoch();
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
==========================
     | ts                 
--------------------------
0    | 0                  
1    | 1704067210000000000
--------------------------
[2 cs x 1 feat]
```
<!-- /example -->

### Example 3

Use `Millis` on a row with a sub-second component to see the fractional part truncate rather than round.

<!-- example: table/reference/dataframe_timeline/epoch_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto events = DataFrame(
      {{"ts", Shelf(pluss::make_timeline({
            "1970-01-01T00:00:00.000000000Z",
            "2024-01-01T00:00:10.123456789Z",
        }))}});
  std::cout << events; std::cout << "\n";

  auto out = events.tl().epoch(TimeUnit::Millis);
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
=============================
     | ts                    
-----------------------------
0    | 1970-01-01 00:00:00.0~
1    | 2024-01-01 00:00:10.1~
-----------------------------
[2 cs x 1 feat]
====================
     | ts           
--------------------
0    | 0            
1    | 1704067210123
--------------------
[2 cs x 1 feat]
```
<!-- /example -->

### Example 4

Use `Days` to see a mid-day timestamp collapse to its whole-day count.

<!-- example: table/reference/dataframe_timeline/epoch_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto events = DataFrame(
      {{"ts", Shelf(pluss::make_timeline({
            "1970-01-01T00:00:00Z",
            "2024-01-01T12:00:00Z",
        }))}});
  std::cout << events; std::cout << "\n";

  auto out = events.tl().epoch(TimeUnit::Days);
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
==========================
     | ts                 
--------------------------
0    | 1970-01-01 00:00:00
1    | 2024-01-01 12:00:00
--------------------------
[2 cs x 1 feat]
============
     | ts   
------------
0    | 0    
1    | 19723
------------
[2 cs x 1 feat]
```
<!-- /example -->

### Example 5

Pass a span-only unit to see the call throw instead of returning a result.

<!-- example: table/reference/dataframe_timeline/epoch_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto events = DataFrame(
      {{"ts", Shelf(pluss::make_timeline({"2024-01-01T00:00:00Z"}))}});

  try {
    auto out = events.tl().epoch(TimeUnit::Months);
  } catch (const pluss::Error& e) {
    std::string msg(e.message());
    std::cout << msg.substr(0, msg.find('\n')) << "\n";
  }
  return 0;
}
```

Output

```text
Shelf::tl().epoch: unit is span-only; use Shelf::tl().span
```
<!-- /example -->

### Example 6

An error: a frame without a value cannot be used.

<!-- example: table/reference/dataframe_timeline/epoch_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto events = DataFrame(
      {{"ts", Shelf(pluss::make_timeline({
            "1970-01-01T00:00:00Z",
            "2024-01-01T00:00:10Z",
        }))}});
  DataFrame bad;
  try {
    auto out = bad.tl().epoch(TimeUnit::Seconds);
  } catch (const pluss::Error& e) {
    std::cout << "epoch: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
epoch: DataFrame: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`DataFrameTimelineAccessor::span`](span.md): elapsed distance *between* two
  timelines, including calendar-relative units `epoch()` doesn't support.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="day.html">
    <span class="label">Previous</span>
    <span class="title">day</span>
  </a>
  <a class="next-link" href="floor.html">
    <span class="label">Next</span>
    <span class="title">floor</span>
  </a>
</div>

