<!-- pluss-hand-authored -->

# ShelfTimelineAccessor::ceil

[Back to ShelfTimelineAccessor API Reference](../../shelf_timeline_accessor_api_reference)

## Signature

```cpp
Shelf ShelfTimelineAccessor::ceil(std::string_view unit) const
```

## What It Does

Rounds every row of the bound shelf *up* to the nearest `unit` boundary, in
local wall time — same length, still `Timeline`-kind.

- A row that already sits exactly on a `unit` boundary is left unchanged (not
  advanced to the *next* boundary).
- Ceiling happens in **local wall time** (per the shelf's current timezone),
  then maps back.
- `unit` cannot be empty, and only accepts the fixed clock units listed above.
- `.tl()` requires the bound shelf to already be `Timeline`-kind —
  the accessor's constructor throws otherwise.
- A `NaT` row stays `NaT` (displays as `"NULL"`) regardless of `unit`.

## Parameters

**unit** (`std::string_view`)

One of `"S"`/`"s"`/`"sec"`/`"second"` (second), `"min"`/`"m"`/`"minute"`
(minute), `"H"`/`"h"`/`"hour"` (hour), or `"D"`/`"d"`/`"day"` (day). Cannot be
empty.

## Returns

`Shelf`
    A new `Timeline`-kind shelf, same length as the bound shelf,
    ceiled to `unit`.

## Errors

Raises `pluss::Error` when the shelf was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Ceil every row to the nearest hour.

<!-- example: table/reference/shelf_timeline/ceil_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto events = Shelf(pluss::make_timeline({
      "2024-06-01T09:47:12Z",
      "2024-06-01T14:05:00Z",
  }));
  auto out = events.tl().ceil("H");
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
0  2024-06-01 10:00:00
1  2024-06-01 15:00:00
ptype: Timeline
```
<!-- /example -->

### Example 2

A row already exactly on a boundary is left unchanged, not advanced further.

<!-- example: table/reference/shelf_timeline/ceil_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto exact = Shelf(pluss::make_timeline({"2024-06-01T14:05:01.000000000Z"}));
  auto out2 = exact.tl().ceil("S");
  std::cout << out2; std::cout << "\n";
  return 0;
}
```

Output

```text
0  2024-06-01 14:05:01
ptype: Timeline
```
<!-- /example -->

### Example 3

An unsupported unit throws.

<!-- example: table/reference/shelf_timeline/ceil_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto events = Shelf(pluss::make_timeline({
      "2024-06-01T09:47:12Z",
      "2024-06-01T14:05:00Z",
  }));
  try {
    auto bad = events.tl().ceil("week");
  } catch (const pluss::Error& e) {
    std::string msg(e.message());
    std::cout << msg.substr(0, msg.find('\n')) << "\n";
  }
  return 0;
}
```

Output

```text
Timeline: unsupported unit (expected S/min/H/D)
```
<!-- /example -->

### Example 4

An error: a shelf without a value cannot be used.

<!-- example: table/reference/shelf_timeline/ceil_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto events = Shelf(pluss::make_timeline({
      "2024-06-01T09:47:12Z",
      "2024-06-01T14:05:00Z",
  }));
  Shelf bad;
  try {
    auto out = bad.tl().ceil("H");
  } catch (const pluss::Error& e) {
    std::cout << "ceil: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
ceil: Shelf::tl: Shelf is undefined. It has no value: it was declared without one, or its value was moved to another variable. Give it a value before passing it.
```
<!-- /example -->

## See Also

- [`ShelfTimelineAccessor::floor`](floor.md),
  [`ShelfTimelineAccessor::round`](round.md): round down, or to the nearest
  boundary, instead of always up.

<div class="pluss-inline-prev-next">
  <a class="next-link" href="date.html">
    <span class="label">Next</span>
    <span class="title">date</span>
  </a>
</div>

