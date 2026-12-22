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

## Parameters

**name** (`std::string_view`)

The target timezone. Any IANA zone name, such as `"Europe/Paris"` or `"Asia/Kolkata"`, and `"UTC"` (also the empty string); names match without regard to letter case, and an unknown name throws.

## Returns

`Shelf`
    A new `Timeline`-kind shelf, same length as the bound
    shelf, with its display timezone switched to `name`.

## Examples

Example 1. Relabel a UTC shelf to `"America/New_York"`.

```cpp
using namespace pluss::table;

auto events = Shelf(pluss::make_timeline({
    "2024-01-31T09:15:30Z",
    "2024-07-15T09:15:30Z",
}));
auto out = events.tl().tz("America/New_York");
std::cout << out;
```

### Output

```text
0  2024-01-31 04:15:30
1  2024-07-15 05:15:30

ptype: Timeline
```

Both rows are the *same instants* as before — only their displayed local wall
time changes: `-5:00` in January (Eastern Standard Time) and `-4:00` in July
(Eastern Daylight Time).

Example 2. Relabel back to `"UTC"` to confirm `tz()` is fully reversible.

```cpp
auto back_to_utc = out.tl().tz("UTC");
std::cout << back_to_utc;
```

### Output

```text
0  2024-01-31 09:15:30
1  2024-07-15 09:15:30

ptype: Timeline
```

Relabeling to `America/New_York` and then straight back to `UTC` reproduces
the exact original display — confirming no instant was ever altered along the
way, only the lens used to read it.

Example 3. Read the same instants in a half-hour zone, then pass a name that is in no zone database to see the call throw.

<!-- example: kindle/reference/shelf_timeline/tz_3.cpp -->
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

`"Asia/Kolkata"` is read from the zone database, which holds every IANA zone and its history; a name that is in no database is refused with the message above.

## Notes

- Every IANA zone name is accepted (for example `"Europe/Paris"`, `"Asia/Kolkata"`, `"Australia/Lord_Howe"`), with the offsets and daylight-saving rules the database holds for each year, past and future. Any other name throws.
- **`tz()` never changes the underlying instant** — it only relabels which
  timezone is used to interpret it for display and field extraction (like
  [`hour()`](hour.md)/[`year()`](year.md)). Use [`localize()`](localize.md) if
  the data is naive local wall-clock text that needs to be *anchored* to a
  real instant for the first time.
- `.tl()` requires the bound shelf to already be `Timeline`-kind —
  the accessor's constructor throws otherwise.
- A `NaT` row stays `NaT` regardless of `name`.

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
