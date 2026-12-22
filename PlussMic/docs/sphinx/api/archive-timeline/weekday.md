<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 05f64dac41d6 -->

# ArchiveTimelineAccessor::weekday

[Back to ArchiveTimelineAccessor API Reference](../../archive_timeline_accessor_api_reference)

## Signature

```cpp
pluss::kindle::Archive pluss::kindle::ArchiveTimelineAccessor::weekday() const
```

## What It Does

Extracts the day of the week as a number, 0 for Monday to 6 for Sunday.

## Parameters

None.

## Returns

An `Archive` of whole numbers (the weekdays).

## Errors

Raises `pluss::Error` when a key of the archive is not a timeline, and when the archive was declared without a value.

## Practical Examples

### Example 1

Apply it to two dates.

<!-- example: kindle/reference/archive_timeline/weekday_1.cpp -->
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
  std::cout << data.tl().weekday() << "\n";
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

<!-- example: kindle/reference/archive_timeline/weekday_2.cpp -->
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
  std::cout << data.tl().weekday() << "\n";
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

<!-- example: kindle/reference/archive_timeline/weekday_3.cpp -->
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
  std::cout << data.tl().weekday().depth() << "\n";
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

<!-- example: kindle/reference/archive_timeline/weekday_4.cpp -->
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
    std::cout << data.tl().weekday() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "weekday: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
weekday: Archive::tl: expected Timeline payload
```
<!-- /example -->

### Example 5

An error: an archive declared without a value cannot be used.

<!-- example: kindle/reference/archive_timeline/weekday_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;

int main() {
  const Archive data;
  try {
    std::cout << data.tl().weekday() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "weekday: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
weekday: Archive: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`isnat`](isnat.md): a neighbour
- [`valid`](valid.md): a neighbour
- [`year`](year.md): a neighbour
- [`month`](month.md): a neighbour
- [`day`](day.md): a neighbour

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="week.html">
    <span class="label">Previous</span>
    <span class="title">week</span>
  </a>
  <a class="next-link" href="weekday_name.html">
    <span class="label">Next</span>
    <span class="title">weekday_name</span>
  </a>
</div>
