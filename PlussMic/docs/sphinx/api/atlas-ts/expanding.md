<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 0e6c6f8b3f6a -->

# AtlasTsAccessor::expanding

[Back to AtlasTsAccessor API Reference](../../atlas_ts_accessor_api_reference)

## Signature

```cpp
pluss::table::Atlas pluss::table::AtlasTsAccessor::expanding(WindowStatistic statistic = WindowStatistic::Mean, const StatisticOptions& options = {}) const
```

## What It Does

Computes a statistic over every case up to and including each one, in every frame: the window grows from the start.

## Parameters

| Parameter | Meaning |
|---|---|
| `statistic` | A `pluss::table::WindowStatistic`: `Sum`, `Mean` (default), `Minimum`, `Maximum`, `Var`, `Std`, `Sem`, `Skew` or `Kurtosis`. |
| `options` | A `StatisticOptions`: `min_count` (default 1) and `ddof` (default 1). |

## Returns

An `Atlas` of the same shape holding the running statistic.

## Errors

Raises `pluss::Error` when a frame has no numeric feature (a feature that is not numeric is left out of the result), and when the atlas was declared without a value.

## Practical Examples

### Example 1

A running mean, the default statistic.

<!-- example: table/reference/atlas_ts/expanding_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::table::Atlas;
using pluss::table::DataFrame;
using pluss::table::Shelf;

int main() {
  const auto data = Atlas({
      DataFrame({{"price", Shelf(pluss::make_series({100.0, 110.0, 99.0, 120.0}))}}),
      DataFrame({{"price", Shelf(pluss::make_series({50.0, 55.0, 60.0, 54.0}))}}),
  });
  std::cout << data.ts().expanding().frame(0) << "\n";
  return 0;
}
```

Output

```text
=============
     | price 
-------------
0    | 100   
1    | 105   
2    | 103   
3    | 107.25
-------------
[4 cs x 1 feat]
```
<!-- /example -->

### Example 2

A running maximum.

<!-- example: table/reference/atlas_ts/expanding_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::table::Atlas;
using pluss::table::DataFrame;
using pluss::table::Shelf;

int main() {
  const auto data = Atlas({
      DataFrame({{"price", Shelf(pluss::make_series({100.0, 110.0, 99.0, 120.0}))}}),
      DataFrame({{"price", Shelf(pluss::make_series({50.0, 55.0, 60.0, 54.0}))}}),
  });
  std::cout << data.ts().expanding(pluss::table::WindowStatistic::Maximum).frame(0) << "\n";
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
2    | 110  
3    | 120  
------------
[4 cs x 1 feat]
```
<!-- /example -->

### Example 3

A running sum where a value is missing: the missing case is skipped.

<!-- example: table/reference/atlas_ts/expanding_3.cpp -->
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
  std::cout << data.ts().expanding(pluss::table::WindowStatistic::Sum).frame(0) << "\n";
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
2    | 199  
3    | 319  
------------
[4 cs x 1 feat]
```
<!-- /example -->

### Example 4

`min_count` makes a result missing until enough values have been seen.

<!-- example: table/reference/atlas_ts/expanding_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::table::Atlas;
using pluss::table::DataFrame;
using pluss::table::Shelf;

int main() {
  const auto data = Atlas({
      DataFrame({{"price", Shelf(pluss::make_series({100.0, 110.0, 99.0, 120.0}))}}),
      DataFrame({{"price", Shelf(pluss::make_series({50.0, 55.0, 60.0, 54.0}))}}),
  });
  pluss::table::StatisticOptions options;
  options.min_count = 3;
  std::cout << data.ts().expanding(pluss::table::WindowStatistic::Mean, options).frame(0) << "\n";
  return 0;
}
```

Output

```text
=============
     | price 
-------------
0    | NULL  
1    | NULL  
2    | 103   
3    | 107.25
-------------
[4 cs x 1 feat]
```
<!-- /example -->

### Example 5

A feature that is not numeric is left out of the result.

<!-- example: table/reference/atlas_ts/expanding_5.cpp -->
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
  std::cout << data.ts().expanding().frame(0) << "\n";
  return 0;
}
```

Output

```text
============
     | price
------------
0    | 100  
1    | 105  
------------
[2 cs x 1 feat]
```
<!-- /example -->

### Example 6

An error: no feature is numeric.

<!-- example: table/reference/atlas_ts/expanding_6.cpp -->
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
    std::cout << data.ts().expanding().frame(0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "expanding: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
expanding: Atlas::ts: no features supplied; current frame contains no numeric Series feature to bind. Select time-series value feature(s) first, e.g. atlas.features({"price"}).ts()
```
<!-- /example -->

### Example 7

An error: an atlas declared without a value cannot be used.

<!-- example: table/reference/atlas_ts/expanding_7.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::table::Atlas;

int main() {
  const Atlas data;
  try {
    std::cout << data.ts().expanding().frame(0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "expanding: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
expanding: Atlas::ts: atlas is undefined. It has no value: it was declared without one, or its value was moved to another variable. Give it a value before passing it.
```
<!-- /example -->

## See Also

- [`returns`](returns.md): a neighbour
- [`log_returns`](log_returns.md): a neighbour
- [`diff`](diff.md): a neighbour
- [`lag`](lag.md): a neighbour
- [`lead`](lead.md): a neighbour

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="ewm.html">
    <span class="label">Previous</span>
    <span class="title">ewm</span>
  </a>
  <a class="next-link" href="fill_gaps.html">
    <span class="label">Next</span>
    <span class="title">fill_gaps</span>
  </a>
</div>
