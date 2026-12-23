<!-- pluss-hand-authored -->

# ShelfTimelineAccessor::period

[Back to ShelfTimelineAccessor API Reference](../../shelf_timeline_accessor_api_reference)

## Signature

```cpp
Shelf ShelfTimelineAccessor::period(std::string_view freq) const
```

## What It Does

Truncates every row of the bound shelf to the *start* of its enclosing `freq`
period — same length, still `Timeline`-kind.

- Unlike [`shift()`](shift.md), `period()` doesn't move by a count of
  periods — it always snaps down to the *start* of the row's own current
  period; combine with [`shift()`](shift.md) for "start of the next month."
- `"day"`/`"hour"`/`"minute"`/`"second"` truncation is equivalent to
  [`floor()`](floor.md) with the corresponding unit; `"year"`/`"month"` go
  further than `floor()` supports (`floor()` has no calendar-unit option).
- `freq` cannot be empty, and an unrecognized string throws.
- `.tl()` requires the bound shelf to already be `Timeline`-kind —
  the accessor's constructor throws otherwise.
- A `NaT` row stays `NaT` (displays as `"NULL"`).

## Parameters

**freq** (`std::string_view`)

One of `"y"`/`"yr"`/`"year"`/`"years"`/`"annual"` (truncate to January 1st,
00:00:00 of the row's year), `"mo"`/`"mth"`/`"month"`/`"months"` (truncate to
the 1st of the row's month, 00:00:00), `"d"`/`"day"`/`"days"` (floor to local
midnight), `"h"`/`"hr"`/`"hour"`/`"hours"` (floor to the hour),
`"t"`/`"min"`/`"minute"`/`"minutes"` (floor to the minute), or
`"s"`/`"sec"`/`"second"`/`"seconds"` (floor to the second) — case-insensitive.
Cannot be empty.

## Returns

`Shelf`
    A new `Timeline`-kind shelf, same length as the bound shelf,
    truncated to the start of its `freq` period.

## Errors

Raises `pluss::Error` when the shelf was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Truncate every row to its month start.

<!-- example: table/reference/shelf_timeline/period_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto events = Shelf(pluss::make_timeline({
      "2024-01-31T09:15:30Z",
      "2024-02-29T23:45:00Z",
      "2024-07-06T14:00:00Z",
  }));
  auto out = events.tl().period("months");
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
0  2024-01-01
1  2024-02-01
2  2024-07-01
ptype: Timeline
```
<!-- /example -->

### Example 2

Truncate the same rows to their year start instead.

<!-- example: table/reference/shelf_timeline/period_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto events = Shelf(pluss::make_timeline({
      "2024-01-31T09:15:30Z",
      "2024-02-29T23:45:00Z",
      "2024-07-06T14:00:00Z",
  }));
  auto out2 = events.tl().period("years");
  std::cout << out2; std::cout << "\n";
  return 0;
}
```

Output

```text
0  2024-01-01
1  2024-01-01
2  2024-01-01
ptype: Timeline
```
<!-- /example -->

### Example 3

Truncate to the day — identical to `floor("D")` under a different name.

<!-- example: table/reference/shelf_timeline/period_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto single = Shelf(pluss::make_timeline({"2024-06-01T14:05:00Z"}));
  auto out3 = single.tl().period("days");
  std::cout << out3; std::cout << "\n";
  return 0;
}
```

Output

```text
0  2024-06-01
ptype: Timeline
```
<!-- /example -->

### Example 4

An unrecognized frequency string throws.

<!-- example: table/reference/shelf_timeline/period_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto single = Shelf(pluss::make_timeline({"2024-06-01T14:05:00Z"}));
  try {
    auto bad = single.tl().period("week");
  } catch (const pluss::Error& e) {
    std::string msg(e.message());
    std::cout << msg.substr(0, msg.find('\n')) << "\n";
  }
  return 0;
}
```

Output

```text
Timeline::period_start: unsupported unit; expected year, month, day, hour, minute, or second
```
<!-- /example -->

### Example 5

An error: a shelf without a value cannot be used.

<!-- example: table/reference/shelf_timeline/period_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto events = Shelf(pluss::make_timeline({
      "2024-01-31T09:15:30Z",
      "2024-02-29T23:45:00Z",
      "2024-07-06T14:00:00Z",
  }));
  Shelf bad;
  try {
    auto out = bad.tl().period("months");
  } catch (const pluss::Error& e) {
    std::cout << "period: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
period: Shelf::tl: Shelf is undefined. It has no value: it was declared without one, or its value was moved to another variable. Give it a value before passing it.
```
<!-- /example -->

## See Also

- [`ShelfTimelineAccessor::shift`](shift.md): move by a count of calendar or
  fixed periods instead of truncating to the current one.
- [`ShelfTimelineAccessor::floor`](floor.md): the sub-day-unit equivalent
  this method delegates to for `day`/`hour`/`minute`/`second`.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="month_start.html">
    <span class="label">Previous</span>
    <span class="title">month_start</span>
  </a>
  <a class="next-link" href="quarter.html">
    <span class="label">Next</span>
    <span class="title">quarter</span>
  </a>
</div>

