<!-- pluss-hand-authored -->

# ShelfTimelineAccessor::epoch

[Back to ShelfTimelineAccessor API Reference](../../shelf_timeline_accessor_api_reference)

## Signature

```cpp
Shelf ShelfTimelineAccessor::epoch(TimeUnit unit = TimeUnit::Nanos) const
```

## What It Does

Replaces the bound shelf with its Unix epoch value in `unit`, as a numeric
`Series`.

- The default unit is `Nanos`, not `Seconds`.
- Only fixed-duration units are accepted (`Nanos`/`Micros`/`Millis`/`Seconds`/
  `Days`); passing `Weeks`, `Months`, `Years`, or `BusinessDays` throws.
- `.tl()` requires the bound shelf to already be `Timeline`-kind —
  the accessor's constructor throws otherwise.
- A `NaT` row (or one already null on the underlying shelf) displays as
  `"NULL"`, not a sentinel epoch value.

## Parameters

**unit** (`TimeUnit`, default `TimeUnit::Nanos`)

One of the fixed-duration units: `Nanos`, `Micros`, `Millis`, `Seconds`, or
`Days`. Passing a span-only unit (`Weeks`, `Months`, `Years`,
`BusinessDays` — the calendar-relative units meant for [`span()`](span.md), not
a fixed epoch count) throws.

## Returns

`Shelf`
    A new `Series`-kind (`Int64`) shelf, same length as the bound shelf,
    holding each row's epoch count in `unit`.

## Errors

Raises `pluss::Error` when the shelf was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Extract the epoch second from every row.

<!-- example: table/reference/shelf_timeline/epoch_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto events = Shelf(pluss::make_timeline({
      "1970-01-01T00:00:00Z",
      "2024-01-01T00:00:10Z",
  }));
  auto out = events.tl().epoch(TimeUnit::Seconds);
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
0  0
1  1704067210
ptype: Series
```
<!-- /example -->

### Example 2

Call `epoch()` with no argument to confirm the default unit is `Nanos`, not `Seconds`.

<!-- example: table/reference/shelf_timeline/epoch_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto events = Shelf(pluss::make_timeline({
      "1970-01-01T00:00:00Z",
      "2024-01-01T00:00:10Z",
  }));
  auto out2 = events.tl().epoch();
  std::cout << out2; std::cout << "\n";
  return 0;
}
```

Output

```text
0  0
1  1704067210000000000
ptype: Series
```
<!-- /example -->

### Example 3

Pass a span-only unit to see the call throw.

<!-- example: table/reference/shelf_timeline/epoch_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto events = Shelf(pluss::make_timeline({
      "1970-01-01T00:00:00Z",
      "2024-01-01T00:00:10Z",
  }));
  try {
    auto bad = events.tl().epoch(TimeUnit::Months);
  } catch (const pluss::Error& e) {
    std::string msg(e.message());
    std::cout << msg.substr(0, msg.find('\n')) << "\n";
  }
  return 0;
}
```

Output

```text
Shelf::tl().epoch: unit is span-only; use Shelf::tl().span
```
<!-- /example -->

### Example 4

An error: a shelf without a value cannot be used.

<!-- example: table/reference/shelf_timeline/epoch_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto events = Shelf(pluss::make_timeline({
      "1970-01-01T00:00:00Z",
      "2024-01-01T00:00:10Z",
  }));
  Shelf bad;
  try {
    auto out = bad.tl().epoch(TimeUnit::Seconds);
  } catch (const pluss::Error& e) {
    std::cout << "epoch: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
epoch: Shelf::tl: Shelf is undefined. It has no value: it was declared without one, or its value was moved to another variable. Give it a value before passing it.
```
<!-- /example -->

## See Also

- [`ShelfTimelineAccessor::span`](span.md): elapsed distance *between* two
  timelines, including calendar-relative units `epoch()` doesn't support.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="day.html">
    <span class="label">Previous</span>
    <span class="title">day</span>
  </a>
  <a class="next-link" href="floor.html">
    <span class="label">Next</span>
    <span class="title">floor</span>
  </a>
</div>

