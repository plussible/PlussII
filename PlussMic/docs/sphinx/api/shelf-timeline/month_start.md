<!-- pluss-hand-authored -->

# ShelfTimelineAccessor::month_start

[Back to ShelfTimelineAccessor API Reference](../../shelf_timeline_accessor_api_reference)

## Signature

```cpp
Shelf ShelfTimelineAccessor::month_start() const
```

## What It Does

Replaces the bound shelf with a boolean `Series` flagging whether each row
falls on the first day of its month.

- Only checks day-of-month `== 1` — the time-of-day portion (if any) doesn't
  affect the result.
- `.tl()` requires the bound shelf to already be `Timeline`-kind —
  the accessor's constructor throws otherwise.
- A `NaT` row (or one already null on the underlying shelf) displays as
  `"NULL"`, not `false`.

## Parameters

`None`

## Returns

`Shelf`
    A new `Bool`-typed `Series` shelf, same length as the bound shelf:
    `true` when the day-of-month is `1`, `false` otherwise.

## Errors

Raises `pluss::Error` when the shelf was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Flag month-start rows.

<!-- example: table/reference/shelf_timeline/month_start_1.cpp -->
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
  auto out = events.tl().month_start();
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
0  false
1  false
2  true
ptype: Series
```
<!-- /example -->

### Example 2

An error: a shelf without a value cannot be used.

<!-- example: table/reference/shelf_timeline/month_start_2.cpp -->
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
    auto out = bad.tl().month_start();
  } catch (const pluss::Error& e) {
    std::cout << "month_start: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
month_start: Shelf::tl: Shelf is undefined. It has no value: it was declared without one, or its value was moved to another variable. Give it a value before passing it.
```
<!-- /example -->

### Example 3

The same call on the entries in the opposite order.

<!-- example: table/reference/shelf_timeline/month_start_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto events = Shelf(pluss::make_timeline({"2023-03-01T00:00:00Z", "2024-07-06T14:00:00Z", "2024-01-31T09:15:30Z"}));
  auto out = events.tl().month_start();
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
0  true
1  false
2  false
ptype: Series
```
<!-- /example -->

## See Also

- [`ShelfTimelineAccessor::month_end`](month_end.md): the mirror-image check
  for the last day of the month.
- [`ShelfTimelineAccessor::period`](period.md): truncate every row to its
  month start instead of just flagging it.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="month_name.html">
    <span class="label">Previous</span>
    <span class="title">month_name</span>
  </a>
  <a class="next-link" href="period.html">
    <span class="label">Next</span>
    <span class="title">period</span>
  </a>
</div>

