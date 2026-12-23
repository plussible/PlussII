<!-- pluss-hand-authored -->

# ShelfTimelineAccessor::year

[Back to ShelfTimelineAccessor API Reference](../../shelf_timeline_accessor_api_reference)

## Signature

```cpp
Shelf ShelfTimelineAccessor::year() const
```

## What It Does

Replaces the bound shelf with its calendar year, as a numeric `Series`.

- `.tl()` requires the bound shelf to already be `Timeline`-kind —
  the accessor's constructor throws otherwise.
- A row whose underlying timestamp is `NaT` (or whose shelf already carries a
  null mask) displays as `"NULL"` in the year output, not some sentinel
  number.
- `year()` reads local calendar fields — i.e. relative to whatever timezone
  the shelf currently carries (`"UTC"` unless changed via
  [`tz()`](tz.md)/[`localize()`](localize.md)).

## Parameters

`None`

## Returns

`Shelf`
    A new `Series`-kind (`Int64`) shelf, same length as the bound shelf,
    holding each row's calendar year.

## Errors

Raises `pluss::Error` when the shelf was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Extract the year from every row.

<!-- example: table/reference/shelf_timeline/year_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto events = Shelf(pluss::make_timeline({
      "2024-01-31T09:15:30Z",
      "2024-07-06T14:00:00Z",
      "2023-03-01T00:00:00Z",
  }));
  auto out = events.tl().year();
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
0  2024
1  2024
2  2023
ptype: Series
```
<!-- /example -->

### Example 2

An error: a shelf without a value cannot be used.

<!-- example: table/reference/shelf_timeline/year_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto events = Shelf(pluss::make_timeline({
      "2024-01-31T09:15:30Z",
      "2024-07-06T14:00:00Z",
      "2023-03-01T00:00:00Z",
  }));
  Shelf bad;
  try {
    auto out = bad.tl().year();
  } catch (const pluss::Error& e) {
    std::cout << "year: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
year: Shelf::tl: Shelf is undefined. It has no value: it was declared without one, or its value was moved to another variable. Give it a value before passing it.
```
<!-- /example -->

### Example 3

The same call on the entries in the opposite order.

<!-- example: table/reference/shelf_timeline/year_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto events = Shelf(pluss::make_timeline({"2023-03-01T00:00:00Z", "2024-07-06T14:00:00Z", "2024-01-31T09:15:30Z"}));
  auto out = events.tl().year();
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
0  2023
1  2024
2  2024
ptype: Series
```
<!-- /example -->

## See Also

- [`ShelfTimelineAccessor::month`](month.md),
  [`ShelfTimelineAccessor::day`](day.md): the other calendar-date
  components.
- [`ShelfTimelineAccessor::leap`](leap.md): whether the row's year is a leap
  year.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="weekend.html">
    <span class="label">Previous</span>
    <span class="title">weekend</span>
  </a>
  <a class="next-link" href="yearday.html">
    <span class="label">Next</span>
    <span class="title">yearday</span>
  </a>
</div>

