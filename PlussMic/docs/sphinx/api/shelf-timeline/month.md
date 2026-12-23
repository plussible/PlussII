<!-- pluss-hand-authored -->

# ShelfTimelineAccessor::month

[Back to ShelfTimelineAccessor API Reference](../../shelf_timeline_accessor_api_reference)

## Signature

```cpp
Shelf ShelfTimelineAccessor::month() const
```

## What It Does

Replaces the bound shelf with its calendar month (`1`-`12`), as a numeric
`Series`.

- `.tl()` requires the bound shelf to already be `Timeline`-kind —
  the accessor's constructor throws otherwise.
- A `NaT` row (or one already null on the underlying shelf) displays as
  `"NULL"`, not a sentinel month number.
- Reads the local calendar month relative to the shelf's current timezone.

## Parameters

`None`

## Returns

`Shelf`
    A new `Series`-kind (`Int64`) shelf, same length as the bound shelf,
    holding each row's calendar month.

## Errors

Raises `pluss::Error` when the shelf was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Extract the month from every row.

<!-- example: table/reference/shelf_timeline/month_1.cpp -->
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
  auto out = events.tl().month();
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
0  1
1  2
2  7
ptype: Series
```
<!-- /example -->

### Example 2

An error: a shelf without a value cannot be used.

<!-- example: table/reference/shelf_timeline/month_2.cpp -->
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
    auto out = bad.tl().month();
  } catch (const pluss::Error& e) {
    std::cout << "month: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
month: Shelf::tl: Shelf is undefined. It has no value: it was declared without one, or its value was moved to another variable. Give it a value before passing it.
```
<!-- /example -->

### Example 3

The same call on the entries in the opposite order.

<!-- example: table/reference/shelf_timeline/month_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto events = Shelf(pluss::make_timeline({"2024-07-06T14:00:00Z", "2024-02-29T23:45:00Z", "2024-01-31T09:15:30Z"}));
  auto out = events.tl().month();
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
0  7
1  2
2  1
ptype: Series
```
<!-- /example -->

## See Also

- [`ShelfTimelineAccessor::year`](year.md),
  [`ShelfTimelineAccessor::day`](day.md): the other calendar-date components.
- [`ShelfTimelineAccessor::month_start`](month_start.md),
  [`ShelfTimelineAccessor::month_end`](month_end.md): whether the row falls
  on its month's first/last day.
- [`ShelfTimelineAccessor::month_name`](month_name.md): the month as a text
  name instead of a number.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="minute.html">
    <span class="label">Previous</span>
    <span class="title">minute</span>
  </a>
  <a class="next-link" href="month_end.html">
    <span class="label">Next</span>
    <span class="title">month_end</span>
  </a>
</div>

