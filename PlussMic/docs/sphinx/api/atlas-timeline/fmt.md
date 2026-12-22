<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: ef0819d3efbd -->

# AtlasTimelineAccessor::fmt

[Back to AtlasTimelineAccessor API Reference](../../atlas_timeline_accessor_api_reference)

## Signature

```cpp
pluss::table::Atlas pluss::table::AtlasTimelineAccessor::fmt(std::string_view pattern) const
```

## What It Does

Writes each timestamp as text built from a pattern. The pattern uses the usual percent codes such as `%Y`, `%m`, `%d`, `%H`, `%M`, `%S`.

## Parameters

| Parameter | Meaning |
|---|---|
| `pattern` | The pattern with percent codes. |

## Returns

An `Atlas` of text.

## Errors

Raises `pluss::Error` when a feature of the atlas is not a timeline, and when the atlas was declared without a value.

## Practical Examples

### Example 1

Year and month.

<!-- example: table/reference/atlas_timeline/fmt_1.cpp -->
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
  std::cout << data.tl().fmt("%Y-%m").frame(0) << "\n";
  return 0;
}
```

Output

```text
==============
     | when   
--------------
0    | 2024-01
1    | 2024-02
--------------
[2 cs x 1 feat]
```
<!-- /example -->

### Example 2

A date written day first.

<!-- example: table/reference/atlas_timeline/fmt_2.cpp -->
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
  std::cout << data.tl().fmt("%d/%m/%Y").frame(0) << "\n";
  return 0;
}
```

Output

```text
=================
     | when      
-----------------
0    | 31/01/2024
1    | 29/02/2024
-----------------
[2 cs x 1 feat]
```
<!-- /example -->

### Example 3

Time of day.

<!-- example: table/reference/atlas_timeline/fmt_3.cpp -->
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
  std::cout << data.tl().fmt("%H:%M:%S").frame(0) << "\n";
  return 0;
}
```

Output

```text
===============
     | when    
---------------
0    | 09:15:30
1    | 23:45:00
---------------
[2 cs x 1 feat]
```
<!-- /example -->

### Example 4

A missing timestamp gives a missing result.

<!-- example: table/reference/atlas_timeline/fmt_4.cpp -->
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
  std::cout << data.tl().fmt("%Y").frame(0) << "\n";
  return 0;
}
```

Output

```text
===========
     | when
-----------
0    | 2024
1    | NULL
-----------
[2 cs x 1 feat]
```
<!-- /example -->

### Example 5

An error: a feature that is not a timeline.

<!-- example: table/reference/atlas_timeline/fmt_5.cpp -->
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
    std::cout << data.tl().fmt("%Y").frame(0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "fmt: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
fmt: Atlas::tl: no features supplied; current frame contains non-Timeline feature 'score'. Select timeline feature(s) first, e.g. atlas.features({"date"}).tl()
```
<!-- /example -->

### Example 6

An error: an atlas declared without a value cannot be used.

<!-- example: table/reference/atlas_timeline/fmt_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::table::Atlas;

int main() {
  const Atlas data;
  try {
    std::cout << data.tl().fmt("%Y").frame(0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "fmt: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
fmt: Atlas::tl: atlas is undefined. It has no value: it was declared without one, or its value was moved to another variable. Give it a value before passing it.
```
<!-- /example -->

## See Also

- [`isnat`](isnat.md): a neighbour
- [`valid`](valid.md): a neighbour
- [`year`](year.md): a neighbour
- [`month`](month.md): a neighbour
- [`day`](day.md): a neighbour

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="floor.html">
    <span class="label">Previous</span>
    <span class="title">floor</span>
  </a>
  <a class="next-link" href="hour.html">
    <span class="label">Next</span>
    <span class="title">hour</span>
  </a>
</div>
