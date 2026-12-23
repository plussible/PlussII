<!-- pluss-hand-authored -->

# ShelfTimelineAccessor::tz

[Back to ShelfTimelineAccessor API Reference](../../shelf_timeline_accessor_api_reference)

## Signature

```cpp
Shelf ShelfTimelineAccessor::tz(std::string_view name) const
```

## What It Does

Replaces the bound shelf's *display* timezone with `name` — same length,
still `Timeline`-kind. **The underlying instant is unchanged** —
only the timezone used to compute local calendar fields (year/month/day/hour,
and box-table display) shifts.

- Every IANA zone name is accepted (for example `"Europe/Paris"`, `"Asia/Kolkata"`, `"Australia/Lord_Howe"`), with the offsets and daylight-saving rules the database holds for each year, past and future. Any other name throws.
- **`tz()` never changes the underlying instant** — it only relabels which
  timezone is used to interpret it for display and field extraction (like
  [`hour()`](hour.md)/[`year()`](year.md)). Use [`localize()`](localize.md) if
  the data is naive local wall-clock text that needs to be *anchored* to a
  real instant for the first time.
- `.tl()` requires the bound shelf to already be `Timeline`-kind —
  the accessor's constructor throws otherwise.
- A `NaT` row stays `NaT` regardless of `name`.

## Parameters

**name** (`std::string_view`)

The target timezone. Any IANA zone name, such as `"Europe/Paris"` or `"Asia/Kolkata"`, and `"UTC"` (also the empty string); names match without regard to letter case, and an unknown name throws.

## Returns

`Shelf`
    A new `Timeline`-kind shelf, same length as the bound
    shelf, with its display timezone switched to `name`.

## Errors

Raises `pluss::Error` when the shelf was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Relabel a UTC shelf to `"America/New_York"`.

<!-- example: table/reference/shelf_timeline/tz_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto events = Shelf(pluss::make_timeline({
      "2024-01-31T09:15:30Z",
      "2024-07-15T09:15:30Z",
  }));
  auto out = events.tl().tz("America/New_York");
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
0  2024-01-31 04:15:30
1  2024-07-15 05:15:30
ptype: Timeline
```
<!-- /example -->

### Example 2

Relabel back to `"UTC"` to confirm `tz()` is fully reversible.

<!-- example: table/reference/shelf_timeline/tz_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto events = Shelf(pluss::make_timeline({
      "2024-01-31T09:15:30Z",
      "2024-07-15T09:15:30Z",
  }));
  auto out = events.tl().tz("America/New_York");
  auto back_to_utc = out.tl().tz("UTC");
  std::cout << back_to_utc; std::cout << "\n";
  return 0;
}
```

Output

```text
0  2024-01-31 09:15:30
1  2024-07-15 09:15:30
ptype: Timeline
```
<!-- /example -->

### Example 3

Read the same instants in a half-hour zone, then pass a name that is in no zone database to see the call throw.

<!-- example: table/reference/shelf_timeline/tz_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto events = Shelf(pluss::make_timeline({"2024-01-31T09:15:30Z", "2024-07-15T09:15:30Z"}));

  // A real zone the database holds, with its half-hour offset.
  std::cout << events.tl().tz("Asia/Kolkata");

  // A name that is in no zone database.
  try {
    auto bad = events.tl().tz("Mars/Olympus_Mons");
  } catch (const pluss::Error& e) {
    std::string msg(e.message());
    std::cout << msg.substr(0, msg.find('\n')) << "\n";
  }
}
```

Output

```text
0  2024-01-31 14:45:30
1  2024-07-15 14:45:30
ptype: Timeline
Unknown timezone: Mars/Olympus_Mons (use an IANA name such as Europe/Paris or America/Edmonton)
```
<!-- /example -->

### Example 4

An error: a shelf without a value cannot be used.

<!-- example: table/reference/shelf_timeline/tz_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto events = Shelf(pluss::make_timeline({
      "2024-01-31T09:15:30Z",
      "2024-07-15T09:15:30Z",
  }));
  Shelf bad;
  try {
    auto out = bad.tl().tz("America/New_York");
  } catch (const pluss::Error& e) {
    std::cout << "tz: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
tz: Shelf::tl: Shelf is undefined. It has no value: it was declared without one, or its value was moved to another variable. Give it a value before passing it.
```
<!-- /example -->

## See Also

- [`ShelfTimelineAccessor::utc`](utc.md): shorthand for `tz("UTC")`.
- [`ShelfTimelineAccessor::localize`](localize.md): reinterprets naive ticks
  as local time in a timezone, shifting the underlying instant — fundamentally
  different from this method.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="time.html">
    <span class="label">Previous</span>
    <span class="title">time</span>
  </a>
  <a class="next-link" href="utc.html">
    <span class="label">Next</span>
    <span class="title">utc</span>
  </a>
</div>

