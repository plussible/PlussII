<!-- pluss-hand-authored -->

# ShelfTimelineAccessor::month_end

[Back to ShelfTimelineAccessor API Reference](../../shelf_timeline_accessor_api_reference)

## Signature

```cpp
Shelf ShelfTimelineAccessor::month_end() const
```

## What It Does

Replaces the bound shelf with a boolean `Series` flagging whether each row
falls on the last day of its month.

- Correctly accounts for leap years: `"2024-02-29"` is month-end (2024 is
  leap), but a February 28th in a non-leap year would also flag `true`.
- Only checks the date portion — the time-of-day (if any) doesn't affect the
  result.
- `.tl()` requires the bound shelf to already be `Timeline`-kind —
  the accessor's constructor throws otherwise.
- A `NaT` row (or one already null on the underlying shelf) displays as
  `"NULL"`, not `false`.

## Parameters

`None`

## Returns

`Shelf`
    A new `Bool`-typed `Series` shelf, same length as the bound shelf:
    `true` when the row's day-of-month is its month's last valid day, `false`
    otherwise.

## Errors

Raises `pluss::Error` when the shelf was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Flag month-end rows.

<!-- example: table/reference/shelf_timeline/month_end_1.cpp -->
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
  auto out = events.tl().month_end();
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
0  true
1  true
2  false
ptype: Series
```
<!-- /example -->

### Example 2

An error: a shelf without a value cannot be used.

<!-- example: table/reference/shelf_timeline/month_end_2.cpp -->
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
    auto out = bad.tl().month_end();
  } catch (const pluss::Error& e) {
    std::cout << "month_end: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
month_end: Shelf::tl: Shelf is undefined. It has no value: it was declared without one, or its value was moved to another variable. Give it a value before passing it.
```
<!-- /example -->

### Example 3

The same call on the entries in the opposite order.

<!-- example: table/reference/shelf_timeline/month_end_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto events = Shelf(pluss::make_timeline({"2024-07-06T14:00:00Z", "2024-02-29T23:45:00Z", "2024-01-31T09:15:30Z"}));
  auto out = events.tl().month_end();
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
0  false
1  true
2  true
ptype: Series
```
<!-- /example -->

## See Also

- [`ShelfTimelineAccessor::month_start`](month_start.md): the mirror-image
  check for the first day of the month.
- [`ShelfTimelineAccessor::leap`](leap.md): whether the row's year is a leap
  year.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="month.html">
    <span class="label">Previous</span>
    <span class="title">month</span>
  </a>
  <a class="next-link" href="month_name.html">
    <span class="label">Next</span>
    <span class="title">month_name</span>
  </a>
</div>

