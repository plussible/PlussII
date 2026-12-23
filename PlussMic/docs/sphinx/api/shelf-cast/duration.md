<!-- pluss-hand-authored -->

# ShelfCastAccessor::duration

[Back to ShelfCastAccessor API Reference](../../shelf_cast_accessor_api_reference)

## Signature

```cpp
Shelf ShelfCastAccessor::duration() const
```

## What It Does

Converts the bound shelf to a `Duration`-kind shelf: elapsed time stored as signed nanoseconds. Which
conversions are accepted is deliberately narrow, because a count of nanoseconds is only meaningful when it
is exact:

- a `Duration` shelf is returned unchanged;
- a `Series` shelf must have the `Int64` dtype, and each value is read as signed nanoseconds;
- a `Note` shelf must hold exact signed nanoseconds written as decimal text, or ISO 8601 duration text such as `PT1S`, `-PT1M30S` or `P2DT3H` (the form a duration prints as). Abbreviated units such as `1s`, and years and months, are refused.

Calling `duration()` on a `Timeline` shelf throws, because a timestamp is a point in time, not an elapsed
length. `ShelfCastOptions::format` is not accepted here and throws if it is set.

- The Series dtype is checked, not converted: cast a floating-point series to `Int64` first (with
  [`Shelf::astype`](../shelf/astype.md)) if its values are whole nanoseconds.
- `NULL` rows stay `NULL` and are never parsed.

## Parameters

`None`

## Returns

`Shelf`
    A new `Duration`-kind shelf with the same length and the same `NULL` positions as the bound shelf.

## Errors

Raises `pluss::Error` when the shelf was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Read an `Int64` series as signed nanoseconds.

<!-- example: table/reference/shelf_cast/duration_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto ticks = Shelf(pluss::make_series(std::vector<std::int64_t>{1500000000, 60000000000}, {2}));

  std::cout << ticks.cast().duration();
  return 0;
}
```

Output

```text
0  PT1.5S
1  PT1M
ptype: Duration
```
<!-- /example -->

### Example 2

Read decimal nanosecond text, including a negative value.

<!-- example: table/reference/shelf_cast/duration_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto text = Shelf(pluss::make_note({"1500000000", "-250"}));

  std::cout << text.cast().duration();
  return 0;
}
```

Output

```text
0  PT1.5S
1  -PT0.00000025S
ptype: Duration
```
<!-- /example -->

### Example 3

Text that is not an exact nanosecond count throws by default. With `invalid = ParseInvalid::Null` the bad row becomes `NULL` instead.

<!-- example: table/reference/shelf_cast/duration_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto messy = Shelf(pluss::make_note({"1500000000", "soon"}));

  try {
    auto out = messy.cast().duration();
  } catch (const pluss::Error& e) {
    std::cout << e.message() << "\n";
  }

  ShelfCastOptions null_on_invalid;
  null_on_invalid.invalid = ParseInvalid::Null;
  std::cout << messy.cast(null_on_invalid).duration();
  return 0;
}
```

Output

```text
Shelf::cast(Duration): could not parse exact signed nanoseconds from 'soon'
0  PT1.5S
1  NULL
ptype: Duration
```
<!-- /example -->

### Example 4

A series that is not `Int64`, and a `format`, are both refused.

<!-- example: table/reference/shelf_cast/duration_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  try {
    auto out = Shelf(pluss::make_series({1.5, 2.5})).cast().duration();
  } catch (const pluss::Error& e) {
    std::cout << e.message() << "\n";
  }

  ShelfCastOptions with_format;
  with_format.format = "%S";
  try {
    auto out = Shelf(pluss::make_note({"1"})).cast(with_format).duration();
  } catch (const pluss::Error& e) {
    std::cout << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
Shelf::cast(Duration): Series source must have Int64 dtype
Shelf::cast(Duration): format is not accepted; text must contain exact signed nanoseconds
```
<!-- /example -->

### Example 5

An error: a shelf without a value cannot be used.

<!-- example: table/reference/shelf_cast/duration_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto ticks = Shelf(pluss::make_series(std::vector<std::int64_t>{1500000000, 60000000000}, {2}));
  Shelf bad;
  try {
    std::cout << bad.cast().duration();
  } catch (const pluss::Error& e) {
    std::cout << "duration: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
duration: Shelf: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`Shelf::cast`](../shelf/cast.md): enters the accessor and supplies the `ShelfCastOptions`.
- [`ShelfCastAccessor::series`](series.md): the reverse direction, `Duration` to nanosecond integers.
- [`ShelfCastAccessor::timeline`](timeline.md): the point-in-time target.

<div class="pluss-inline-prev-next">
  <a class="next-link" href="note.html">
    <span class="label">Next</span>
    <span class="title">note</span>
  </a>
</div>

