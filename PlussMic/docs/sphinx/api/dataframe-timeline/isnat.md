<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: ba84d325c7d3 -->

# DataFrameTimelineAccessor::isnat

[Back to DataFrameTimelineAccessor API Reference](../../dataframe_timeline_accessor_api_reference)

## Signature

```cpp
DataFrame DataFrameTimelineAccessor::isnat() const
```

## What It Does

Replaces every selected `Timeline` feature with a boolean `Series`
flagging whether the row is `NaT` (missing timestamp) — same feature name,
same row order.

- **`isnat()` is one of the few `.tl()` methods whose own output is never
  masked to `"NULL"`** — the whole point of the method is to answer "is this
  row missing," so the row that *is* `NaT` shows `true`, not `NULL`. Nearly
  every other `.tl()` method (the calendar-field extractors, `fmt()`,
  `epoch()`, and so on) instead shows `"NULL"` for a `NaT` row.
- `DataFrame::tl()` requires **every** feature on the calling frame to already
  be `Timeline`-kind — narrow with
  [`features()`](../dataframe/features.md) first if needed.

## Parameters

`None`

## Returns

`DataFrame`
    A new frame with each selected time feature replaced by a `Bool` Series:
    `true` where the row is `NaT`, `false` otherwise.

## Errors

Raises `pluss::Error` when the frame was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Flag which rows of a `Timeline` feature are `NaT`.

<!-- example: table/reference/dataframe_timeline/isnat_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto events = DataFrame(
      {{"ts", Shelf(pluss::make_timeline({
            "2024-01-10T08:00:00Z",
            "",
            "2024-03-05T17:30:00Z",
        }))}});
  std::cout << events; std::cout << "\n";

  auto out = events.tl().isnat();
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
=============================
     | ts                    
-----------------------------
0    | 2024-01-10 08:00:00.0~
1    | NaT                   
2    | 2024-03-05 17:30:00.0~
-----------------------------
[3 cs x 1 feat]
============
     | ts   
------------
0    | false
1    | true 
2    | false
------------
[3 cs x 1 feat]
```
<!-- /example -->

### Example 2

An error: a frame without a value cannot be used.

<!-- example: table/reference/dataframe_timeline/isnat_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto events = DataFrame(
      {{"ts", Shelf(pluss::make_timeline({
            "2024-01-10T08:00:00Z",
            "",
            "2024-03-05T17:30:00Z",
        }))}});
  DataFrame bad;
  try {
    auto out = bad.tl().isnat();
  } catch (const pluss::Error& e) {
    std::cout << "isnat: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
isnat: DataFrame: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

### Example 3

The same call on the entries in the opposite order.

<!-- example: table/reference/dataframe_timeline/isnat_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto events = DataFrame(
      {{"ts", Shelf(pluss::make_timeline({"2024-03-05T17:30:00Z", "", "2024-01-10T08:00:00Z"}))}});
  std::cout << events; std::cout << "\n";

  auto out = events.tl().isnat();
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
=============================
     | ts                    
-----------------------------
0    | 2024-03-05 17:30:00.0~
1    | NaT                   
2    | 2024-01-10 08:00:00.0~
-----------------------------
[3 cs x 1 feat]
============
     | ts   
------------
0    | false
1    | true 
2    | false
------------
[3 cs x 1 feat]
```
<!-- /example -->

## See Also

- [`DataFrameTimelineAccessor::valid`](valid.md): the logical inverse (with
  the same never-`NULL` behavior).

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="hour.html">
    <span class="label">Previous</span>
    <span class="title">hour</span>
  </a>
  <a class="next-link" href="iso.html">
    <span class="label">Next</span>
    <span class="title">iso</span>
  </a>
</div>

