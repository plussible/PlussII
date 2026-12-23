<!-- pluss-hand-authored -->

# ShelfTimelineAccessor::quarter

[Back to ShelfTimelineAccessor API Reference](../../shelf_timeline_accessor_api_reference)

## Signature

```cpp
Shelf ShelfTimelineAccessor::quarter() const
```

## What It Does

Replaces the bound shelf with its calendar quarter (`1`-`4`), as a numeric
`Series`.

- `.tl()` requires the bound shelf to already be `Timeline`-kind —
  the accessor's constructor throws otherwise.
- A `NaT` row (or one already null on the underlying shelf) displays as
  `"NULL"`.
- Calendar quarters only (`Jan-Mar`, `Apr-Jun`, `Jul-Sep`, `Oct-Dec`) — there's
  no fiscal-quarter offset parameter.

## Parameters

`None`

## Returns

`Shelf`
    A new `Series`-kind (`Int64`) shelf, same length as the bound shelf,
    holding each row's quarter.

## Errors

Raises `pluss::Error` when the shelf was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Extract the quarter from every row.

<!-- example: table/reference/shelf_timeline/quarter_1.cpp -->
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
  auto out = events.tl().quarter();
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
0  1
1  3
2  1
ptype: Series
```
<!-- /example -->

### Example 2

An error: a shelf without a value cannot be used.

<!-- example: table/reference/shelf_timeline/quarter_2.cpp -->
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
    auto out = bad.tl().quarter();
  } catch (const pluss::Error& e) {
    std::cout << "quarter: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
quarter: Shelf::tl: Shelf is undefined. It has no value: it was declared without one, or its value was moved to another variable. Give it a value before passing it.
```
<!-- /example -->

### Example 3

The same call on the entries in the opposite order.

<!-- example: table/reference/shelf_timeline/quarter_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto events = Shelf(pluss::make_timeline({"2023-03-01T00:00:00Z", "2024-07-06T14:00:00Z", "2024-01-31T09:15:30Z"}));
  auto out = events.tl().quarter();
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
0  1
1  3
2  1
ptype: Series
```
<!-- /example -->

## See Also

- [`ShelfTimelineAccessor::month`](month.md): the underlying month
  `quarter()` is derived from.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="period.html">
    <span class="label">Previous</span>
    <span class="title">period</span>
  </a>
  <a class="next-link" href="round.html">
    <span class="label">Next</span>
    <span class="title">round</span>
  </a>
</div>

