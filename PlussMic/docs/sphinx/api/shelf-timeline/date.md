<!-- pluss-hand-authored -->

# ShelfTimelineAccessor::date

[Back to ShelfTimelineAccessor API Reference](../../shelf_timeline_accessor_api_reference)

## Signature

```cpp
Shelf ShelfTimelineAccessor::date() const
```

## What It Does

Replaces the bound shelf with just its date portion (time-of-day dropped to
midnight), in local wall time — same length, still `Timeline`-kind.
Equivalent to [`floor("D")`](floor.md).

- Operates in **local wall time**, per the shelf's current timezone.
- `.tl()` requires the bound shelf to already be `Timeline`-kind —
  the accessor's constructor throws otherwise.
- A `NaT` row stays `NaT` (displays as `"NULL"`).

## Parameters

`None`

## Returns

`Shelf`
    A new `Timeline`-kind shelf, same length as the bound shelf,
    with its clock-time portion zeroed out.

## Errors

Raises `pluss::Error` when the shelf was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Strip the time-of-day from every row.

<!-- example: table/reference/shelf_timeline/date_1.cpp -->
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
  auto out = events.tl().date();
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
0  2024-01-31
1  2024-02-29
2  2024-07-06
ptype: Timeline
```
<!-- /example -->

### Example 2

An error: a shelf without a value cannot be used.

<!-- example: table/reference/shelf_timeline/date_2.cpp -->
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
    auto out = bad.tl().date();
  } catch (const pluss::Error& e) {
    std::cout << "date: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
date: Shelf::tl: Shelf is undefined. It has no value: it was declared without one, or its value was moved to another variable. Give it a value before passing it.
```
<!-- /example -->

### Example 3

The same call on the entries in the opposite order.

<!-- example: table/reference/shelf_timeline/date_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto events = Shelf(pluss::make_timeline({"2024-07-06T14:00:00Z", "2024-02-29T23:45:00Z", "2024-01-31T09:15:30Z"}));
  auto out = events.tl().date();
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
0  2024-07-06
1  2024-02-29
2  2024-01-31
ptype: Timeline
```
<!-- /example -->

## See Also

- [`ShelfTimelineAccessor::time`](time.md): the mirror-image operation,
  keeping the time-of-day and zeroing the date.
- [`ShelfTimelineAccessor::floor`](floor.md): the general form `date()` is a
  fixed `"D"` unit of.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="ceil.html">
    <span class="label">Previous</span>
    <span class="title">ceil</span>
  </a>
  <a class="next-link" href="day.html">
    <span class="label">Next</span>
    <span class="title">day</span>
  </a>
</div>

