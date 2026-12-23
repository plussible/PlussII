<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: b5be79e9d030 -->

# DataFrameTimelineAccessor::floor

[Back to DataFrameTimelineAccessor API Reference](../../dataframe_timeline_accessor_api_reference)

## Signature

```cpp
DataFrame DataFrameTimelineAccessor::floor(std::string_view unit) const
```

## What It Does

Replaces every selected `Timeline` feature with each row rounded
*down* to the nearest `unit` boundary, in local wall time — same feature
name, still `Timeline`-kind, same row order.

- Flooring happens in **local wall time** (per the `Timeline`'s current
  timezone), then maps back — so `floor("D")` aligns to local midnight, not
  necessarily UTC midnight, if the timezone isn't `"UTC"`.
- `unit` cannot be empty, and only accepts the fixed clock units listed above
  — there's no `"W"` (week) or calendar-month unit here; see
  [`period()`](period.md) for month/year truncation instead.
- `DataFrame::tl()` requires **every** feature on the calling frame to already
  be `Timeline`-kind — narrow with
  [`features()`](../dataframe/features.md) first if needed.
- A `NaT` row stays `NaT` (displays as `"NULL"`) regardless of `unit`.

## Parameters

**unit** (`std::string_view`)

One of `"S"`/`"s"`/`"sec"`/`"second"` (second), `"min"`/`"m"`/`"minute"`
(minute), `"H"`/`"h"`/`"hour"` (hour), or `"D"`/`"d"`/`"day"` (day). Cannot be
empty. Sub-day units coarser than these (weeks, months) aren't supported.

## Returns

`DataFrame`
    A new frame with each selected time feature floored to `unit`.

## Errors

Raises `pluss::Error` when the frame was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Floor every row of a `Timeline` feature to the nearest hour.

<!-- example: table/reference/dataframe_timeline/floor_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto events = DataFrame(
      {{"ts", Shelf(pluss::make_timeline({
            "2024-06-01T09:47:12Z",
            "2024-06-01T14:05:00Z",
        }))}});
  std::cout << events; std::cout << "\n";

  auto out = events.tl().floor("H");
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
==========================
     | ts                 
--------------------------
0    | 2024-06-01 09:47:12
1    | 2024-06-01 14:05:00
--------------------------
[2 cs x 1 feat]
==========================
     | ts                 
--------------------------
0    | 2024-06-01 09:00:00
1    | 2024-06-01 14:00:00
--------------------------
[2 cs x 1 feat]
```
<!-- /example -->

### Example 2

Floor a sub-second timestamp to the nearest whole second with `"S"`.

<!-- example: table/reference/dataframe_timeline/floor_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto events = DataFrame(
      {{"ts", Shelf(pluss::make_timeline({"2024-06-01T14:05:00.750000000Z"}))}});
  std::cout << events; std::cout << "\n";

  auto out = events.tl().floor("S");
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
=============================
     | ts                    
-----------------------------
0    | 2024-06-01 14:05:00.7~
-----------------------------
[1 cs x 1 feat]
==========================
     | ts                 
--------------------------
0    | 2024-06-01 14:05:00
--------------------------
[1 cs x 1 feat]
```
<!-- /example -->

### Example 3

Floor to the nearest minute with `"min"`.

<!-- example: table/reference/dataframe_timeline/floor_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto events = DataFrame(
      {{"ts", Shelf(pluss::make_timeline({"2024-06-01T14:05:47Z"}))}});
  std::cout << events; std::cout << "\n";

  auto out = events.tl().floor("min");
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
==========================
     | ts                 
--------------------------
0    | 2024-06-01 14:05:47
--------------------------
[1 cs x 1 feat]
==========================
     | ts                 
--------------------------
0    | 2024-06-01 14:05:00
--------------------------
[1 cs x 1 feat]
```
<!-- /example -->

### Example 4

Floor to the nearest day with `"D"`, collapsing both rows to bare dates.

<!-- example: table/reference/dataframe_timeline/floor_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto events = DataFrame(
      {{"ts", Shelf(pluss::make_timeline({
            "2024-06-01T14:05:00Z",
            "2024-06-02T23:59:59Z",
        }))}});
  std::cout << events; std::cout << "\n";

  auto out = events.tl().floor("D");
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
==========================
     | ts                 
--------------------------
0    | 2024-06-01 14:05:00
1    | 2024-06-02 23:59:59
--------------------------
[2 cs x 1 feat]
=================
     | ts        
-----------------
0    | 2024-06-01
1    | 2024-06-02
-----------------
[2 cs x 1 feat]
```
<!-- /example -->

### Example 5

Floor to the nearest day *after* relabeling the display timezone, to see that `"D"` aligns to **local** midnight, not UTC midnight.

<!-- example: table/reference/dataframe_timeline/floor_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto events = DataFrame(
      {{"ts", Shelf(pluss::make_timeline({"2024-01-15T03:00:00Z"}))}});

  auto local = events.tl().tz("America/New_York");
  std::cout << local; std::cout << "\n";

  auto out = local.tl().floor("D");
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
==========================
     | ts                 
--------------------------
0    | 2024-01-14 22:00:00
--------------------------
[1 cs x 1 feat]
=================
     | ts        
-----------------
0    | 2024-01-14
-----------------
[1 cs x 1 feat]
```
<!-- /example -->

### Example 6

Pass an unsupported unit to see the call throw.

<!-- example: table/reference/dataframe_timeline/floor_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto events = DataFrame(
      {{"ts", Shelf(pluss::make_timeline({"2024-06-01T14:05:00Z"}))}});

  try {
    auto out = events.tl().floor("week");
  } catch (const pluss::Error& e) {
    std::string msg(e.message());
    std::cout << msg.substr(0, msg.find('\n')) << "\n";
  }
  return 0;
}
```

Output

```text
Timeline: unsupported unit (expected S/min/H/D)
```
<!-- /example -->

### Example 7

An error: a frame without a value cannot be used.

<!-- example: table/reference/dataframe_timeline/floor_7.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto events = DataFrame(
      {{"ts", Shelf(pluss::make_timeline({
            "2024-06-01T09:47:12Z",
            "2024-06-01T14:05:00Z",
        }))}});
  DataFrame bad;
  try {
    auto out = bad.tl().floor("H");
  } catch (const pluss::Error& e) {
    std::cout << "floor: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
floor: DataFrame: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`DataFrameTimelineAccessor::ceil`](ceil.md),
  [`DataFrameTimelineAccessor::round`](round.md): round up, or to the nearest
  boundary, instead of always down.
- [`DataFrameTimelineAccessor::date`](date.md): shorthand for
  `floor("D")`.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="epoch.html">
    <span class="label">Previous</span>
    <span class="title">epoch</span>
  </a>
  <a class="next-link" href="fmt.html">
    <span class="label">Next</span>
    <span class="title">fmt</span>
  </a>
</div>

