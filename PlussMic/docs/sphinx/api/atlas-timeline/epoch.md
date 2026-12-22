<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 279897f57062 -->

# AtlasTimelineAccessor::epoch

[Back to AtlasTimelineAccessor API Reference](../../atlas_timeline_accessor_api_reference)

## Signature

```cpp
pluss::table::Atlas pluss::table::AtlasTimelineAccessor::epoch(TimeUnit unit = TimeUnit::Nanos) const
```

## What It Does

Gives each timestamp as a count of units since 1970-01-01 00:00:00 UTC. The default unit is nanoseconds.

## Parameters

| Parameter | Meaning |
|---|---|
| `unit` | The `pluss::table::TimeUnit` to count in: `Nanos` (default), `Micros`, `Millis`, `Seconds`, `Days`, `Weeks`. |

## Returns

An `Atlas` of 64-bit whole numbers.

## Errors

Raises `pluss::Error` when a feature of the atlas is not a timeline, and when the atlas was declared without a value.

## Practical Examples

### Example 1

Nanoseconds, the default.

<!-- example: table/reference/atlas_timeline/epoch_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::table::Atlas;
using pluss::table::DataFrame;
using pluss::table::Shelf;

int main() {
  const auto data = Atlas({
      DataFrame({{"when", Shelf(pluss::make_timeline({"2024-01-31T09:15:30Z", "2024-02-29T23:45:00Z"}))}}),
      DataFrame({{"when", Shelf(pluss::make_timeline({"2025-03-01T00:00:00Z", "2025-12-31T12:00:00Z"}))}}),
  });
  std::cout << data.tl().epoch().frame(0) << "\n";
  return 0;
}
```

Output

```text
==========================
     | when               
--------------------------
0    | 1706692530000000000
1    | 1709250300000000000
--------------------------
[2 cs x 1 feat]
```
<!-- /example -->

### Example 2

Seconds.

<!-- example: table/reference/atlas_timeline/epoch_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::table::Atlas;
using pluss::table::DataFrame;
using pluss::table::Shelf;

int main() {
  const auto data = Atlas({
      DataFrame({{"when", Shelf(pluss::make_timeline({"2024-01-31T09:15:30Z", "2024-02-29T23:45:00Z"}))}}),
      DataFrame({{"when", Shelf(pluss::make_timeline({"2025-03-01T00:00:00Z", "2025-12-31T12:00:00Z"}))}}),
  });
  std::cout << data.tl().epoch(pluss::table::TimeUnit::Seconds).frame(0) << "\n";
  return 0;
}
```

Output

```text
=================
     | when      
-----------------
0    | 1706692530
1    | 1709250300
-----------------
[2 cs x 1 feat]
```
<!-- /example -->

### Example 3

Milliseconds.

<!-- example: table/reference/atlas_timeline/epoch_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::table::Atlas;
using pluss::table::DataFrame;
using pluss::table::Shelf;

int main() {
  const auto data = Atlas({
      DataFrame({{"when", Shelf(pluss::make_timeline({"2024-01-31T09:15:30Z", "2024-02-29T23:45:00Z"}))}}),
      DataFrame({{"when", Shelf(pluss::make_timeline({"2025-03-01T00:00:00Z", "2025-12-31T12:00:00Z"}))}}),
  });
  std::cout << data.tl().epoch(pluss::table::TimeUnit::Millis).frame(0) << "\n";
  return 0;
}
```

Output

```text
====================
     | when         
--------------------
0    | 1706692530000
1    | 1709250300000
--------------------
[2 cs x 1 feat]
```
<!-- /example -->

### Example 4

Days.

<!-- example: table/reference/atlas_timeline/epoch_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::table::Atlas;
using pluss::table::DataFrame;
using pluss::table::Shelf;

int main() {
  const auto data = Atlas({
      DataFrame({{"when", Shelf(pluss::make_timeline({"2024-01-31T09:15:30Z", "2024-02-29T23:45:00Z"}))}}),
      DataFrame({{"when", Shelf(pluss::make_timeline({"2025-03-01T00:00:00Z", "2025-12-31T12:00:00Z"}))}}),
  });
  std::cout << data.tl().epoch(pluss::table::TimeUnit::Days).frame(0) << "\n";
  return 0;
}
```

Output

```text
============
     | when 
------------
0    | 19753
1    | 19782
------------
[2 cs x 1 feat]
```
<!-- /example -->

### Example 5

A missing timestamp gives a missing result.

<!-- example: table/reference/atlas_timeline/epoch_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::table::Atlas;
using pluss::table::DataFrame;
using pluss::table::Shelf;

int main() {
  const auto data = Atlas({
      DataFrame({{"when", Shelf(pluss::make_timeline({"2024-01-31T09:15:30Z", "2024-02-29T23:45:00Z"}), pluss::make_series({true, false}))}}),
      DataFrame({{"when", Shelf(pluss::make_timeline({"2025-03-01T00:00:00Z", "2025-12-31T12:00:00Z"}))}}),
  });
  std::cout << data.tl().epoch(pluss::table::TimeUnit::Seconds).frame(0) << "\n";
  return 0;
}
```

Output

```text
=================
     | when      
-----------------
0    | 1706692530
1    | NULL      
-----------------
[2 cs x 1 feat]
```
<!-- /example -->

### Example 6

An error: a feature that is not a timeline.

<!-- example: table/reference/atlas_timeline/epoch_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::table::Atlas;
using pluss::table::DataFrame;
using pluss::table::Shelf;

int main() {
  const auto data = Atlas({
      DataFrame({{"when", Shelf(pluss::make_timeline({"2024-01-31T09:15:30Z", "2024-02-29T23:45:00Z"}))}, {"score", Shelf(pluss::make_series({1.0, 2.0}))}}),
  });
  try {
    std::cout << data.tl().epoch().frame(0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "epoch: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
epoch: Atlas::tl: no features supplied; current frame contains non-Timeline feature 'score'. Select timeline feature(s) first, e.g. atlas.features({"date"}).tl()
```
<!-- /example -->

### Example 7

An error: an atlas declared without a value cannot be used.

<!-- example: table/reference/atlas_timeline/epoch_7.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::table::Atlas;

int main() {
  const Atlas data;
  try {
    std::cout << data.tl().epoch().frame(0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "epoch: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
epoch: Atlas::tl: atlas is undefined. It has no value: it was declared without one, or its value was moved to another variable. Give it a value before passing it.
```
<!-- /example -->

## See Also

- [`isnat`](isnat.md): a neighbour
- [`valid`](valid.md): a neighbour
- [`year`](year.md): a neighbour
- [`month`](month.md): a neighbour
- [`day`](day.md): a neighbour

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="day.html">
    <span class="label">Previous</span>
    <span class="title">day</span>
  </a>
  <a class="next-link" href="floor.html">
    <span class="label">Next</span>
    <span class="title">floor</span>
  </a>
</div>
