<!-- pluss-hand-authored -->

# ShelfTimelineAccessor::time

[Back to ShelfTimelineAccessor API Reference](../../shelf_timeline_accessor_api_reference)

## Signature

```cpp
Shelf ShelfTimelineAccessor::time() const
```

## What It Does

Replaces the bound shelf with just its time-of-day portion — the date is
reset to the Unix epoch day (`1970-01-01`), and the clock time is kept, in
local wall time — same length, still `Timeline`-kind.

- The result is still a `Timeline` (not a plain string or numeric
  type) with a fixed date component — it's meant for comparing or grouping by
  time-of-day, not as a display format. Use [`fmt("%H:%M:%S")`](fmt.md) if a
  bare text time is needed.
- Operates in **local wall time**, per the shelf's current timezone.
- `.tl()` requires the bound shelf to already be `Timeline`-kind —
  the accessor's constructor throws otherwise.
- A `NaT` row stays `NaT` (displays as `"NULL"`).

## Parameters

`None`

## Returns

`Shelf`
    A new `Timeline`-kind shelf, same length as the bound
    shelf, with its date portion reset to `1970-01-01`, keeping only the
    time-of-day.

## Errors

Raises `pluss::Error` when the shelf was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Keep only the time-of-day from every row.

<!-- example: table/reference/shelf_timeline/time_1.cpp -->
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
  auto out = events.tl().time();
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
0  1970-01-01 09:15:30
1  1970-01-01 23:45:00
2  1970-01-01 14:00:00
ptype: Timeline
```
<!-- /example -->

### Example 2

An error: a shelf without a value cannot be used.

<!-- example: table/reference/shelf_timeline/time_2.cpp -->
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
    auto out = bad.tl().time();
  } catch (const pluss::Error& e) {
    std::cout << "time: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
time: Shelf::tl: Shelf is undefined. It has no value: it was declared without one, or its value was moved to another variable. Give it a value before passing it.
```
<!-- /example -->

### Example 3

The same call on the entries in the opposite order.

<!-- example: table/reference/shelf_timeline/time_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto events = Shelf(pluss::make_timeline({"2024-07-06T14:00:00Z", "2024-02-29T23:45:00Z", "2024-01-31T09:15:30Z"}));
  auto out = events.tl().time();
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
0  1970-01-01 14:00:00
1  1970-01-01 23:45:00
2  1970-01-01 09:15:30
ptype: Timeline
```
<!-- /example -->

## See Also

- [`ShelfTimelineAccessor::date`](date.md): the mirror-image operation,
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

