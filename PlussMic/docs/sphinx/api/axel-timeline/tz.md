<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: e58a71d4010c -->

# AxelTimelineAccessor::tz

[Back to AxelTimelineAccessor API Reference](../../axel_timeline_accessor_api_reference)

## Signature

```cpp
pluss::scribble::Axel pluss::scribble::AxelTimelineAccessor::tz(std::string_view name) const
```

## What It Does

Shows each timestamp in another time zone. The instant does not change, only the clock reading and the label. Any name of the IANA time-zone database is accepted, with the offsets and rules of every year.

## Parameters

| Parameter | Meaning |
|---|---|
| `name` | The zone name. |

## Returns

An `Axel` of timelines shown in that zone.

## Errors

Raises `pluss::Error` when a track of the axel is not a timeline, and when the axel was declared without a value.

## Practical Examples

### Example 1

New York.

<!-- example: scribble/reference/axel_timeline/tz_1.cpp -->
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
  std::cout << data.tl().tz("America/New_York").registry(0) << "\n";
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
when  | Timeline | 2      | [2024-01-31 04:15:30, 2024-02-29 18:45:00]
========================================================================================================================
```
<!-- /example -->

### Example 2

London.

<!-- example: scribble/reference/axel_timeline/tz_2.cpp -->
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
  std::cout << data.tl().tz("Europe/London").registry(0) << "\n";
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

Back to UTC by name.

<!-- example: scribble/reference/axel_timeline/tz_3.cpp -->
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
  std::cout << data.tl().tz("America/New_York").tl().tz("UTC").registry(0) << "\n";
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

### Example 4

An error: a zone that is not known.

<!-- example: scribble/reference/axel_timeline/tz_4.cpp -->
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
    std::cout << data.tl().tz("Mars/Olympus").registry(0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "tz: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
tz: Unknown timezone: Mars/Olympus (currently supported: UTC, America/Edmonton, America/New_York, Europe/London)
```
<!-- /example -->

### Example 5

An error: an empty name.

<!-- example: scribble/reference/axel_timeline/tz_5.cpp -->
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
    std::cout << data.tl().tz("").registry(0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "tz: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
tz: Axel::tl().tz: timezone cannot be empty
```
<!-- /example -->

### Example 6

An error: a track that is not a timeline.

<!-- example: scribble/reference/axel_timeline/tz_6.cpp -->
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
    std::cout << data.tl().tz("UTC").registry(0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "tz: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
tz: Axel::tl: slot kind must be Timeline
```
<!-- /example -->

### Example 7

An error: an axel declared without a value cannot be used.

<!-- example: scribble/reference/axel_timeline/tz_7.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;

int main() {
  const Axel data;
  try {
    std::cout << data.tl().tz("UTC").registry(0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "tz: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
tz: Axel: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`isnat`](isnat.md): a neighbour
- [`valid`](valid.md): a neighbour
- [`year`](year.md): a neighbour
- [`month`](month.md): a neighbour
- [`day`](day.md): a neighbour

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
