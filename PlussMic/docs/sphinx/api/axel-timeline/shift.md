<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 830e8779fa90 -->

# AxelTimelineAccessor::shift

[Back to AxelTimelineAccessor API Reference](../../axel_timeline_accessor_api_reference)

## Signature

```cpp
pluss::scribble::Axel pluss::scribble::AxelTimelineAccessor::shift(std::int64_t periods, std::string_view freq) const
```

## What It Does

Moves each timestamp forward by `periods` of a frequency, or back when `periods` is negative. Month and year steps follow the calendar.

## Parameters

| Parameter | Meaning |
|---|---|
| `periods` | How many steps; negative moves back. |
| `freq` | The step size as text such as `"hour"`, `"day"`, `"month"`, `"year"`. |

## Returns

An `Axel` of shifted timelines.

## Errors

Raises `pluss::Error` when a track of the axel is not a timeline, and when the axel was declared without a value.

## Practical Examples

### Example 1

A day later.

<!-- example: scribble/reference/axel_timeline/shift_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;
using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Axel({
      Registry({{"when", Slot(pluss::make_timeline({"2024-01-31T09:15:30Z", "2024-02-29T23:45:00Z"}))}}),
      Registry({{"when", Slot(pluss::make_timeline({"2025-03-01T00:00:00Z", "2025-12-31T12:00:00Z"}))}}),
  });
  std::cout << data.tl().shift(1, "day").registry(0) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=1
states=2
------------------------------------------------------------------------------------------------------------------------
track | ptype    | states | preview
------------------------------------------------------------------------------------------------------------------------
when  | Timeline | 2      | [2024-02-01 09:15:30, 2024-03-01 23:45:00]
========================================================================================================================
```
<!-- /example -->

### Example 2

Two months earlier.

<!-- example: scribble/reference/axel_timeline/shift_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;
using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Axel({
      Registry({{"when", Slot(pluss::make_timeline({"2024-01-31T09:15:30Z", "2024-02-29T23:45:00Z"}))}}),
      Registry({{"when", Slot(pluss::make_timeline({"2025-03-01T00:00:00Z", "2025-12-31T12:00:00Z"}))}}),
  });
  std::cout << data.tl().shift(-2, "month").registry(0) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=1
states=2
------------------------------------------------------------------------------------------------------------------------
track | ptype    | states | preview
------------------------------------------------------------------------------------------------------------------------
when  | Timeline | 2      | [2023-11-30 09:15:30, 2023-12-29 23:45:00]
========================================================================================================================
```
<!-- /example -->

### Example 3

A year later: 29 February clamps to the end of the month.

<!-- example: scribble/reference/axel_timeline/shift_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;
using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Axel({
      Registry({{"when", Slot(pluss::make_timeline({"2024-01-31T09:15:30Z", "2024-02-29T23:45:00Z"}))}}),
      Registry({{"when", Slot(pluss::make_timeline({"2025-03-01T00:00:00Z", "2025-12-31T12:00:00Z"}))}}),
  });
  std::cout << data.tl().shift(1, "year").registry(0) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=1
states=2
------------------------------------------------------------------------------------------------------------------------
track | ptype    | states | preview
------------------------------------------------------------------------------------------------------------------------
when  | Timeline | 2      | [2025-01-31 09:15:30, 2025-02-28 23:45:00]
========================================================================================================================
```
<!-- /example -->

### Example 4

An error: a frequency that is not known.

<!-- example: scribble/reference/axel_timeline/shift_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;
using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Axel({
      Registry({{"when", Slot(pluss::make_timeline({"2024-01-31T09:15:30Z", "2024-02-29T23:45:00Z"}))}}),
      Registry({{"when", Slot(pluss::make_timeline({"2025-03-01T00:00:00Z", "2025-12-31T12:00:00Z"}))}}),
  });
  try {
    std::cout << data.tl().shift(1, "fortnight").registry(0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "shift: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
shift: Axel::tl().shift: unsupported frequency
```
<!-- /example -->

### Example 5

An error: a track that is not a timeline.

<!-- example: scribble/reference/axel_timeline/shift_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;
using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Axel({
      Registry({{"when", Slot(pluss::make_timeline({"2024-01-31T09:15:30Z", "2024-02-29T23:45:00Z"}))}, {"score", Slot(pluss::make_series({1.0, 2.0}))}}),
  });
  try {
    std::cout << data.tl().shift(1, "day").registry(0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "shift: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
shift: Axel::tl: slot kind must be Timeline
```
<!-- /example -->

### Example 6

An error: an axel declared without a value cannot be used.

<!-- example: scribble/reference/axel_timeline/shift_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;

int main() {
  const Axel data;
  try {
    std::cout << data.tl().shift(1, "day").registry(0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "shift: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
shift: Axel: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`isnat`](isnat.md): a neighbour
- [`valid`](valid.md): a neighbour
- [`year`](year.md): a neighbour
- [`month`](month.md): a neighbour
- [`day`](day.md): a neighbour

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="second.html">
    <span class="label">Previous</span>
    <span class="title">second</span>
  </a>
  <a class="next-link" href="time.html">
    <span class="label">Next</span>
    <span class="title">time</span>
  </a>
</div>
