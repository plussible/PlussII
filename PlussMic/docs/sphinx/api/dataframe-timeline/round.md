<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: fa83d9970a16 -->

# DataFrameTimelineAccessor::round

[Back to DataFrameTimelineAccessor API Reference](../../dataframe_timeline_accessor_api_reference)

## Signature

```cpp
DataFrame DataFrameTimelineAccessor::round(std::string_view unit) const
```

## What It Does

Replaces every selected `Timeline` feature with each row rounded
to the *nearest* `unit` boundary, in local wall time — same feature name,
still `Timeline`-kind, same row order.

- Rounding happens in **local wall time** (per the `Timeline`'s current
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
    A new frame with each selected time feature rounded to the nearest
    `unit`.

## Errors

Raises `pluss::Error` when the frame was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Round every row of a `Timeline` feature to the nearest hour.

<!-- example: table/reference/dataframe_timeline/round_1.cpp -->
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

  auto out = events.tl().round("H");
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
1    | 2024-06-01 14:00:00
--------------------------
[2 cs x 1 feat]
```
<!-- /example -->

### Example 2

Round to the nearest second with `"S"`.

<!-- example: table/reference/dataframe_timeline/round_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto events = DataFrame(
      {{"ts", Shelf(pluss::make_timeline({
            "2024-06-01T14:05:00.300000000Z",
            "2024-06-01T14:05:00.700000000Z",
        }))}});
  std::cout << events; std::cout << "\n";

  auto out = events.tl().round("S");
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
=============================
     | ts                    
-----------------------------
0    | 2024-06-01 14:05:00.3~
1    | 2024-06-01 14:05:00.7~
-----------------------------
[2 cs x 1 feat]
==========================
     | ts                 
--------------------------
0    | 2024-06-01 14:05:00
1    | 2024-06-01 14:05:01
--------------------------
[2 cs x 1 feat]
```
<!-- /example -->

### Example 3

Round to the nearest minute with `"min"`.

<!-- example: table/reference/dataframe_timeline/round_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto events = DataFrame(
      {{"ts", Shelf(pluss::make_timeline({
            "2024-06-01T14:05:29Z",
            "2024-06-01T14:05:31Z",
        }))}});
  std::cout << events; std::cout << "\n";

  auto out = events.tl().round("min");
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
==========================
     | ts                 
--------------------------
0    | 2024-06-01 14:05:29
1    | 2024-06-01 14:05:31
--------------------------
[2 cs x 1 feat]
==========================
     | ts                 
--------------------------
0    | 2024-06-01 14:05:00
1    | 2024-06-01 14:06:00
--------------------------
[2 cs x 1 feat]
```
<!-- /example -->

### Example 4

Round to the nearest day with `"D"`, using rows just before and just after local noon.

<!-- example: table/reference/dataframe_timeline/round_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto events = DataFrame(
      {{"ts", Shelf(pluss::make_timeline({
            "2024-06-01T11:59:00Z",
            "2024-06-01T12:01:00Z",
        }))}});
  std::cout << events; std::cout << "\n";

  auto out = events.tl().round("D");
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
==========================
     | ts                 
--------------------------
0    | 2024-06-01 11:59:00
1    | 2024-06-01 12:01:00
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

Round a row that sits *exactly* halfway between two hour boundaries, to confirm the tie-break direction.

<!-- example: table/reference/dataframe_timeline/round_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto events = DataFrame(
      {{"ts", Shelf(pluss::make_timeline({"2024-06-01T09:30:00Z"}))}});
  std::cout << events; std::cout << "\n";

  auto out = events.tl().round("H");
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
==========================
     | ts                 
--------------------------
0    | 2024-06-01 09:30:00
--------------------------
[1 cs x 1 feat]
==========================
     | ts                 
--------------------------
0    | 2024-06-01 10:00:00
--------------------------
[1 cs x 1 feat]
```
<!-- /example -->

### Example 6

An error: a frame without a value cannot be used.

<!-- example: table/reference/dataframe_timeline/round_6.cpp -->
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
    auto out = bad.tl().round("H");
  } catch (const pluss::Error& e) {
    std::cout << "round: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
round: DataFrame: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`DataFrameTimelineAccessor::floor`](floor.md),
  [`DataFrameTimelineAccessor::ceil`](ceil.md): always down, or always up,
  instead of nearest.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="quarter.html">
    <span class="label">Previous</span>
    <span class="title">quarter</span>
  </a>
  <a class="next-link" href="second.html">
    <span class="label">Next</span>
    <span class="title">second</span>
  </a>
</div>

