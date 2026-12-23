<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 643d79d3e0fb -->

# DataFrameTimelineAccessor::yearday

[Back to DataFrameTimelineAccessor API Reference](../../dataframe_timeline_accessor_api_reference)

## Signature

```cpp
DataFrame DataFrameTimelineAccessor::yearday() const
```

## What It Does

Replaces every selected `Timeline` feature with its 1-based
day-of-year (`1`-`366`), as a numeric `Series` — same feature name, same row
order.

- 1-based: January 1st is day `1`, never `0`.
- `DataFrame::tl()` requires **every** feature on the calling frame to already
  be `Timeline`-kind — narrow with
  [`features()`](../dataframe/features.md) first if needed.
- A `NaT` row (or one already null on the underlying `Shelf`) displays as
  `"NULL"`.

## Parameters

`None`

## Returns

`DataFrame`
    A new frame with each selected time feature replaced by its `Int64`
    day-of-year.

## Errors

Raises `pluss::Error` when the frame was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Extract the day-of-year from every row of a `Timeline` feature.

<!-- example: table/reference/dataframe_timeline/yearday_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto events = DataFrame(
      {{"ts", Shelf(pluss::make_timeline({
            "2024-01-31T09:15:30Z",
            "2024-02-29T23:45:00Z",
            "2024-07-06T14:00:00Z",
            "2023-03-01T00:00:00Z",
        }))}});
  std::cout << events; std::cout << "\n";

  auto out = events.tl().yearday();
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
==========================
     | ts                 
--------------------------
0    | 2024-01-31 09:15:30
1    | 2024-02-29 23:45:00
2    | 2024-07-06 14:00:00
3    | 2023-03-01 00:00:00
--------------------------
[4 cs x 1 feat]
===========
     | ts  
-----------
0    | 31  
1    | 60  
2    | 188 
3    | 60  
-----------
[4 cs x 1 feat]
```
<!-- /example -->

### Example 2

An error: a frame without a value cannot be used.

<!-- example: table/reference/dataframe_timeline/yearday_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto events = DataFrame(
      {{"ts", Shelf(pluss::make_timeline({
            "2024-01-31T09:15:30Z",
            "2024-02-29T23:45:00Z",
            "2024-07-06T14:00:00Z",
            "2023-03-01T00:00:00Z",
        }))}});
  DataFrame bad;
  try {
    auto out = bad.tl().yearday();
  } catch (const pluss::Error& e) {
    std::cout << "yearday: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
yearday: DataFrame: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

### Example 3

The same call on the entries in the opposite order.

<!-- example: table/reference/dataframe_timeline/yearday_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto events = DataFrame(
      {{"ts", Shelf(pluss::make_timeline({"2023-03-01T00:00:00Z", "2024-07-06T14:00:00Z", "2024-02-29T23:45:00Z", "2024-01-31T09:15:30Z"}))}});
  std::cout << events; std::cout << "\n";

  auto out = events.tl().yearday();
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
==========================
     | ts                 
--------------------------
0    | 2023-03-01 00:00:00
1    | 2024-07-06 14:00:00
2    | 2024-02-29 23:45:00
3    | 2024-01-31 09:15:30
--------------------------
[4 cs x 1 feat]
===========
     | ts  
-----------
0    | 60  
1    | 188 
2    | 60  
3    | 31  
-----------
[4 cs x 1 feat]
```
<!-- /example -->

## See Also

- [`DataFrameTimelineAccessor::leap`](leap.md): whether the row's year is a
  leap year, which is exactly what shifts `yearday()` by one day after
  February.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="year.html">
    <span class="label">Previous</span>
    <span class="title">year</span>
  </a>
</div>

