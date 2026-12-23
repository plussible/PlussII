<!-- pluss-hand-authored -->

# ShelfTimelineAccessor::utc

[Back to ShelfTimelineAccessor API Reference](../../shelf_timeline_accessor_api_reference)

## Signature

```cpp
Shelf ShelfTimelineAccessor::utc() const
```

## What It Does

Replaces the bound shelf's display timezone with `"UTC"` — same length,
still `Timeline`-kind. Exactly equivalent to [`tz("UTC")`](tz.md);
like `tz()`, the underlying instant never changes, only the timezone used to
display it and compute local calendar fields.

- Purely a display-timezone relabel — the underlying instant is unchanged, so
  chaining `.tz(name).utc()` always round-trips back to the original
  displayed values.
- `.tl()` requires the bound shelf to already be `Timeline`-kind —
  the accessor's constructor throws otherwise.
- A `NaT` row stays `NaT`.

## Parameters

`None`

## Returns

`Shelf`
    A new `Timeline`-kind shelf, same length as the bound
    shelf, with its display timezone switched to `"UTC"`.

## Practical Examples

### Example 1

Convert an `"America/New_York"`-labeled shelf back to UTC display.

<!-- example: table/reference/shelf_timeline/utc_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto events = Shelf(pluss::make_timeline({
      "2024-01-31T09:15:30Z",
      "2024-07-15T09:15:30Z",
  }));
  auto ny = events.tl().tz("America/New_York");
  std::cout << ny; std::cout << "\n";

  auto out = ny.tl().utc();
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
0  2024-01-31 04:15:30
1  2024-07-15 05:15:30
ptype: Timeline

0  2024-01-31 09:15:30
1  2024-07-15 09:15:30
ptype: Timeline
```
<!-- /example -->

### Example 2

The same call on the entries in the opposite order.

<!-- example: table/reference/shelf_timeline/utc_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto events = Shelf(pluss::make_timeline({"2024-07-15T09:15:30Z", "2024-01-31T09:15:30Z"}));
  auto ny = events.tl().tz("America/New_York");
  std::cout << ny; std::cout << "\n";

  auto out = ny.tl().utc();
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
0  2024-07-15 05:15:30
1  2024-01-31 04:15:30
ptype: Timeline

0  2024-07-15 09:15:30
1  2024-01-31 09:15:30
ptype: Timeline
```
<!-- /example -->

### Example 3

The same call with the first entry moved to the end.

<!-- example: table/reference/shelf_timeline/utc_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto events = Shelf(pluss::make_timeline({"2024-07-15T09:15:30Z", "2024-01-31T09:15:30Z"}));
  auto ny = events.tl().tz("America/New_York");
  std::cout << ny; std::cout << "\n";

  auto out = ny.tl().utc();
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
0  2024-07-15 05:15:30
1  2024-01-31 04:15:30
ptype: Timeline

0  2024-07-15 09:15:30
1  2024-01-31 09:15:30
ptype: Timeline
```
<!-- /example -->

## See Also

- [`ShelfTimelineAccessor::tz`](tz.md): the general form this method is a
  fixed `"UTC"` shorthand for.
- [`ShelfTimelineAccessor::localize`](localize.md): the operation that
  actually changes the underlying instant, unlike this method.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="tz.html">
    <span class="label">Previous</span>
    <span class="title">tz</span>
  </a>
  <a class="next-link" href="valid.html">
    <span class="label">Next</span>
    <span class="title">valid</span>
  </a>
</div>

