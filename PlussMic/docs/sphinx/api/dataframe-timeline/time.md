<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: ac856538f117 -->

# DataFrameTimelineAccessor::time

[Back to DataFrameTimelineAccessor API Reference](../../dataframe_timeline_accessor_api_reference)

## Signature

```cpp
DataFrame DataFrameTimelineAccessor::time() const
```

## What It Does

Replaces every selected `Timeline` feature with just its
time-of-day portion — the date is reset to the Unix epoch day
(`1970-01-01`), and the clock time is kept, in local wall time — same
feature name, still `Timeline`-kind, same row order.

- The result is still a `Timeline` (not a plain string or
  numeric type) with a fixed date component — it's meant for comparing or
  grouping by time-of-day, not as a display format. Use
  [`fmt("%H:%M:%S")`](fmt.md) if you want a bare text time.
- Operates in **local wall time**, per the `Timeline`'s current timezone.
- `DataFrame::tl()` requires **every** feature on the calling frame to already
  be `Timeline`-kind — narrow with
  [`features()`](../dataframe/features.md) first if needed.
- A `NaT` row stays `NaT` (displays as `"NULL"`).

## Parameters

`None`

## Returns

`DataFrame`
    A new frame with each selected time feature's date portion reset to
    `1970-01-01`, keeping only the time-of-day.

## Errors

Raises `pluss::Error` when the frame was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Keep only the time-of-day from every row of a `Timeline` feature.

<!-- example: table/reference/dataframe_timeline/time_1.cpp -->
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

  auto out = events.tl().time();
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
==========================
     | ts                 
--------------------------
0    | 1970-01-01 09:15:30
1    | 1970-01-01 23:45:00
2    | 1970-01-01 14:00:00
3    | 1970-01-01 00:00:00
--------------------------
[4 cs x 1 feat]
```
<!-- /example -->

### Example 2

An error: a frame without a value cannot be used.

<!-- example: table/reference/dataframe_timeline/time_2.cpp -->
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
    auto out = bad.tl().time();
  } catch (const pluss::Error& e) {
    std::cout << "time: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
time: DataFrame: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

### Example 3

The same call on the entries in the opposite order.

<!-- example: table/reference/dataframe_timeline/time_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto events = DataFrame(
      {{"ts", Shelf(pluss::make_timeline({"2023-03-01T00:00:00Z", "2024-07-06T14:00:00Z", "2024-02-29T23:45:00Z", "2024-01-31T09:15:30Z"}))}});
  std::cout << events; std::cout << "\n";

  auto out = events.tl().time();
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
==========================
     | ts                 
--------------------------
0    | 1970-01-01 00:00:00
1    | 1970-01-01 14:00:00
2    | 1970-01-01 23:45:00
3    | 1970-01-01 09:15:30
--------------------------
[4 cs x 1 feat]
```
<!-- /example -->

## See Also

- [`DataFrameTimelineAccessor::date`](date.md): the mirror-image operation,
  keeping the date and zeroing the time-of-day.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="span.html">
    <span class="label">Previous</span>
    <span class="title">span</span>
  </a>
  <a class="next-link" href="tz.html">
    <span class="label">Next</span>
    <span class="title">tz</span>
  </a>
</div>

