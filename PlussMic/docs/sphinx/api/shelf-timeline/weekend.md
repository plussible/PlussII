<!-- pluss-hand-authored -->

# ShelfTimelineAccessor::weekend

[Back to ShelfTimelineAccessor API Reference](../../shelf_timeline_accessor_api_reference)

## Signature

```cpp
Shelf ShelfTimelineAccessor::weekend() const
```

## What It Does

Replaces the bound shelf with a boolean `Series` flagging whether each row
falls on Saturday or Sunday.

- `true` covers Saturday and Sunday only — there's no way to include Friday or
  exclude one of the two via this method; build a custom mask from
  [`weekday()`](weekday.md) if a different day set is needed.
- `.tl()` requires the bound shelf to already be `Timeline`-kind —
  the accessor's constructor throws otherwise.
- A `NaT` row (or one already null on the underlying shelf) displays as
  `"NULL"`, not `false`.

## Parameters

`None`

## Returns

`Shelf`
    A new `Bool`-typed `Series` shelf, same length as the bound shelf:
    `true` on Saturday/Sunday, `false` otherwise.

## Errors

Raises `pluss::Error` when the shelf was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Flag weekend rows.

<!-- example: table/reference/shelf_timeline/weekend_1.cpp -->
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
  auto out = events.tl().weekend();
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
0  false
1  true
2  false
ptype: Series
```
<!-- /example -->

### Example 2

An error: a shelf without a value cannot be used.

<!-- example: table/reference/shelf_timeline/weekend_2.cpp -->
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
    auto out = bad.tl().weekend();
  } catch (const pluss::Error& e) {
    std::cout << "weekend: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
weekend: Shelf::tl: Shelf is undefined. It has no value: it was declared without one, or its value was moved to another variable. Give it a value before passing it.
```
<!-- /example -->

### Example 3

The same call on the entries in the opposite order.

<!-- example: table/reference/shelf_timeline/weekend_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto events = Shelf(pluss::make_timeline({"2023-03-01T00:00:00Z", "2024-07-06T14:00:00Z", "2024-01-31T09:15:30Z"}));
  auto out = events.tl().weekend();
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
0  false
1  true
2  false
ptype: Series
```
<!-- /example -->

## See Also

- [`ShelfTimelineAccessor::weekday`](weekday.md): the underlying
  day-of-week number `weekend()` is derived from.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="weekday_name.html">
    <span class="label">Previous</span>
    <span class="title">weekday_name</span>
  </a>
  <a class="next-link" href="year.html">
    <span class="label">Next</span>
    <span class="title">year</span>
  </a>
</div>

