<!-- pluss-hand-authored -->

# ShelfTimelineAccessor::shift

[Back to ShelfTimelineAccessor API Reference](../../shelf_timeline_accessor_api_reference)

## Signature

```cpp
Shelf ShelfTimelineAccessor::shift(std::int64_t periods, std::string_view freq) const
```

## What It Does

Shifts every row of the bound shelf forward (or backward, if `periods` is
negative) by `periods * freq` — same length, still `Timeline`-kind.
Month/year shifts are calendar-aware: a day-of-month that doesn't exist in the
target month is clamped down to that month's last valid day (never rolls over
into the next month).

- `freq` accepts calendar units (`years`/`months`) and fixed units
  (`days`/`hours`/`minutes`/`seconds`) — there's no `"week"` frequency.
- Calendar-unit shifts (`years`/`months`) clamp the day-of-month rather than
  overflowing into a later month; fixed-unit shifts (`days` and finer) are
  exact elapsed-time arithmetic with no clamping concern.
- `freq` cannot be empty, and an unrecognized string throws.
- `.tl()` requires the bound shelf to already be `Timeline`-kind —
  the accessor's constructor throws otherwise.
- A `NaT` row stays `NaT` regardless of `periods`/`freq`.

```{note} Distinct from Shelf::shift()
`Shelf` also has a direct, unrelated `shift(periods = 1)` overload (a plain
positional lag/lead, not calendar-aware). This accessor method is a
completely different operation, reached only via `.tl()`.
```

## Parameters

**periods** (`std::int64_t`)

How many `freq` units to shift by. Positive moves forward in time, negative
moves backward.

**freq** (`std::string_view`)

One of `"y"`/`"yr"`/`"year"`/`"years"`/`"annual"`,
`"mo"`/`"mth"`/`"month"`/`"months"`, `"d"`/`"day"`/`"days"`,
`"h"`/`"hr"`/`"hour"`/`"hours"`, `"t"`/`"min"`/`"minute"`/`"minutes"`, or
`"s"`/`"sec"`/`"second"`/`"seconds"` (case-insensitive). Cannot be empty.

## Returns

`Shelf`
    A new `Timeline`-kind shelf, same length as the bound shelf,
    shifted by `periods * freq`.

## Errors

Raises `pluss::Error` when the shelf was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Shift forward one calendar month, showing day-of-month clamping.

<!-- example: table/reference/shelf_timeline/shift_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto events = Shelf(pluss::make_timeline({
      "2024-01-31T09:00:00Z",
      "2024-02-29T09:00:00Z",
  }));
  auto out = events.tl().shift(1, "months");
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
0  2024-02-29 09:00:00
1  2024-03-29 09:00:00
ptype: Timeline
```
<!-- /example -->

### Example 2

Shift forward one calendar **year** across a leap boundary.

<!-- example: table/reference/shelf_timeline/shift_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto leap_day = Shelf(pluss::make_timeline({"2024-02-29T09:00:00Z"}));
  auto out2 = leap_day.tl().shift(1, "years");
  std::cout << out2; std::cout << "\n";
  return 0;
}
```

Output

```text
0  2025-02-28 09:00:00
ptype: Timeline
```
<!-- /example -->

### Example 3

Shift forward by `"days"`, which is exact elapsed-time arithmetic with no clamping — contrast with the calendar-aware `months`/`years` above.

<!-- example: table/reference/shelf_timeline/shift_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto plain = Shelf(pluss::make_timeline({"2024-01-30T09:00:00Z"}));
  auto out3 = plain.tl().shift(3, "days");
  std::cout << out3; std::cout << "\n";
  return 0;
}
```

Output

```text
0  2024-02-02 09:00:00
ptype: Timeline
```
<!-- /example -->

### Example 4

A negative `periods` moves backward, crossing both an hour and a day boundary in one call.

<!-- example: table/reference/shelf_timeline/shift_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto ts = Shelf(pluss::make_timeline({"2024-01-02T00:20:00Z"}));
  auto out4 = ts.tl().shift(-90, "minutes");
  std::cout << out4; std::cout << "\n";
  return 0;
}
```

Output

```text
0  2024-01-01 22:50:00
ptype: Timeline
```
<!-- /example -->

### Example 5

An unrecognized frequency string throws.

<!-- example: table/reference/shelf_timeline/shift_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto ts = Shelf(pluss::make_timeline({"2024-01-02T00:20:00Z"}));
  try {
    auto bad = ts.tl().shift(1, "week");
  } catch (const pluss::Error& e) {
    std::string msg(e.message());
    std::cout << msg.substr(0, msg.find('\n')) << "\n";
  }
  return 0;
}
```

Output

```text
Timeline::shift: unsupported frequency
```
<!-- /example -->

### Example 6

An error: a shelf without a value cannot be used.

<!-- example: table/reference/shelf_timeline/shift_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto events = Shelf(pluss::make_timeline({
      "2024-01-31T09:00:00Z",
      "2024-02-29T09:00:00Z",
  }));
  Shelf bad;
  try {
    auto out = bad.tl().shift(1, "months");
  } catch (const pluss::Error& e) {
    std::cout << "shift: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
shift: Shelf::tl: Shelf is undefined. It has no value: it was declared without one, or its value was moved to another variable. Give it a value before passing it.
```
<!-- /example -->

## See Also

- [`ShelfTimelineAccessor::period`](period.md): truncate to the *start* of a
  calendar period instead of shifting by a fixed number of them.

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

