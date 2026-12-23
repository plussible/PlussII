<!-- pluss-hand-authored -->

# ShelfTimelineAccessor::weekday_name

[Back to ShelfTimelineAccessor API Reference](../../shelf_timeline_accessor_api_reference)

## Signature

```cpp
Shelf ShelfTimelineAccessor::weekday_name() const
```

## What It Does

Replaces the bound shelf with its full English weekday name, as a `Note`
(text) `Series`.

- Always the full English name (`"Monday"`, not `"Mon"`); use
  [`fmt("%a")`](fmt.md) for the abbreviated three-letter form.
- `.tl()` requires the bound shelf to already be `Timeline`-kind —
  the accessor's constructor throws otherwise.
- A `NaT` row (or one already null on the underlying shelf) displays as
  `"NULL"`, not a text placeholder like `"NaT"`.

## Parameters

`None`

## Returns

`Shelf`
    A new `Note`-kind shelf, same length as the bound shelf, holding each
    row's full weekday name (`"Monday"`-`"Sunday"`).

## Errors

Raises `pluss::Error` when the shelf was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Extract the weekday name from every row.

<!-- example: table/reference/shelf_timeline/weekday_name_1.cpp -->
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
  auto out = events.tl().weekday_name();
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
0  Wednesday
1  Thursday
2  Saturday
ptype: Note
```
<!-- /example -->

### Example 2

An error: a shelf without a value cannot be used.

<!-- example: table/reference/shelf_timeline/weekday_name_2.cpp -->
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
    auto out = bad.tl().weekday_name();
  } catch (const pluss::Error& e) {
    std::cout << "weekday_name: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
weekday_name: Shelf::tl: Shelf is undefined. It has no value: it was declared without one, or its value was moved to another variable. Give it a value before passing it.
```
<!-- /example -->

### Example 3

The same call on the entries in the opposite order.

<!-- example: table/reference/shelf_timeline/weekday_name_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto events = Shelf(pluss::make_timeline({"2024-07-06T14:00:00Z", "2024-02-29T23:45:00Z", "2024-01-31T09:15:30Z"}));
  auto out = events.tl().weekday_name();
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
0  Saturday
1  Thursday
2  Wednesday
ptype: Note
```
<!-- /example -->

## See Also

- [`ShelfTimelineAccessor::weekday`](weekday.md): the same information as a
  `0`-`6` number instead of a name.
- [`ShelfTimelineAccessor::month_name`](month_name.md): the equivalent for
  months.
- [`ShelfTimelineAccessor::fmt`](fmt.md): build any other text representation
  via a custom pattern.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="weekday.html">
    <span class="label">Previous</span>
    <span class="title">weekday</span>
  </a>
  <a class="next-link" href="weekend.html">
    <span class="label">Next</span>
    <span class="title">weekend</span>
  </a>
</div>

