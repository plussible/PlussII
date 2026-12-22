<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: f597075c945d -->

# Atlas::tl

[Back to Atlas API Reference](../../atlas_api_reference)

## Signature

```cpp
pluss::table::AtlasTimelineAccessor pluss::table::Atlas::tl() const
```

## What It Does

Returns the accessor for the time features of timeline features: the year, month, weekday, rounding, shifting and so on, each applied to every frame. See [`AtlasTimelineAccessor`](../../atlas_timeline_accessor_api_reference).

## Parameters

None.

## Returns

An `AtlasTimelineAccessor` bound to the features of the first frame.

## Errors

Raises `pluss::Error` when the atlas was declared without a value. The methods of the accessor raise when a feature is not a timeline.

## Practical Examples

### Example 1

The year of each timestamp.

<!-- example: table/reference/atlas/tl_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::table::Atlas;
using pluss::table::DataFrame;
using pluss::table::Shelf;

int main() {
  const auto data = Atlas({
      DataFrame({{"when", Shelf(pluss::make_timeline({"2024-01-31T09:15:30Z", "2024-02-29T23:45:00Z"}))}}),
      DataFrame({{"when", Shelf(pluss::make_timeline({"2025-03-01T00:00:00Z", "2025-06-15T12:00:00Z"}))}}),
  });
  std::cout << data.tl().year().frame(0) << "\n";
  return 0;
}
```

Output

```text
===========
     | when
-----------
0    | 2024
1    | 2024
-----------
[2 cs x 1 feat]
```
<!-- /example -->

### Example 2

The month of each timestamp.

<!-- example: table/reference/atlas/tl_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::table::Atlas;
using pluss::table::DataFrame;
using pluss::table::Shelf;

int main() {
  const auto data = Atlas({
      DataFrame({{"when", Shelf(pluss::make_timeline({"2024-01-31T09:15:30Z", "2024-02-29T23:45:00Z"}))}}),
      DataFrame({{"when", Shelf(pluss::make_timeline({"2025-03-01T00:00:00Z", "2025-06-15T12:00:00Z"}))}}),
  });
  std::cout << data.tl().month().frame(0) << "\n";
  return 0;
}
```

Output

```text
===========
     | when
-----------
0    | 1   
1    | 2   
-----------
[2 cs x 1 feat]
```
<!-- /example -->

### Example 3

An atlas with no frames gives an accessor with no features.

<!-- example: table/reference/atlas/tl_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::table::Atlas;
using pluss::table::DataFrame;

int main() {
  const auto data = Atlas(std::vector<DataFrame>{});
  std::cout << data.tl().year().depth() << "\n";
  return 0;
}
```

Output

```text
0
```
<!-- /example -->

### Example 4

An error: the features must be timelines.

<!-- example: table/reference/atlas/tl_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::table::Atlas;
using pluss::table::DataFrame;
using pluss::table::Shelf;

int main() {
  const auto data = Atlas({
      DataFrame({{"score", Shelf(pluss::make_series({3.0, 1.0, 4.0}))}, {"visits", Shelf(pluss::make_series({10.0, 20.0, 30.0}))}}),
      DataFrame({{"score", Shelf(pluss::make_series({2.0, 7.0, 1.0}))}, {"visits", Shelf(pluss::make_series({40.0, 50.0, 60.0}))}}),
  });
  try {
    std::cout << data.tl().year().frame(0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "tl: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
tl: Atlas::tl: no features supplied; current frame contains non-Timeline feature 'score'. Select timeline feature(s) first, e.g. atlas.features({"date"}).tl()
```
<!-- /example -->

### Example 5

An error: an atlas declared without a value cannot be used.

<!-- example: table/reference/atlas/tl_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::table::Atlas;

int main() {
  const Atlas data;
  try {
    std::cout << data.tl().year().frame(0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "tl: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
tl: Atlas::tl: atlas is undefined. It has no value: it was declared without one, or its value was moved to another variable. Give it a value before passing it.
```
<!-- /example -->

## See Also

- [`ts`](ts.md): time-series operations

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="tail.html">
    <span class="label">Previous</span>
    <span class="title">tail</span>
  </a>
  <a class="next-link" href="to_string.html">
    <span class="label">Next</span>
    <span class="title">to_string</span>
  </a>
</div>
