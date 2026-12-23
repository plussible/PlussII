<!-- pluss-hand-authored -->

# ShelfTimelineAccessor::week

[Back to ShelfTimelineAccessor API Reference](../../shelf_timeline_accessor_api_reference)

## Signature

```cpp
Shelf ShelfTimelineAccessor::week() const
```

## What It Does

Replaces the bound shelf with its ISO-8601 week number (`1`-`53`), as a
numeric `Series`.

- Follows the ISO-8601 definition: weeks start on Monday, and week `1` is the
  week containing the year's first Thursday. Because of this, dates in very
  late December or very early January can report a week number that belongs
  to the neighboring calendar year — `week()` alone doesn't disambiguate which
  ISO year that week number belongs to.
- `.tl()` requires the bound shelf to already be `Timeline`-kind —
  the accessor's constructor throws otherwise.
- A `NaT` row (or one already null on the underlying shelf) displays as
  `"NULL"`.

## Parameters

`None`

## Returns

`Shelf`
    A new `Series`-kind (`Int64`) shelf, same length as the bound shelf,
    holding each row's ISO week number.

## Errors

Raises `pluss::Error` when the shelf was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Extract the ISO week number from every row.

<!-- example: table/reference/shelf_timeline/week_1.cpp -->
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
  auto out = events.tl().week();
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
0  5
1  9
2  27
ptype: Series
```
<!-- /example -->

### Example 2

An error: a shelf without a value cannot be used.

<!-- example: table/reference/shelf_timeline/week_2.cpp -->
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
    auto out = bad.tl().week();
  } catch (const pluss::Error& e) {
    std::cout << "week: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
week: Shelf::tl: Shelf is undefined. It has no value: it was declared without one, or its value was moved to another variable. Give it a value before passing it.
```
<!-- /example -->

### Example 3

The same call on the entries in the opposite order.

<!-- example: table/reference/shelf_timeline/week_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto events = Shelf(pluss::make_timeline({"2024-07-06T14:00:00Z", "2024-02-29T23:45:00Z", "2024-01-31T09:15:30Z"}));
  auto out = events.tl().week();
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
0  27
1  9
2  5
ptype: Series
```
<!-- /example -->

## See Also

- [`ShelfTimelineAccessor::quarter`](quarter.md): the coarser calendar
  grouping.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="valid.html">
    <span class="label">Previous</span>
    <span class="title">valid</span>
  </a>
  <a class="next-link" href="weekday.html">
    <span class="label">Next</span>
    <span class="title">weekday</span>
  </a>
</div>

