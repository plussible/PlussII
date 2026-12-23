<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 4861aec49479 -->

# DataFrameTimelineAccessor::minute

[Back to DataFrameTimelineAccessor API Reference](../../dataframe_timeline_accessor_api_reference)

## Signature

```cpp
DataFrame DataFrameTimelineAccessor::minute() const
```

## What It Does

Replaces every selected `Timeline` feature with its minute-of-hour
(`0`-`59`), as a numeric `Series` — same feature name, same row order.

- `DataFrame::tl()` requires **every** feature on the calling frame to already
  be `Timeline`-kind — narrow with
  [`features()`](../dataframe/features.md) first if needed.
- A `NaT` row (or one already null on the underlying `Shelf`) displays as
  `"NULL"`.
- Reads the local minute relative to the `Timeline`'s current timezone.

## Parameters

`None`

## Returns

`DataFrame`
    A new frame with each selected time feature replaced by its `Int64`
    minute-of-hour.

## Errors

Raises `pluss::Error` when the frame was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Extract the minute from every row of a `Timeline` feature.

<!-- example: table/reference/dataframe_timeline/minute_1.cpp -->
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

  auto out = events.tl().minute();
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
0    | 15  
1    | 45  
2    | 0   
3    | 0   
-----------
[4 cs x 1 feat]
```
<!-- /example -->

### Example 2

An error: a frame without a value cannot be used.

<!-- example: table/reference/dataframe_timeline/minute_2.cpp -->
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
    auto out = bad.tl().minute();
  } catch (const pluss::Error& e) {
    std::cout << "minute: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
minute: DataFrame: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

### Example 3

The same call on the entries in the opposite order.

<!-- example: table/reference/dataframe_timeline/minute_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto events = DataFrame(
      {{"ts", Shelf(pluss::make_timeline({"2023-03-01T00:00:00Z", "2024-07-06T14:00:00Z", "2024-02-29T23:45:00Z", "2024-01-31T09:15:30Z"}))}});
  std::cout << events; std::cout << "\n";

  auto out = events.tl().minute();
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
0    | 0   
1    | 0   
2    | 45  
3    | 15  
-----------
[4 cs x 1 feat]
```
<!-- /example -->

## See Also

- [`DataFrameTimelineAccessor::hour`](hour.md),
  [`DataFrameTimelineAccessor::second`](second.md): the neighboring clock-time
  components.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="localize.html">
    <span class="label">Previous</span>
    <span class="title">localize</span>
  </a>
  <a class="next-link" href="month.html">
    <span class="label">Next</span>
    <span class="title">month</span>
  </a>
</div>

