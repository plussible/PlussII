<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: d3332381d67c -->

# AxelTimelineAccessor::localize

[Back to AxelTimelineAccessor API Reference](../../axel_timeline_accessor_api_reference)

## Signature

```cpp
pluss::scribble::Axel pluss::scribble::AxelTimelineAccessor::localize(const pluss::table::TimelineLocalizeOptions& options = {}) const
```

## What It Does

Reads the clock of each timestamp as local time in a zone and turns it into the true instant. Unlike [`tz`](tz.md), this changes the instant.

## Parameters

| Parameter | Meaning |
|---|---|
| `options` | A `TimelineLocalizeOptions`; its fields are listed below. |

### TimelineLocalizeOptions fields

| Field | Type | Default | Effect and when to change it |
|---|---|---|---|
| `tz` | `std::string` | `"UTC"` | The zone whose local clock the readings are taken in; one of the four recognised names. |
| `fold` | `int` | `0` | 0 or 1: which reading of a repeated hour (clocks going back) is meant. |
| `nonexistent` | `std::string` | `"raise"` | `"raise"` refuses a reading that does not exist (clocks going forward); `"shift_forward"` moves it past the gap. |

## Returns

An `Axel` of timelines at the instants the local readings stand for.

## Errors

Raises `pluss::Error` when a track of the axel is not a timeline, and when the axel was declared without a value.

## Practical Examples

### Example 1

Read the clock as New York time.

<!-- example: scribble/reference/axel_timeline/localize_1.cpp -->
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
  pluss::table::TimelineLocalizeOptions options;
  options.tz = "America/New_York";
  std::cout << data.tl().localize(options).registry(0) << "\n";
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
when  | Timeline | 2      | [2024-01-31 09:15:30, 2024-02-29 23:45:00]
========================================================================================================================
```
<!-- /example -->

### Example 2

The default zone is UTC, so nothing moves.

<!-- example: scribble/reference/axel_timeline/localize_2.cpp -->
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
  std::cout << data.tl().localize().registry(0) << "\n";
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
when  | Timeline | 2      | [2024-01-31 09:15:30, 2024-02-29 23:45:00]
========================================================================================================================
```
<!-- /example -->

### Example 3

`fold` picks the second of two readings of a repeated hour (the clocks went back).

<!-- example: scribble/reference/axel_timeline/localize_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;
using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Axel({
      Registry({{"when", Slot(pluss::make_timeline({"2024-11-03T01:30:00Z"}))}}),
  });
  pluss::table::TimelineLocalizeOptions options;
  options.tz = "America/New_York";
  options.fold = 1;
  std::cout << data.tl().localize(options).registry(0) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=1
states=1
------------------------------------------------------------------------------------------------------------------------
track | ptype    | states | preview
------------------------------------------------------------------------------------------------------------------------
when  | Timeline | 1      | [2024-11-03 01:30:00]
========================================================================================================================
```
<!-- /example -->

### Example 4

`nonexistent` set to shift_forward moves a reading that fell in the gap when the clocks went forward.

<!-- example: scribble/reference/axel_timeline/localize_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;
using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Axel({
      Registry({{"when", Slot(pluss::make_timeline({"2024-03-10T02:30:00Z"}))}}),
  });
  pluss::table::TimelineLocalizeOptions options;
  options.tz = "America/New_York";
  options.nonexistent = "shift_forward";
  std::cout << data.tl().localize(options).registry(0) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=1
states=1
------------------------------------------------------------------------------------------------------------------------
track | ptype    | states | preview
------------------------------------------------------------------------------------------------------------------------
when  | Timeline | 1      | [2024-03-10 03:00:00]
========================================================================================================================
```
<!-- /example -->

### Example 5

An error: that reading does not exist and the default `raise` refuses it.

<!-- example: scribble/reference/axel_timeline/localize_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;
using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Axel({
      Registry({{"when", Slot(pluss::make_timeline({"2024-03-10T02:30:00Z"}))}}),
  });
  pluss::table::TimelineLocalizeOptions options;
  options.tz = "America/New_York";
  try {
    std::cout << data.tl().localize(options).registry(0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "localize: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
localize: Axel::tl().localize: nonexistent local time (DST spring-forward gap)
```
<!-- /example -->

### Example 6

An error: a track that is not a timeline.

<!-- example: scribble/reference/axel_timeline/localize_6.cpp -->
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
    std::cout << data.tl().localize().registry(0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "localize: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
localize: Axel::tl: slot kind must be Timeline
```
<!-- /example -->

### Example 7

An error: an axel declared without a value cannot be used.

<!-- example: scribble/reference/axel_timeline/localize_7.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;

int main() {
  const Axel data;
  try {
    std::cout << data.tl().localize().registry(0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "localize: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
localize: Axel: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`isnat`](isnat.md): a neighbour
- [`valid`](valid.md): a neighbour
- [`year`](year.md): a neighbour
- [`month`](month.md): a neighbour
- [`day`](day.md): a neighbour

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="leap.html">
    <span class="label">Previous</span>
    <span class="title">leap</span>
  </a>
  <a class="next-link" href="minute.html">
    <span class="label">Next</span>
    <span class="title">minute</span>
  </a>
</div>
