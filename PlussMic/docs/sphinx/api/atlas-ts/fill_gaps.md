<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: e339005afd46 -->

# AtlasTsAccessor::fill_gaps

[Back to AtlasTsAccessor API Reference](../../atlas_ts_accessor_api_reference)

## Signature

```cpp
pluss::table::Atlas pluss::table::AtlasTsAccessor::fill_gaps(pluss::subsp::stats::ts::GapFillMode mode = pluss::subsp::stats::ts::GapFillMode::Forward, std::optional<double> constant = std::nullopt) const
```

## What It Does

Fills the missing values of each frame by a rule: carry the last present value forward, carry the next one back, use zero, or a constant.

## Parameters

| Parameter | Meaning |
|---|---|
| `mode` | A `pluss::subsp::stats::ts::GapFillMode`: `Forward` (default), `Backward`, `Zero` or `Constant`. |
| `constant` | The value for `Constant`; required with it. |

## Returns

An `Atlas` of the same shape without gaps (where the rule can fill them).

## Errors

Raises `pluss::Error` when the mode is `Constant` and no constant is given, when a frame has no numeric feature (a feature that is not numeric is left out of the result), and when the atlas was declared without a value.

## Practical Examples

### Example 1

Forward, the default.

<!-- example: table/reference/atlas_ts/fill_gaps_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::table::Atlas;
using pluss::table::DataFrame;
using pluss::table::Shelf;

int main() {
  const auto data = Atlas({
      DataFrame({{"price", Shelf(pluss::make_series({100.0, 110.0, 99.0, 120.0}), pluss::make_series({true, false, true, true}))}}),
      DataFrame({{"price", Shelf(pluss::make_series({50.0, 55.0, 60.0, 54.0}))}}),
  });
  std::cout << data.ts().fill_gaps().frame(0) << "\n";
  return 0;
}
```

Output

```text
============
     | price
------------
0    | 100  
1    | 100  
2    | 99   
3    | 120  
------------
[4 cs x 1 feat]
```
<!-- /example -->

### Example 2

Backward.

<!-- example: table/reference/atlas_ts/fill_gaps_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::table::Atlas;
using pluss::table::DataFrame;
using pluss::table::Shelf;

int main() {
  const auto data = Atlas({
      DataFrame({{"price", Shelf(pluss::make_series({100.0, 110.0, 99.0, 120.0}), pluss::make_series({true, false, true, true}))}}),
      DataFrame({{"price", Shelf(pluss::make_series({50.0, 55.0, 60.0, 54.0}))}}),
  });
  std::cout << data.ts().fill_gaps(pluss::subsp::stats::ts::GapFillMode::Backward).frame(0) << "\n";
  return 0;
}
```

Output

```text
============
     | price
------------
0    | 100  
1    | 99   
2    | 99   
3    | 120  
------------
[4 cs x 1 feat]
```
<!-- /example -->

### Example 3

Zero.

<!-- example: table/reference/atlas_ts/fill_gaps_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::table::Atlas;
using pluss::table::DataFrame;
using pluss::table::Shelf;

int main() {
  const auto data = Atlas({
      DataFrame({{"price", Shelf(pluss::make_series({100.0, 110.0, 99.0, 120.0}), pluss::make_series({true, false, true, true}))}}),
      DataFrame({{"price", Shelf(pluss::make_series({50.0, 55.0, 60.0, 54.0}))}}),
  });
  std::cout << data.ts().fill_gaps(pluss::subsp::stats::ts::GapFillMode::Zero).frame(0) << "\n";
  return 0;
}
```

Output

```text
============
     | price
------------
0    | 100  
1    | 0    
2    | 99   
3    | 120  
------------
[4 cs x 1 feat]
```
<!-- /example -->

### Example 4

A constant.

<!-- example: table/reference/atlas_ts/fill_gaps_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::table::Atlas;
using pluss::table::DataFrame;
using pluss::table::Shelf;

int main() {
  const auto data = Atlas({
      DataFrame({{"price", Shelf(pluss::make_series({100.0, 110.0, 99.0, 120.0}), pluss::make_series({true, false, true, true}))}}),
      DataFrame({{"price", Shelf(pluss::make_series({50.0, 55.0, 60.0, 54.0}))}}),
  });
  std::cout << data.ts().fill_gaps(pluss::subsp::stats::ts::GapFillMode::Constant, 7.5).frame(0) << "\n";
  return 0;
}
```

Output

```text
============
     | price
------------
0    | 100  
1    | 7.5  
2    | 99   
3    | 120  
------------
[4 cs x 1 feat]
```
<!-- /example -->

### Example 5

An error: `Constant` needs a constant.

<!-- example: table/reference/atlas_ts/fill_gaps_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::table::Atlas;
using pluss::table::DataFrame;
using pluss::table::Shelf;

int main() {
  const auto data = Atlas({
      DataFrame({{"price", Shelf(pluss::make_series({100.0, 110.0, 99.0, 120.0}), pluss::make_series({true, false, true, true}))}}),
      DataFrame({{"price", Shelf(pluss::make_series({50.0, 55.0, 60.0, 54.0}))}}),
  });
  try {
    std::cout << data.ts().fill_gaps(pluss::subsp::stats::ts::GapFillMode::Constant).frame(0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "fill_gaps: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
fill_gaps: Atlas::ts().fill_gaps: constant mode requires a value
```
<!-- /example -->

### Example 6

A feature that is not numeric is left out of the result.

<!-- example: table/reference/atlas_ts/fill_gaps_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::table::Atlas;
using pluss::table::DataFrame;
using pluss::table::Shelf;

int main() {
  const auto data = Atlas({
      DataFrame({{"price", Shelf(pluss::make_series({100.0, 110.0}))}, {"city", Shelf(pluss::make_note({"a", "b"}))}}),
  });
  std::cout << data.ts().fill_gaps().frame(0) << "\n";
  return 0;
}
```

Output

```text
============
     | price
------------
0    | 100  
1    | 110  
------------
[2 cs x 1 feat]
```
<!-- /example -->

### Example 7

An error: no feature is numeric.

<!-- example: table/reference/atlas_ts/fill_gaps_7.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::table::Atlas;
using pluss::table::DataFrame;
using pluss::table::Shelf;

int main() {
  const auto data = Atlas({
      DataFrame({{"city", Shelf(pluss::make_note({"a", "b"}))}}),
  });
  try {
    std::cout << data.ts().fill_gaps().frame(0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "fill_gaps: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
fill_gaps: Atlas::ts: no features supplied; current frame contains no numeric Series feature to bind. Select time-series value feature(s) first, e.g. atlas.features({"price"}).ts()
```
<!-- /example -->

### Example 8

An error: an atlas declared without a value cannot be used.

<!-- example: table/reference/atlas_ts/fill_gaps_8.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::table::Atlas;

int main() {
  const Atlas data;
  try {
    std::cout << data.ts().fill_gaps().frame(0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "fill_gaps: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
fill_gaps: Atlas::ts: atlas is undefined. It has no value: it was declared without one, or its value was moved to another variable. Give it a value before passing it.
```
<!-- /example -->

## See Also

- [`returns`](returns.md): a neighbour
- [`log_returns`](log_returns.md): a neighbour
- [`diff`](diff.md): a neighbour
- [`lag`](lag.md): a neighbour
- [`lead`](lead.md): a neighbour

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="expanding.html">
    <span class="label">Previous</span>
    <span class="title">expanding</span>
  </a>
  <a class="next-link" href="lag.html">
    <span class="label">Next</span>
    <span class="title">lag</span>
  </a>
</div>
