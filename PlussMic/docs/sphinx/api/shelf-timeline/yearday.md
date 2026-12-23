<!-- pluss-hand-authored -->

# ShelfTimelineAccessor::yearday

[Back to ShelfTimelineAccessor API Reference](../../shelf_timeline_accessor_api_reference)

## Signature

```cpp
Shelf ShelfTimelineAccessor::yearday() const
```

## What It Does

Replaces the bound shelf with its 1-based day-of-year (`1`-`366`), as a
numeric `Series`.

- 1-based: January 1st is day `1`, never `0`.
- `.tl()` requires the bound shelf to already be `Timeline`-kind —
  the accessor's constructor throws otherwise.
- A `NaT` row (or one already null on the underlying shelf) displays as
  `"NULL"`.

## Parameters

`None`

## Returns

`Shelf`
    A new `Series`-kind (`Int64`) shelf, same length as the bound shelf,
    holding each row's day-of-year.

## Errors

Raises `pluss::Error` when the shelf was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Extract the day-of-year from every row, including a leap-day and non-leap-year contrast.

<!-- example: table/reference/shelf_timeline/yearday_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto events = Shelf(pluss::make_timeline({
      "2024-02-29T23:45:00Z",
      "2024-07-06T14:00:00Z",
      "2023-03-01T00:00:00Z",
  }));
  auto out = events.tl().yearday();
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
0  60
1  188
2  60
ptype: Series
```
<!-- /example -->

### Example 2

An error: a shelf without a value cannot be used.

<!-- example: table/reference/shelf_timeline/yearday_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto events = Shelf(pluss::make_timeline({
      "2024-02-29T23:45:00Z",
      "2024-07-06T14:00:00Z",
      "2023-03-01T00:00:00Z",
  }));
  Shelf bad;
  try {
    auto out = bad.tl().yearday();
  } catch (const pluss::Error& e) {
    std::cout << "yearday: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
yearday: Shelf::tl: Shelf is undefined. It has no value: it was declared without one, or its value was moved to another variable. Give it a value before passing it.
```
<!-- /example -->

### Example 3

The same call on the entries in the opposite order.

<!-- example: table/reference/shelf_timeline/yearday_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto events = Shelf(pluss::make_timeline({"2023-03-01T00:00:00Z", "2024-07-06T14:00:00Z", "2024-02-29T23:45:00Z"}));
  auto out = events.tl().yearday();
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
0  60
1  188
2  60
ptype: Series
```
<!-- /example -->

## See Also

- [`ShelfTimelineAccessor::leap`](leap.md): whether the row's year is a leap
  year, which is exactly what shifts `yearday()` by one day after February.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="year.html">
    <span class="label">Previous</span>
    <span class="title">year</span>
  </a>
</div>

