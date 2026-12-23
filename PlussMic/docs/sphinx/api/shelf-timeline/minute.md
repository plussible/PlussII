<!-- pluss-hand-authored -->

# ShelfTimelineAccessor::minute

[Back to ShelfTimelineAccessor API Reference](../../shelf_timeline_accessor_api_reference)

## Signature

```cpp
Shelf ShelfTimelineAccessor::minute() const
```

## What It Does

Replaces the bound shelf with its minute-of-hour (`0`-`59`), as a numeric
`Series`.

- `.tl()` requires the bound shelf to already be `Timeline`-kind —
  the accessor's constructor throws otherwise.
- A `NaT` row (or one already null on the underlying shelf) displays as
  `"NULL"`.
- Reads the local minute relative to the shelf's current timezone.

## Parameters

`None`

## Returns

`Shelf`
    A new `Series`-kind (`Int64`) shelf, same length as the bound shelf,
    holding each row's minute-of-hour.

## Errors

Raises `pluss::Error` when the shelf was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Extract the minute from every row.

<!-- example: table/reference/shelf_timeline/minute_1.cpp -->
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
  auto out = events.tl().minute();
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
0  15
1  45
2  0
ptype: Series
```
<!-- /example -->

### Example 2

An error: a shelf without a value cannot be used.

<!-- example: table/reference/shelf_timeline/minute_2.cpp -->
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
    auto out = bad.tl().minute();
  } catch (const pluss::Error& e) {
    std::cout << "minute: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
minute: Shelf::tl: Shelf is undefined. It has no value: it was declared without one, or its value was moved to another variable. Give it a value before passing it.
```
<!-- /example -->

### Example 3

The same call on the entries in the opposite order.

<!-- example: table/reference/shelf_timeline/minute_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto events = Shelf(pluss::make_timeline({"2024-07-06T14:00:00Z", "2024-02-29T23:45:00Z", "2024-01-31T09:15:30Z"}));
  auto out = events.tl().minute();
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
0  0
1  45
2  15
ptype: Series
```
<!-- /example -->

## See Also

- [`ShelfTimelineAccessor::hour`](hour.md),
  [`ShelfTimelineAccessor::second`](second.md): the neighboring clock-time
  components.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="localize.html">
    <span class="label">Previous</span>
    <span class="title">localize</span>
  </a>
  <a class="next-link" href="month.html">
    <span class="label">Next</span>
    <span class="title">month</span>
  </a>
</div>

