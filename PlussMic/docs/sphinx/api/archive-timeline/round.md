<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: dfb44f997a05 -->

# ArchiveTimelineAccessor::round

[Back to ArchiveTimelineAccessor API Reference](../../archive_timeline_accessor_api_reference)

## Signature

```cpp
pluss::kindle::Archive pluss::kindle::ArchiveTimelineAccessor::round(std::string_view unit) const
```

## What It Does

Rounds each timestamp to the nearest unit boundary. The keys stay timelines.

## Parameters

| Parameter | Meaning |
|---|---|
| `unit` | The size of the boundary, as text: `"S"` (second), `"min"`, `"H"` (hour) or `"D"` (day); the long names `"hour"` and `"day"` are read too. |

## Returns

An `Archive` of timelines on unit boundaries.

## Errors

Raises `pluss::Error` when a key of the archive is not a timeline, and when the archive was declared without a value.

## Practical Examples

### Example 1

To the hour.

<!-- example: kindle/reference/archive_timeline/round_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Archive({
      Catalog({{"when", Stream(pluss::make_timeline({"2024-01-31T09:15:30Z", "2024-02-29T23:45:00Z"}))}}),
      Catalog({{"when", Stream(pluss::make_timeline({"2025-03-01T00:00:00Z", "2025-12-31T12:00:00Z"}))}}),
  });
  std::cout << data.tl().round("hour") << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
Archive
------------------------------------------------------------------------------------------------------------------------
fact            | value
------------------------------------------------------------------------------------------------------------------------
depth           | 2 catalogs
keys            | 1 each
entries per key | 2 each
key names       | the same in every catalog
ptypes          | Timeline × 2
depth labels    | none
========================================================================================================================
```
<!-- /example -->

### Example 2

To the day.

<!-- example: kindle/reference/archive_timeline/round_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Archive({
      Catalog({{"when", Stream(pluss::make_timeline({"2024-01-31T09:15:30Z", "2024-02-29T23:45:00Z"}))}}),
      Catalog({{"when", Stream(pluss::make_timeline({"2025-03-01T00:00:00Z", "2025-12-31T12:00:00Z"}))}}),
  });
  std::cout << data.tl().round("day") << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
Archive
------------------------------------------------------------------------------------------------------------------------
fact            | value
------------------------------------------------------------------------------------------------------------------------
depth           | 2 catalogs
keys            | 1 each
entries per key | 2 each
key names       | the same in every catalog
ptypes          | Timeline × 2
depth labels    | none
========================================================================================================================
```
<!-- /example -->

### Example 3

To the minute.

<!-- example: kindle/reference/archive_timeline/round_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Archive({
      Catalog({{"when", Stream(pluss::make_timeline({"2024-01-31T09:15:30Z", "2024-02-29T23:45:00Z"}))}}),
      Catalog({{"when", Stream(pluss::make_timeline({"2025-03-01T00:00:00Z", "2025-12-31T12:00:00Z"}))}}),
  });
  std::cout << data.tl().round("min") << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
Archive
------------------------------------------------------------------------------------------------------------------------
fact            | value
------------------------------------------------------------------------------------------------------------------------
depth           | 2 catalogs
keys            | 1 each
entries per key | 2 each
key names       | the same in every catalog
ptypes          | Timeline × 2
depth labels    | none
========================================================================================================================
```
<!-- /example -->

### Example 4

An error: a unit that is not known.

<!-- example: kindle/reference/archive_timeline/round_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Archive({
      Catalog({{"when", Stream(pluss::make_timeline({"2024-01-31T09:15:30Z", "2024-02-29T23:45:00Z"}))}}),
      Catalog({{"when", Stream(pluss::make_timeline({"2025-03-01T00:00:00Z", "2025-12-31T12:00:00Z"}))}}),
  });
  try {
    std::cout << data.tl().round("fortnight") << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "round: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
round: Archive::tl(): unsupported unit (expected S/min/H/D)
```
<!-- /example -->

### Example 5

An error: a key that is not a timeline.

<!-- example: kindle/reference/archive_timeline/round_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Archive({
      Catalog({{"when", Stream(pluss::make_timeline({"2024-01-31T09:15:30Z", "2024-02-29T23:45:00Z"}))}, {"score", Stream(pluss::make_series({1.0, 2.0}))}}),
  });
  try {
    std::cout << data.tl().round("day") << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "round: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
round: Archive::tl: expected Timeline payload
```
<!-- /example -->

### Example 6

An error: an archive declared without a value cannot be used.

<!-- example: kindle/reference/archive_timeline/round_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;

int main() {
  const Archive data;
  try {
    std::cout << data.tl().round("day") << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "round: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
round: Archive: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`isnat`](isnat.md): a neighbour
- [`valid`](valid.md): a neighbour
- [`year`](year.md): a neighbour
- [`month`](month.md): a neighbour
- [`day`](day.md): a neighbour

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="quarter.html">
    <span class="label">Previous</span>
    <span class="title">quarter</span>
  </a>
  <a class="next-link" href="second.html">
    <span class="label">Next</span>
    <span class="title">second</span>
  </a>
</div>
