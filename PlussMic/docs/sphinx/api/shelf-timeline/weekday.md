<!-- pluss-hand-authored -->

# ShelfTimelineAccessor::weekday

[Back to ShelfTimelineAccessor API Reference](../../shelf_timeline_accessor_api_reference)

## Signature

```cpp
Shelf ShelfTimelineAccessor::weekday() const
```

## What It Does

Replaces the bound shelf with its day-of-week, as a numeric `Series`.
Encoding is `0 = Monday` through `6 = Sunday`.

- The encoding is Monday `0` through Sunday `6` — **not** Sunday-first
  convention some other libraries use.
- `.tl()` requires the bound shelf to already be `Timeline`-kind —
  the accessor's constructor throws otherwise.
- A `NaT` row (or one already null on the underlying shelf) displays as
  `"NULL"`.

## Parameters

`None`

## Returns

`Shelf`
    A new `Series`-kind (`Int64`) shelf, same length as the bound shelf,
    holding each row's day-of-week (`0`-`6`, Monday-first).

## Errors

Raises `pluss::Error` when the shelf was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Extract the day-of-week from every row.

<!-- example: table/reference/shelf_timeline/weekday_1.cpp -->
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
  auto out = events.tl().weekday();
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
0  2
1  3
2  5
ptype: Series
```
<!-- /example -->

### Example 2

An error: a shelf without a value cannot be used.

<!-- example: table/reference/shelf_timeline/weekday_2.cpp -->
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
    auto out = bad.tl().weekday();
  } catch (const pluss::Error& e) {
    std::cout << "weekday: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
weekday: Shelf::tl: Shelf is undefined. It has no value: it was declared without one, or its value was moved to another variable. Give it a value before passing it.
```
<!-- /example -->

### Example 3

The same call on the entries in the opposite order.

<!-- example: table/reference/shelf_timeline/weekday_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto events = Shelf(pluss::make_timeline({"2024-07-06T14:00:00Z", "2024-02-29T23:45:00Z", "2024-01-31T09:15:30Z"}));
  auto out = events.tl().weekday();
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
0  5
1  3
2  2
ptype: Series
```
<!-- /example -->

## See Also

- [`ShelfTimelineAccessor::weekday_name`](weekday_name.md): the same
  information as a text name instead of a number.
- [`ShelfTimelineAccessor::weekend`](weekend.md): whether the day falls on
  Saturday/Sunday.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="week.html">
    <span class="label">Previous</span>
    <span class="title">week</span>
  </a>
  <a class="next-link" href="weekday_name.html">
    <span class="label">Next</span>
    <span class="title">weekday_name</span>
  </a>
</div>

