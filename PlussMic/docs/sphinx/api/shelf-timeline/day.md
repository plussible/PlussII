<!-- pluss-hand-authored -->

# ShelfTimelineAccessor::day

[Back to ShelfTimelineAccessor API Reference](../../shelf_timeline_accessor_api_reference)

## Signature

```cpp
Shelf ShelfTimelineAccessor::day() const
```

## What It Does

Replaces the bound shelf with its day-of-month (`1`-`31`), as a numeric
`Series`.

- `.tl()` requires the bound shelf to already be `Timeline`-kind —
  the accessor's constructor throws otherwise.
- A `NaT` row (or one already null on the underlying shelf) displays as
  `"NULL"`.
- Reads the local calendar day relative to the shelf's current timezone.

## Parameters

`None`

## Returns

`Shelf`
    A new `Series`-kind (`Int64`) shelf, same length as the bound shelf,
    holding each row's day-of-month.

## Errors

Raises `pluss::Error` when the shelf was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Extract the day-of-month from every row.

<!-- example: table/reference/shelf_timeline/day_1.cpp -->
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
  auto out = events.tl().day();
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
0  31
1  29
2  6
ptype: Series
```
<!-- /example -->

### Example 2

An error: a shelf without a value cannot be used.

<!-- example: table/reference/shelf_timeline/day_2.cpp -->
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
    auto out = bad.tl().day();
  } catch (const pluss::Error& e) {
    std::cout << "day: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
day: Shelf::tl: Shelf is undefined. It has no value: it was declared without one, or its value was moved to another variable. Give it a value before passing it.
```
<!-- /example -->

### Example 3

The same call on the entries in the opposite order.

<!-- example: table/reference/shelf_timeline/day_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto events = Shelf(pluss::make_timeline({"2024-07-06T14:00:00Z", "2024-02-29T23:45:00Z", "2024-01-31T09:15:30Z"}));
  auto out = events.tl().day();
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
0  6
1  29
2  31
ptype: Series
```
<!-- /example -->

## See Also

- [`ShelfTimelineAccessor::year`](year.md),
  [`ShelfTimelineAccessor::month`](month.md): the other calendar-date
  components.
- [`ShelfTimelineAccessor::month_start`](month_start.md),
  [`ShelfTimelineAccessor::month_end`](month_end.md): whether this day is its
  month's first/last.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="date.html">
    <span class="label">Previous</span>
    <span class="title">date</span>
  </a>
  <a class="next-link" href="epoch.html">
    <span class="label">Next</span>
    <span class="title">epoch</span>
  </a>
</div>

