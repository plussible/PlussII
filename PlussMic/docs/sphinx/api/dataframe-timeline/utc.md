<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: ede01210505b -->

# DataFrameTimelineAccessor::utc

[Back to DataFrameTimelineAccessor API Reference](../../dataframe_timeline_accessor_api_reference)

## Signature

```cpp
DataFrame DataFrameTimelineAccessor::utc() const
```

## What It Does

Replaces every selected `Timeline` feature's display timezone
with `"UTC"` — same feature name, still `Timeline`-kind, same row
order. Exactly equivalent to [`tz("UTC")`](tz.md); like `tz()`, the
underlying instant never changes, only the timezone used to display it and
compute local calendar fields.

- Purely a display-timezone relabel — the underlying instant is unchanged, so
  chaining `.tz(name).utc()` always round-trips back to the original
  displayed values.
- `DataFrame::tl()` requires **every** feature on the calling frame to already
  be `Timeline`-kind — narrow with
  [`features()`](../dataframe/features.md) first if needed.
- A `NaT` row stays `NaT`.

## Parameters

`None`

## Returns

`DataFrame`
    A new frame with each selected time feature's display timezone switched
    to `"UTC"`.

## Practical Examples

### Example 1

Convert a `"America/New_York"`-labeled `Timeline` feature back to UTC display.

<!-- example: table/reference/dataframe_timeline/utc_1.cpp -->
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

  auto out = ny.tl().utc();
  std::cout << out; std::cout << "\n";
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

### Example 2

The same call on the entries in the opposite order.

<!-- example: table/reference/dataframe_timeline/utc_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto events = DataFrame(
      {{"ts", Shelf(pluss::make_timeline({"2024-07-15T09:15:30Z", "2024-01-31T09:15:30Z"}))}});
  auto ny = events.tl().tz("America/New_York");
  std::cout << ny; std::cout << "\n";

  auto out = ny.tl().utc();
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
==========================
     | ts                 
--------------------------
0    | 2024-07-15 05:15:30
1    | 2024-01-31 04:15:30
--------------------------
[2 cs x 1 feat]
==========================
     | ts                 
--------------------------
0    | 2024-07-15 09:15:30
1    | 2024-01-31 09:15:30
--------------------------
[2 cs x 1 feat]
```
<!-- /example -->

### Example 3

The same call with the first entry moved to the end.

<!-- example: table/reference/dataframe_timeline/utc_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto events = DataFrame(
      {{"ts", Shelf(pluss::make_timeline({"2024-07-15T09:15:30Z", "2024-01-31T09:15:30Z"}))}});
  auto ny = events.tl().tz("America/New_York");
  std::cout << ny; std::cout << "\n";

  auto out = ny.tl().utc();
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
==========================
     | ts                 
--------------------------
0    | 2024-07-15 05:15:30
1    | 2024-01-31 04:15:30
--------------------------
[2 cs x 1 feat]
==========================
     | ts                 
--------------------------
0    | 2024-07-15 09:15:30
1    | 2024-01-31 09:15:30
--------------------------
[2 cs x 1 feat]
```
<!-- /example -->

## See Also

- [`DataFrameTimelineAccessor::tz`](tz.md): the general form this method is a
  fixed `"UTC"` shorthand for.
- [`DataFrameTimelineAccessor::localize`](localize.md): the operation that
  actually changes the underlying instant, unlike this method.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="tz.html">
    <span class="label">Previous</span>
    <span class="title">tz</span>
  </a>
  <a class="next-link" href="valid.html">
    <span class="label">Next</span>
    <span class="title">valid</span>
  </a>
</div>

