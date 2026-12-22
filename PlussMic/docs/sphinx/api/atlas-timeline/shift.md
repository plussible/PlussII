<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 634dbd255727 -->

# AtlasTimelineAccessor::shift

[Back to AtlasTimelineAccessor API Reference](../../atlas_timeline_accessor_api_reference)

## Signature

```cpp
pluss::table::Atlas pluss::table::AtlasTimelineAccessor::shift(std::int64_t periods, std::string_view freq) const
```

## What It Does

Moves each timestamp forward by `periods` of a frequency, or back when `periods` is negative. Month and year steps follow the calendar.

## Parameters

| Parameter | Meaning |
|---|---|
| `periods` | How many steps; negative moves back. |
| `freq` | The step size as text such as `"hour"`, `"day"`, `"month"`, `"year"`. |

## Returns

An `Atlas` of shifted timelines.

## Errors

Raises `pluss::Error` when a feature of the atlas is not a timeline, and when the atlas was declared without a value.

## Practical Examples

### Example 1

A day later.

<!-- example: table/reference/atlas_timeline/shift_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::table::Atlas;
using pluss::table::DataFrame;
using pluss::table::Shelf;

int main() {
  const auto data = Atlas({
      DataFrame({{"when", Shelf(pluss::make_timeline({"2024-01-31T09:15:30Z", "2024-02-29T23:45:00Z"}))}}),
      DataFrame({{"when", Shelf(pluss::make_timeline({"2025-03-01T00:00:00Z", "2025-12-31T12:00:00Z"}))}}),
  });
  std::cout << data.tl().shift(1, "day").frame(0) << "\n";
  return 0;
}
```

Output

```text
==========================
     | when               
--------------------------
0    | 2024-02-01 09:15:30
1    | 2024-03-01 23:45:00
--------------------------
[2 cs x 1 feat]
```
<!-- /example -->

### Example 2

Two months earlier.

<!-- example: table/reference/atlas_timeline/shift_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::table::Atlas;
using pluss::table::DataFrame;
using pluss::table::Shelf;

int main() {
  const auto data = Atlas({
      DataFrame({{"when", Shelf(pluss::make_timeline({"2024-01-31T09:15:30Z", "2024-02-29T23:45:00Z"}))}}),
      DataFrame({{"when", Shelf(pluss::make_timeline({"2025-03-01T00:00:00Z", "2025-12-31T12:00:00Z"}))}}),
  });
  std::cout << data.tl().shift(-2, "month").frame(0) << "\n";
  return 0;
}
```

Output

```text
==========================
     | when               
--------------------------
0    | 2023-11-30 09:15:30
1    | 2023-12-29 23:45:00
--------------------------
[2 cs x 1 feat]
```
<!-- /example -->

### Example 3

A year later: 29 February clamps to the end of the month.

<!-- example: table/reference/atlas_timeline/shift_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::table::Atlas;
using pluss::table::DataFrame;
using pluss::table::Shelf;

int main() {
  const auto data = Atlas({
      DataFrame({{"when", Shelf(pluss::make_timeline({"2024-01-31T09:15:30Z", "2024-02-29T23:45:00Z"}))}}),
      DataFrame({{"when", Shelf(pluss::make_timeline({"2025-03-01T00:00:00Z", "2025-12-31T12:00:00Z"}))}}),
  });
  std::cout << data.tl().shift(1, "year").frame(0) << "\n";
  return 0;
}
```

Output

```text
==========================
     | when               
--------------------------
0    | 2025-01-31 09:15:30
1    | 2025-02-28 23:45:00
--------------------------
[2 cs x 1 feat]
```
<!-- /example -->

### Example 4

An error: a frequency that is not known.

<!-- example: table/reference/atlas_timeline/shift_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::table::Atlas;
using pluss::table::DataFrame;
using pluss::table::Shelf;

int main() {
  const auto data = Atlas({
      DataFrame({{"when", Shelf(pluss::make_timeline({"2024-01-31T09:15:30Z", "2024-02-29T23:45:00Z"}))}}),
      DataFrame({{"when", Shelf(pluss::make_timeline({"2025-03-01T00:00:00Z", "2025-12-31T12:00:00Z"}))}}),
  });
  try {
    std::cout << data.tl().shift(1, "fortnight").frame(0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "shift: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
shift: Atlas::tl().shift: unsupported frequency
```
<!-- /example -->

### Example 5

An error: a feature that is not a timeline.

<!-- example: table/reference/atlas_timeline/shift_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::table::Atlas;
using pluss::table::DataFrame;
using pluss::table::Shelf;

int main() {
  const auto data = Atlas({
      DataFrame({{"when", Shelf(pluss::make_timeline({"2024-01-31T09:15:30Z", "2024-02-29T23:45:00Z"}))}, {"score", Shelf(pluss::make_series({1.0, 2.0}))}}),
  });
  try {
    std::cout << data.tl().shift(1, "day").frame(0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "shift: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
shift: Atlas::tl: no features supplied; current frame contains non-Timeline feature 'score'. Select timeline feature(s) first, e.g. atlas.features({"date"}).tl()
```
<!-- /example -->

### Example 6

An error: an atlas declared without a value cannot be used.

<!-- example: table/reference/atlas_timeline/shift_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::table::Atlas;

int main() {
  const Atlas data;
  try {
    std::cout << data.tl().shift(1, "day").frame(0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "shift: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
shift: Atlas::tl: atlas is undefined. It has no value: it was declared without one, or its value was moved to another variable. Give it a value before passing it.
```
<!-- /example -->

## See Also

- [`isnat`](isnat.md): a neighbour
- [`valid`](valid.md): a neighbour
- [`year`](year.md): a neighbour
- [`month`](month.md): a neighbour
- [`day`](day.md): a neighbour

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="second.html">
    <span class="label">Previous</span>
    <span class="title">second</span>
  </a>
  <a class="next-link" href="span.html">
    <span class="label">Next</span>
    <span class="title">span</span>
  </a>
</div>
