<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 881dc98fc4f4 -->

# ArchiveTimelineAccessor::tz

[Back to ArchiveTimelineAccessor API Reference](../../archive_timeline_accessor_api_reference)

## Signature

```cpp
pluss::kindle::Archive pluss::kindle::ArchiveTimelineAccessor::tz(std::string_view name) const
```

## What It Does

Shows each timestamp in another time zone. The instant does not change, only the clock reading and the label. Any name of the IANA time-zone database is accepted, with the offsets and rules of every year.

## Parameters

| Parameter | Meaning |
|---|---|
| `name` | The zone name. |

## Returns

An `Archive` of timelines shown in that zone.

## Errors

Raises `pluss::Error` when a key of the archive is not a timeline, and when the archive was declared without a value.

## Practical Examples

### Example 1

New York.

<!-- example: kindle/reference/archive_timeline/tz_1.cpp -->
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
  std::cout << data.tl().tz("America/New_York") << "\n";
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

London.

<!-- example: kindle/reference/archive_timeline/tz_2.cpp -->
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
  std::cout << data.tl().tz("Europe/London") << "\n";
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

Back to UTC by name.

<!-- example: kindle/reference/archive_timeline/tz_3.cpp -->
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
  std::cout << data.tl().tz("America/New_York").tl().tz("UTC") << "\n";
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

An error: a zone that is not known.

<!-- example: kindle/reference/archive_timeline/tz_4.cpp -->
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
    std::cout << data.tl().tz("Mars/Olympus") << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "tz: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
tz: Archive::tl().tz: Unknown timezone: Mars/Olympus (use an IANA name such as Europe/Paris or America/Edmonton)
```
<!-- /example -->

### Example 5

An error: an empty name.

<!-- example: kindle/reference/archive_timeline/tz_5.cpp -->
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
    std::cout << data.tl().tz("") << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "tz: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
tz: Archive::tl().tz: timezone cannot be empty
```
<!-- /example -->

### Example 6

An error: a key that is not a timeline.

<!-- example: kindle/reference/archive_timeline/tz_6.cpp -->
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
    std::cout << data.tl().tz("UTC") << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "tz: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
tz: Archive::tl: expected Timeline payload
```
<!-- /example -->

### Example 7

An error: an archive declared without a value cannot be used.

<!-- example: kindle/reference/archive_timeline/tz_7.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;

int main() {
  const Archive data;
  try {
    std::cout << data.tl().tz("UTC") << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "tz: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
tz: Archive: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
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
