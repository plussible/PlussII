<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 940d6851b8aa -->

# Slot::tl

[Back to Slot API Reference](../../slot_api_reference)

## Signature

```cpp
pluss::scribble::SlotTimelineAccessor pluss::scribble::Slot::tl() const
pluss::scribble::SlotTimelineAccessor pluss::scribble::Slot::tl(const Policy::Kinds& kinds) const
```

## What It Does

Opens the calendar accessor: parts of a date, rounding, formatting and time zones, applied to each value.

## Parameters

| Parameter | Meaning |
|---|---|
| `kinds` | Which cells of a mixed slot to work on, for example `pluss::scribble::Policy::series_only`. Without it a mixed slot raises. |

## Returns

A `pluss::scribble::SlotTimelineAccessor`.

## Errors

Raises `pluss::Error` when the values are not times.

## Practical Examples

### Example 1

Parts of each date.

<!-- example: scribble/reference/slot/tl_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_timeline({"2025-01-01", "2025-06-15"}));
  std::cout << data.tl().year() << "\n";
  std::cout << data.tl().month() << "\n";
  return 0;
}
```

Output

```text
0  2025
1  2025
ptype: Series

0  1
1  6
ptype: Series
```
<!-- /example -->

### Example 2

Names and positions in the week.

<!-- example: scribble/reference/slot/tl_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_timeline({"2025-01-01", "2025-06-15"}));
  std::cout << data.tl().weekday_name() << "\n";
  return 0;
}
```

Output

```text
0  Wednesday
1  Sunday
ptype: Note
```
<!-- /example -->

### Example 3

Test whether a date starts its month.

<!-- example: scribble/reference/slot/tl_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_timeline({"2025-01-01", "2025-06-15"}));
  std::cout << data.tl().month_start() << "\n";
  return 0;
}
```

Output

```text
0  true
1  false
ptype: Series
```
<!-- /example -->

### Example 4

On a mixed slot, say which kind to work on.

<!-- example: scribble/reference/slot/tl_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot::mix({pluss::make_timeline({"2025-06-15"}), "fig"});
  std::cout << data.tl(pluss::scribble::Policy::timeline_only).year() << "\n";
  return 0;
}
```

Output

```text
0  2025
1  NULL
ptype: Series
```
<!-- /example -->

### Example 5

An error: calendar operations need times.

<!-- example: scribble/reference/slot/tl_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  try {
    std::cout << data.tl().year() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "tl: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
tl: Slot::tl: slot kind must be Timeline
```
<!-- /example -->

## See Also

- [`cast`](cast.md): read text as times
- [`ts`](ts.md): operations along a series

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="take.html">
    <span class="label">Previous</span>
    <span class="title">take</span>
  </a>
  <a class="next-link" href="to_json.html">
    <span class="label">Next</span>
    <span class="title">to_json</span>
  </a>
</div>
