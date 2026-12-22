<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: c3af37c2884f -->

# ArchiveTimelineAccessor::second

[Back to ArchiveTimelineAccessor API Reference](../../archive_timeline_accessor_api_reference)

## Signature

```cpp
pluss::kindle::Archive pluss::kindle::ArchiveTimelineAccessor::second() const
```

## What It Does

Extracts the second of the minute, 0 to 59.

## Parameters

None.

## Returns

An `Archive` of whole numbers (the seconds).

## Errors

Raises `pluss::Error` when a key of the archive is not a timeline, and when the archive was declared without a value.

## Practical Examples

### Example 1

Apply it to two dates.

<!-- example: kindle/reference/archive_timeline/second_1.cpp -->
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
  std::cout << data.tl().second() << "\n";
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
ptypes          | Series × 2
depth labels    | none
========================================================================================================================
```
<!-- /example -->

### Example 2

A missing timestamp gives a missing result.

<!-- example: kindle/reference/archive_timeline/second_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Archive({
      Catalog({{"when", Stream(pluss::make_timeline({"2024-01-31T09:15:30Z", "2024-02-29T23:45:00Z"}), pluss::make_series({true, false}))}}),
      Catalog({{"when", Stream(pluss::make_timeline({"2025-03-01T00:00:00Z", "2025-12-31T12:00:00Z"}))}}),
  });
  std::cout << data.tl().second() << "\n";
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
ptypes          | Series × 2
depth labels    | none
========================================================================================================================
```
<!-- /example -->

### Example 3

The depth and the keys are kept.

<!-- example: kindle/reference/archive_timeline/second_3.cpp -->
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
  std::cout << data.tl().second().depth() << "\n";
  return 0;
}
```

Output

```text
2
```
<!-- /example -->

### Example 4

An error: a key that is not a timeline.

<!-- example: kindle/reference/archive_timeline/second_4.cpp -->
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
    std::cout << data.tl().second() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "second: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
second: Archive::tl: expected Timeline payload
```
<!-- /example -->

### Example 5

An error: an archive declared without a value cannot be used.

<!-- example: kindle/reference/archive_timeline/second_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;

int main() {
  const Archive data;
  try {
    std::cout << data.tl().second() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "second: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
second: Archive: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`isnat`](isnat.md): a neighbour
- [`valid`](valid.md): a neighbour
- [`year`](year.md): a neighbour
- [`month`](month.md): a neighbour
- [`day`](day.md): a neighbour

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="round.html">
    <span class="label">Previous</span>
    <span class="title">round</span>
  </a>
  <a class="next-link" href="shift.html">
    <span class="label">Next</span>
    <span class="title">shift</span>
  </a>
</div>
