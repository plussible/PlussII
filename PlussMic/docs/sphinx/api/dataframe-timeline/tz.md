<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: d4155807b399 -->

# DataFrameTimelineAccessor::tz

[Back to DataFrameTimelineAccessor API Reference](../../dataframe_timeline_accessor_api_reference)

## Signature

```cpp
DataFrame DataFrameTimelineAccessor::tz(std::string_view name) const
```

## What It Does

Replaces every selected `Timeline` feature's *display* timezone
with `name` — same feature name, still `Timeline`-kind, same row
order. **The underlying instant is unchanged** — only the timezone used to
compute local calendar fields (year/month/day/hour, and box-table display)
shifts.

- Every IANA zone name is accepted (for example `"Europe/Paris"`, `"Asia/Kolkata"`, `"Australia/Lord_Howe"`), with the offsets and daylight-saving rules the database holds for each year, past and future. Any other name throws.
- **`tz()` never changes the underlying instant** — it only relabels which
  timezone is used to interpret it for display and field extraction (like
  [`hour()`](hour.md)/[`year()`](year.md)). Use [`localize()`](localize.md)
  if your data is naive local wall-clock text that needs to be *anchored* to
  a real instant for the first time.
- `DataFrame::tl()` requires **every** feature on the calling frame to already
  be `Timeline`-kind — narrow with
  [`features()`](../dataframe/features.md) first if needed.
- A `NaT` row stays `NaT` regardless of `name`.

## Parameters

**name** (`std::string_view`)

The target timezone. Any IANA zone name, such as `"Europe/Paris"` or `"Asia/Kolkata"`, and `"UTC"` (also the empty string); names match without regard to letter case, and an unknown name throws.

## Returns

`DataFrame`
    A new frame with each selected time feature's display timezone switched
    to `name`.

## Errors

Raises `pluss::Error` when the frame was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Relabel a UTC `Timeline` feature to `"America/New_York"`.

<!-- example: table/reference/dataframe_timeline/tz_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto events = DataFrame(
      {{"ts", Shelf(pluss::make_timeline({
            "2024-01-31T09:15:30Z",
            "2024-07-15T09:15:30Z",
        }))}});
  std::cout << events; std::cout << "\n";

  auto out = events.tl().tz("America/New_York");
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
1    | 2024-07-15 09:15:30
--------------------------
[2 cs x 1 feat]
==========================
     | ts                 
--------------------------
0    | 2024-01-31 04:15:30
1    | 2024-07-15 05:15:30
--------------------------
[2 cs x 1 feat]
```
<!-- /example -->

### Example 2

Relabel the same instants to `"America/Edmonton"`, another zone.

<!-- example: table/reference/dataframe_timeline/tz_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto events = DataFrame(
      {{"ts", Shelf(pluss::make_timeline({
            "2024-01-31T09:15:30Z",
            "2024-07-15T09:15:30Z",
        }))}});
  std::cout << events; std::cout << "\n";

  auto out = events.tl().tz("America/Edmonton");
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
1    | 2024-07-15 09:15:30
--------------------------
[2 cs x 1 feat]
==========================
     | ts                 
--------------------------
0    | 2024-01-31 02:15:30
1    | 2024-07-15 03:15:30
--------------------------
[2 cs x 1 feat]
```
<!-- /example -->

### Example 3

Relabel to `"Europe/London"`, where the winter reading matches UTC exactly.

<!-- example: table/reference/dataframe_timeline/tz_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto events = DataFrame(
      {{"ts", Shelf(pluss::make_timeline({
            "2024-01-31T09:15:30Z",
            "2024-07-15T09:15:30Z",
        }))}});
  std::cout << events; std::cout << "\n";

  auto out = events.tl().tz("Europe/London");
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
1    | 2024-07-15 09:15:30
--------------------------
[2 cs x 1 feat]
==========================
     | ts                 
--------------------------
0    | 2024-01-31 09:15:30
1    | 2024-07-15 10:15:30
--------------------------
[2 cs x 1 feat]
```
<!-- /example -->

### Example 4

Relabel back to `"UTC"` to confirm `tz()` is fully reversible — the original instants come back exactly.

<!-- example: table/reference/dataframe_timeline/tz_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto events = DataFrame(
      {{"ts", Shelf(pluss::make_timeline({
            "2024-01-31T09:15:30Z",
            "2024-07-15T09:15:30Z",
        }))}});

  auto ny = events.tl().tz("America/New_York");
  std::cout << ny; std::cout << "\n";

  auto back_to_utc = ny.tl().tz("UTC");
  std::cout << back_to_utc; std::cout << "\n";
  return 0;
}
```

Output

```text
==========================
     | ts                 
--------------------------
0    | 2024-01-31 04:15:30
1    | 2024-07-15 05:15:30
--------------------------
[2 cs x 1 feat]
==========================
     | ts                 
--------------------------
0    | 2024-01-31 09:15:30
1    | 2024-07-15 09:15:30
--------------------------
[2 cs x 1 feat]
```
<!-- /example -->

### Example 5

Read an instant in a half-hour zone, then pass a name that is in no zone database to see the call throw.

<!-- example: table/reference/dataframe_timeline/tz_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto events = DataFrame({{"ts", Shelf(pluss::make_timeline({"2024-01-31T09:15:30Z"}))}});

  // A real zone the database holds, with its half-hour offset.
  std::cout << events.tl().tz("Asia/Kolkata");

  // A name that is in no zone database.
  try {
    auto out = events.tl().tz("Mars/Olympus_Mons");
  } catch (const pluss::Error& e) {
    std::string msg(e.message());
    std::cout << msg.substr(0, msg.find('\n')) << "\n";
  }
}
```

Output

```text
==========================
     | ts                 
--------------------------
0    | 2024-01-31 14:45:30
--------------------------
[1 cs x 1 feat]Unknown timezone: Mars/Olympus_Mons (use an IANA name such as Europe/Paris or America/Edmonton)
```
<!-- /example -->

### Example 6

An error: a frame without a value cannot be used.

<!-- example: table/reference/dataframe_timeline/tz_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto events = DataFrame(
      {{"ts", Shelf(pluss::make_timeline({
            "2024-01-31T09:15:30Z",
            "2024-07-15T09:15:30Z",
        }))}});
  DataFrame bad;
  try {
    auto out = bad.tl().tz("America/New_York");
  } catch (const pluss::Error& e) {
    std::cout << "tz: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
tz: DataFrame: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`DataFrameTimelineAccessor::utc`](utc.md): shorthand for `tz("UTC")`.
- [`DataFrameTimelineAccessor::localize`](localize.md): reinterprets naive
  ticks as local time in a timezone, shifting the underlying instant —
  fundamentally different from this method.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="time.html">
    <span class="label">Previous</span>
    <span class="title">time</span>
  </a>
  <a class="next-link" href="utc.html">
    <span class="label">Next</span>
    <span class="title">utc</span>
  </a>
</div>

