<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 4e78008a0a95 -->

# AtlasTsAccessor::rolling

[Back to AtlasTsAccessor API Reference](../../atlas_ts_accessor_api_reference)

## Signature

```cpp
pluss::table::Atlas pluss::table::AtlasTsAccessor::rolling(std::int64_t window, WindowStatistic statistic = WindowStatistic::Mean, const WindowOptions& options = {}) const
pluss::table::Atlas pluss::table::AtlasTsAccessor::rolling(std::string_view duration, WindowStatistic statistic = WindowStatistic::Mean, const StatisticOptions& options = {}, WindowClosure closure = WindowClosure::Right) const
```

## What It Does

Computes a statistic over a trailing window that ends at each case, in every frame. The window is a count of cases, or (with a duration text) a span of time. Until a full window is available the window is whatever has arrived, and a result is missing when fewer than `min_count` present values are in the window.

## Parameters

| Parameter | Meaning |
|---|---|
| `window` | The window size in cases (positive), or the window span as duration text such as `"2D"`. |
| `statistic` | A `pluss::table::WindowStatistic`: `Sum`, `Mean` (default), `Minimum`, `Maximum`, `Var`, `Std`, `Sem`, `Skew` or `Kurtosis`. |
| `options` | A `WindowOptions` (count form) or `StatisticOptions` (duration form); fields below. |
| `closure` | For the duration form: which ends of the span count, `Right` (default), `Left`, `Both` or `Neither`. |

### WindowOptions fields

| Field | Type | Default | Effect and when to change it |
|---|---|---|---|
| `min_count` | `std::int64_t` | `1` | Fewest present values a window needs to give a result; below it the result is missing. |
| `ddof` | `std::int64_t` | `1` | Divisor offset for `Var`, `Std` and `Sem`: 1 divides by n-1, 0 by n. |
| `centered` | `bool` | `false` | True centres the window on the case instead of ending it there (count form only). |
| `closure` | `WindowClosure` | `Right` | `Right`, `Left`, `Both`, `Neither`: which ends of the window are included (count form only). |

## Returns

An `Atlas` of the same shape holding the window statistic.

## Errors

Raises `pluss::Error` when the window is not positive, when a frame has no numeric feature (a feature that is not numeric is left out of the result), and when the atlas was declared without a value.

## Practical Examples

### Example 1

A rolling mean over two cases, the default statistic.

<!-- example: table/reference/atlas_ts/rolling_1.cpp -->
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
  std::cout << data.ts().rolling(2).frame(0) << "\n";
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
2    | 104.5
3    | 109.5
------------
[4 cs x 1 feat]
```
<!-- /example -->

### Example 2

A rolling sum.

<!-- example: table/reference/atlas_ts/rolling_2.cpp -->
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
  std::cout << data.ts().rolling(2, pluss::table::WindowStatistic::Sum).frame(0) << "\n";
  return 0;
}
```

Output

```text
============
     | price
------------
0    | 100  
1    | 210  
2    | 209  
3    | 219  
------------
[4 cs x 1 feat]
```
<!-- /example -->

### Example 3

A rolling maximum over three cases.

<!-- example: table/reference/atlas_ts/rolling_3.cpp -->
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
  std::cout << data.ts().rolling(3, pluss::table::WindowStatistic::Maximum).frame(0) << "\n";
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

### Example 4

A rolling standard deviation: `ddof` in the options.

<!-- example: table/reference/atlas_ts/rolling_4.cpp -->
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
  pluss::table::WindowOptions options;
  options.ddof = 0;
  std::cout << data.ts().rolling(3, pluss::table::WindowStatistic::Std, options).frame(0) << "\n";
  return 0;
}
```

Output

```text
==================
     | price      
------------------
0    | 0          
1    | 5          
2    | 4.966554809
3    | 8.576453554
------------------
[4 cs x 1 feat]
```
<!-- /example -->

### Example 5

`min_count` makes a result missing until enough values are in the window.

<!-- example: table/reference/atlas_ts/rolling_5.cpp -->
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
  pluss::table::WindowOptions options;
  options.min_count = 2;
  std::cout << data.ts().rolling(3, pluss::table::WindowStatistic::Mean, options).frame(0) << "\n";
  return 0;
}
```

Output

```text
==================
     | price      
------------------
0    | NULL       
1    | 105        
2    | 103        
3    | 109.6666667
------------------
[4 cs x 1 feat]
```
<!-- /example -->

### Example 6

`centered` puts the window around the case.

<!-- example: table/reference/atlas_ts/rolling_6.cpp -->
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
  pluss::table::WindowOptions options;
  options.centered = true;
  std::cout << data.ts().rolling(3, pluss::table::WindowStatistic::Mean, options).frame(0) << "\n";
  return 0;
}
```

Output

```text
==================
     | price      
------------------
0    | 105        
1    | 103        
2    | 109.6666667
3    | 109.5      
------------------
[4 cs x 1 feat]
```
<!-- /example -->

### Example 7

`closure` says which ends of the window count.

<!-- example: table/reference/atlas_ts/rolling_7.cpp -->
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
  pluss::table::WindowOptions options;
  options.closure = pluss::table::WindowClosure::Left;
  std::cout << data.ts().rolling(2, pluss::table::WindowStatistic::Sum, options).frame(0) << "\n";
  return 0;
}
```

Output

```text
============
     | price
------------
0    | NULL 
1    | 100  
2    | 210  
3    | 209  
------------
[4 cs x 1 feat]
```
<!-- /example -->

### Example 8

A window of a time span, as duration text.

<!-- example: table/reference/atlas_ts/rolling_8.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::table::Atlas;
using pluss::table::DataFrame;
using pluss::table::Shelf;

int main() {
  const auto data = Atlas({
      DataFrame({{"price", Shelf(pluss::make_series({1.0, 2.0, 3.0, 4.0}))}}, Shelf(pluss::make_timeline({"2024-01-01T00:00:00Z", "2024-01-02T00:00:00Z", "2024-01-03T00:00:00Z", "2024-01-05T00:00:00Z"}))),
  });
  std::cout << data.ts().rolling("2D", pluss::table::WindowStatistic::Sum).frame(0) << "\n";
  return 0;
}
```

Output

```text
==================
           | price
------------------
2024-01-01 | 1    
2024-01-02 | 3    
2024-01-03 | 5    
2024-01-05 | 4    
------------------
[4 cs x 1 feat]
```
<!-- /example -->

### Example 9

An error: a window that is not positive.

<!-- example: table/reference/atlas_ts/rolling_9.cpp -->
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
  try {
    std::cout << data.ts().rolling(0).frame(0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "rolling: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
rolling: Atlas::ts().rolling: window must be > 0
```
<!-- /example -->

### Example 10

A feature that is not numeric is left out of the result.

<!-- example: table/reference/atlas_ts/rolling_10.cpp -->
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
  std::cout << data.ts().rolling(2).frame(0) << "\n";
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

### Example 11

An error: no feature is numeric.

<!-- example: table/reference/atlas_ts/rolling_11.cpp -->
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
    std::cout << data.ts().rolling(2).frame(0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "rolling: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
rolling: Atlas::ts: no features supplied; current frame contains no numeric Series feature to bind. Select time-series value feature(s) first, e.g. atlas.features({"price"}).ts()
```
<!-- /example -->

### Example 12

An error: an atlas declared without a value cannot be used.

<!-- example: table/reference/atlas_ts/rolling_12.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::table::Atlas;

int main() {
  const Atlas data;
  try {
    std::cout << data.ts().rolling(2).frame(0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "rolling: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
rolling: Atlas::ts: atlas is undefined. It has no value: it was declared without one, or its value was moved to another variable. Give it a value before passing it.
```
<!-- /example -->

## See Also

- [`returns`](returns.md): a neighbour
- [`log_returns`](log_returns.md): a neighbour
- [`diff`](diff.md): a neighbour
- [`lag`](lag.md): a neighbour
- [`lead`](lead.md): a neighbour

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="returns.html">
    <span class="label">Previous</span>
    <span class="title">returns</span>
  </a>
  <a class="next-link" href="sort.html">
    <span class="label">Next</span>
    <span class="title">sort</span>
  </a>
</div>
