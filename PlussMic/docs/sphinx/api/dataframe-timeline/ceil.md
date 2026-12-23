<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: bb53a235e6ba -->

# DataFrameTimelineAccessor::ceil

[Back to DataFrameTimelineAccessor API Reference](../../dataframe_timeline_accessor_api_reference)

## Signature

```cpp
DataFrame DataFrameTimelineAccessor::ceil(std::string_view unit) const
```

## What It Does

Replaces every selected `Timeline` feature with each row rounded
*up* to the nearest `unit` boundary, in local wall time — same feature name,
still `Timeline`-kind, same row order.

- A row that already sits exactly on a `unit` boundary is left unchanged (not
  advanced to the *next* boundary).
- Ceiling happens in **local wall time** (per the `Timeline`'s current
  timezone), then maps back.
- `unit` cannot be empty, and only accepts the fixed clock units listed above.
- `DataFrame::tl()` requires **every** feature on the calling frame to already
  be `Timeline`-kind — narrow with
  [`features()`](../dataframe/features.md) first if needed.
- A `NaT` row stays `NaT` (displays as `"NULL"`) regardless of `unit`.

## Parameters

**unit** (`std::string_view`)

One of `"S"`/`"s"`/`"sec"`/`"second"` (second), `"min"`/`"m"`/`"minute"`
(minute), `"H"`/`"h"`/`"hour"` (hour), or `"D"`/`"d"`/`"day"` (day). Cannot be
empty.

## Returns

`DataFrame`
    A new frame with each selected time feature ceiled to `unit`.

## Errors

Raises `pluss::Error` when the frame was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Ceil every row of a `Timeline` feature to the nearest hour.

<!-- example: table/reference/dataframe_timeline/ceil_1.cpp -->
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

  auto out = events.tl().ceil("H");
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
0    | 2024-06-01 10:00:00
1    | 2024-06-01 15:00:00
--------------------------
[2 cs x 1 feat]
```
<!-- /example -->

### Example 2

Ceil to the nearest second with `"S"`, including one row that's already exactly on a second boundary.

<!-- example: table/reference/dataframe_timeline/ceil_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto events = DataFrame(
      {{"ts", Shelf(pluss::make_timeline({
            "2024-06-01T14:05:00.250000000Z",
            "2024-06-01T14:05:01.000000000Z",
        }))}});
  std::cout << events; std::cout << "\n";

  auto out = events.tl().ceil("S");
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
=============================
     | ts                    
-----------------------------
0    | 2024-06-01 14:05:00.2~
1    | 2024-06-01 14:05:01.0~
-----------------------------
[2 cs x 1 feat]
==========================
     | ts                 
--------------------------
0    | 2024-06-01 14:05:01
1    | 2024-06-01 14:05:01
--------------------------
[2 cs x 1 feat]
```
<!-- /example -->

### Example 3

Ceil to the nearest minute with `"min"`.

<!-- example: table/reference/dataframe_timeline/ceil_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto events = DataFrame(
      {{"ts", Shelf(pluss::make_timeline({"2024-06-01T14:05:47Z"}))}});
  std::cout << events; std::cout << "\n";

  auto out = events.tl().ceil("min");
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
0    | 2024-06-01 14:06:00
--------------------------
[1 cs x 1 feat]
```
<!-- /example -->

### Example 4

Ceil to the nearest day with `"D"`, again mixing a mid-day row with one already on the boundary.

<!-- example: table/reference/dataframe_timeline/ceil_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto events = DataFrame(
      {{"ts", Shelf(pluss::make_timeline({
            "2024-06-01T14:05:00Z",
            "2024-06-03T00:00:00Z",
        }))}});
  std::cout << events; std::cout << "\n";

  auto out = events.tl().ceil("D");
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
1    | 2024-06-03 00:00:00
--------------------------
[2 cs x 1 feat]
=================
     | ts        
-----------------
0    | 2024-06-02
1    | 2024-06-03
-----------------
[2 cs x 1 feat]
```
<!-- /example -->

### Example 5

An error: a frame without a value cannot be used.

<!-- example: table/reference/dataframe_timeline/ceil_5.cpp -->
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
    auto out = bad.tl().ceil("H");
  } catch (const pluss::Error& e) {
    std::cout << "ceil: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
ceil: DataFrame: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`DataFrameTimelineAccessor::floor`](floor.md),
  [`DataFrameTimelineAccessor::round`](round.md): round down, or to the
  nearest boundary, instead of always up.

<div class="pluss-inline-prev-next">
  <a class="next-link" href="date.html">
    <span class="label">Next</span>
    <span class="title">date</span>
  </a>
</div>

