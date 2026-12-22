<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: efca9bd8760c -->

# AtlasTimelineAccessor::utc

[Back to AtlasTimelineAccessor API Reference](../../atlas_timeline_accessor_api_reference)

## Signature

```cpp
pluss::table::Atlas pluss::table::AtlasTimelineAccessor::utc() const
```

## What It Does

Relabels the display time zone of every timestamp as UTC without changing the instant. It is the same as `tz("UTC")`.

## Parameters

None.

## Returns

An `Atlas` of timelines shown in UTC.

## Errors

Raises `pluss::Error` when a feature of the atlas is not a timeline, and when the atlas was declared without a value.

## Practical Examples

### Example 1

Apply it to two dates already in UTC: nothing changes.

<!-- example: table/reference/atlas_timeline/utc_1.cpp -->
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
  std::cout << data.tl().utc().frame(0) << "\n";
  return 0;
}
```

Output

```text
==========================
     | when               
--------------------------
0    | 2024-01-31 09:15:30
1    | 2024-02-29 23:45:00
--------------------------
[2 cs x 1 feat]
```
<!-- /example -->

### Example 2

Undo a time zone label set before.

<!-- example: table/reference/atlas_timeline/utc_2.cpp -->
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
  std::cout << data.tl().tz("America/New_York").tl().utc().frame(0) << "\n";
  return 0;
}
```

Output

```text
==========================
     | when               
--------------------------
0    | 2024-01-31 09:15:30
1    | 2024-02-29 23:45:00
--------------------------
[2 cs x 1 feat]
```
<!-- /example -->

### Example 3

A missing timestamp stays missing.

<!-- example: table/reference/atlas_timeline/utc_3.cpp -->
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
  std::cout << data.tl().utc().frame(0) << "\n";
  return 0;
}
```

Output

```text
==========================
     | when               
--------------------------
0    | 2024-01-31 09:15:30
1    | NULL               
--------------------------
[2 cs x 1 feat]
```
<!-- /example -->

### Example 4

An error: a feature that is not a timeline.

<!-- example: table/reference/atlas_timeline/utc_4.cpp -->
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
    std::cout << data.tl().utc().frame(0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "utc: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
utc: Atlas::tl: no features supplied; current frame contains non-Timeline feature 'score'. Select timeline feature(s) first, e.g. atlas.features({"date"}).tl()
```
<!-- /example -->

### Example 5

An error: an atlas declared without a value cannot be used.

<!-- example: table/reference/atlas_timeline/utc_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::table::Atlas;

int main() {
  const Atlas data;
  try {
    std::cout << data.tl().utc().frame(0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "utc: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
utc: Atlas::tl: atlas is undefined. It has no value: it was declared without one, or its value was moved to another variable. Give it a value before passing it.
```
<!-- /example -->

## See Also

- [`isnat`](isnat.md): a neighbour
- [`valid`](valid.md): a neighbour
- [`year`](year.md): a neighbour
- [`month`](month.md): a neighbour
- [`day`](day.md): a neighbour

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="tz.html">
    <span class="label">Previous</span>
    <span class="title">tz</span>
  </a>
  <a class="next-link" href="valid.html">
    <span class="label">Next</span>
    <span class="title">valid</span>
  </a>
</div>
