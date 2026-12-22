<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 86fff0c9a6ed -->

# AxelTimelineAccessor::floor

[Back to AxelTimelineAccessor API Reference](../../axel_timeline_accessor_api_reference)

## Signature

```cpp
pluss::scribble::Axel pluss::scribble::AxelTimelineAccessor::floor(std::string_view unit) const
```

## What It Does

Rounds each timestamp down to the start of its unit. The tracks stay timelines.

## Parameters

| Parameter | Meaning |
|---|---|
| `unit` | The size of the boundary, as text: `"S"` (second), `"min"`, `"H"` (hour) or `"D"` (day); the long names `"hour"` and `"day"` are read too. |

## Returns

An `Axel` of timelines on unit boundaries.

## Errors

Raises `pluss::Error` when a track of the axel is not a timeline, and when the axel was declared without a value.

## Practical Examples

### Example 1

To the hour.

<!-- example: scribble/reference/axel_timeline/floor_1.cpp -->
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
  std::cout << data.tl().floor("hour").registry(0) << "\n";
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
when  | Timeline | 2      | [2024-01-31 09:00:00, 2024-02-29 23:00:00]
========================================================================================================================
```
<!-- /example -->

### Example 2

To the day.

<!-- example: scribble/reference/axel_timeline/floor_2.cpp -->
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
  std::cout << data.tl().floor("day").registry(0) << "\n";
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

### Example 3

To the minute.

<!-- example: scribble/reference/axel_timeline/floor_3.cpp -->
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
  std::cout << data.tl().floor("min").registry(0) << "\n";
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
when  | Timeline | 2      | [2024-01-31 09:15:00, 2024-02-29 23:45:00]
========================================================================================================================
```
<!-- /example -->

### Example 4

An error: a unit that is not known.

<!-- example: scribble/reference/axel_timeline/floor_4.cpp -->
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
    std::cout << data.tl().floor("fortnight").registry(0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "floor: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
floor: Axel::tl(): unsupported unit (expected S/min/H/D)
```
<!-- /example -->

### Example 5

An error: a track that is not a timeline.

<!-- example: scribble/reference/axel_timeline/floor_5.cpp -->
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
    std::cout << data.tl().floor("day").registry(0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "floor: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
floor: Axel::tl: slot kind must be Timeline
```
<!-- /example -->

### Example 6

An error: an axel declared without a value cannot be used.

<!-- example: scribble/reference/axel_timeline/floor_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;

int main() {
  const Axel data;
  try {
    std::cout << data.tl().floor("day").registry(0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "floor: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
floor: Axel: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`isnat`](isnat.md): a neighbour
- [`valid`](valid.md): a neighbour
- [`year`](year.md): a neighbour
- [`month`](month.md): a neighbour
- [`day`](day.md): a neighbour

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="epoch.html">
    <span class="label">Previous</span>
    <span class="title">epoch</span>
  </a>
  <a class="next-link" href="fmt.html">
    <span class="label">Next</span>
    <span class="title">fmt</span>
  </a>
</div>
