<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: f2b7949d5dfd -->

# AxelTimelineAccessor::period

[Back to AxelTimelineAccessor API Reference](../../axel_timeline_accessor_api_reference)

## Signature

```cpp
pluss::scribble::Axel pluss::scribble::AxelTimelineAccessor::period(std::string_view freq) const
```

## What It Does

Replaces each timestamp with the start of the period of a given size that contains it.

## Parameters

| Parameter | Meaning |
|---|---|
| `freq` | The period size as text. |

## Returns

An `Axel` of timelines at period starts.

## Errors

Raises `pluss::Error` when a track of the axel is not a timeline, and when the axel was declared without a value.

## Practical Examples

### Example 1

The start of the day.

<!-- example: scribble/reference/axel_timeline/period_1.cpp -->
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
  std::cout << data.tl().period("day").registry(0) << "\n";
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
when  | Timeline | 2      | [2024-01-31, 2024-02-29]
========================================================================================================================
```
<!-- /example -->

### Example 2

The start of the month.

<!-- example: scribble/reference/axel_timeline/period_2.cpp -->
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
  std::cout << data.tl().period("month").registry(0) << "\n";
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
when  | Timeline | 2      | [2024-01-01, 2024-02-01]
========================================================================================================================
```
<!-- /example -->

### Example 3

The start of the year.

<!-- example: scribble/reference/axel_timeline/period_3.cpp -->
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
  std::cout << data.tl().period("year").registry(0) << "\n";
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
when  | Timeline | 2      | [2024-01-01, 2024-01-01]
========================================================================================================================
```
<!-- /example -->

### Example 4

An error: a frequency that is not known.

<!-- example: scribble/reference/axel_timeline/period_4.cpp -->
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
    std::cout << data.tl().period("fortnight").registry(0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "period: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
period: Axel::tl().period_start: unsupported unit; expected year, month, day, hour, minute, or second
```
<!-- /example -->

### Example 5

An error: a track that is not a timeline.

<!-- example: scribble/reference/axel_timeline/period_5.cpp -->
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
    std::cout << data.tl().period("day").registry(0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "period: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
period: Axel::tl: slot kind must be Timeline
```
<!-- /example -->

### Example 6

An error: an axel declared without a value cannot be used.

<!-- example: scribble/reference/axel_timeline/period_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;

int main() {
  const Axel data;
  try {
    std::cout << data.tl().period("day").registry(0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "period: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
period: Axel: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`isnat`](isnat.md): a neighbour
- [`valid`](valid.md): a neighbour
- [`year`](year.md): a neighbour
- [`month`](month.md): a neighbour
- [`day`](day.md): a neighbour

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="month_start.html">
    <span class="label">Previous</span>
    <span class="title">month_start</span>
  </a>
  <a class="next-link" href="quarter.html">
    <span class="label">Next</span>
    <span class="title">quarter</span>
  </a>
</div>
