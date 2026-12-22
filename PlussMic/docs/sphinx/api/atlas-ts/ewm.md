<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: ab783581639f -->

# AtlasTsAccessor::ewm

[Back to AtlasTsAccessor API Reference](../../atlas_ts_accessor_api_reference)

## Signature

```cpp
pluss::table::Atlas pluss::table::AtlasTsAccessor::ewm(double alpha, WindowStatistic statistic = WindowStatistic::Mean, bool adjusted = true, bool bias_corrected = true, std::int64_t min_count = 1, bool ignore_nulls = false) const
```

## What It Does

Computes an exponentially weighted statistic, in every frame: recent cases weigh more, by the smoothing factor `alpha`.

## Parameters

| Parameter | Meaning |
|---|---|
| `alpha` | The smoothing factor, greater than 0 and at most 1. |
| `statistic` | A `WindowStatistic` (default `Mean`). |
| `adjusted` | True (default) divides by the weights seen so far; false uses the recursive form. |
| `bias_corrected` | True (default) corrects the bias of `Var` and `Std`. |
| `min_count` | Fewest present values needed before a result is given (default 1). |
| `ignore_nulls` | False (default) lets a missing value count as a gap in the weights; true skips it. |

## Returns

An `Atlas` of the same shape holding the weighted statistic.

## Errors

Raises `pluss::Error` when `alpha` is not in (0, 1], when a frame has no numeric feature (a feature that is not numeric is left out of the result), and when the atlas was declared without a value.

## Practical Examples

### Example 1

An exponentially weighted mean.

<!-- example: table/reference/atlas_ts/ewm_1.cpp -->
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
  std::cout << data.ts().ewm(0.5).frame(0) << "\n";
  return 0;
}
```

Output

```text
==================
     | price      
------------------
0    | 100        
1    | 106.6666667
2    | 102.2857143
3    | 111.7333333
------------------
[4 cs x 1 feat]
```
<!-- /example -->

### Example 2

A variance rather than a mean.

<!-- example: table/reference/atlas_ts/ewm_2.cpp -->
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
  std::cout << data.ts().ewm(0.5, pluss::table::WindowStatistic::Var).frame(0) << "\n";
  return 0;
}
```

Output

```text
==================
     | price      
------------------
0    | NaN        
1    | 50         
2    | 41.85714286
3    | 143.4571429
------------------
[4 cs x 1 feat]
```
<!-- /example -->

### Example 3

`adjusted` false uses the recursive form.

<!-- example: table/reference/atlas_ts/ewm_3.cpp -->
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
  std::cout << data.ts().ewm(0.5, pluss::table::WindowStatistic::Mean, false).frame(0) << "\n";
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
2    | 102  
3    | 111  
------------
[4 cs x 1 feat]
```
<!-- /example -->

### Example 4

`min_count` makes the first results missing.

<!-- example: table/reference/atlas_ts/ewm_4.cpp -->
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
  std::cout << data.ts().ewm(0.5, pluss::table::WindowStatistic::Mean, true, true, 3).frame(0) << "\n";
  return 0;
}
```

Output

```text
==================
     | price      
------------------
0    | NULL       
1    | NULL       
2    | 102.2857143
3    | 111.7333333
------------------
[4 cs x 1 feat]
```
<!-- /example -->

### Example 5

`ignore_nulls` skips missing values instead of weighting across them.

<!-- example: table/reference/atlas_ts/ewm_5.cpp -->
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
  std::cout << data.ts().ewm(0.5, pluss::table::WindowStatistic::Mean, true, true, 1, true).frame(0) << "\n";
  return 0;
}
```

Output

```text
==================
     | price      
------------------
0    | 100        
1    | 100        
2    | 99.33333333
3    | 111.1428571
------------------
[4 cs x 1 feat]
```
<!-- /example -->

### Example 6

An error: alpha must be in (0, 1].

<!-- example: table/reference/atlas_ts/ewm_6.cpp -->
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
    std::cout << data.ts().ewm(0.0).frame(0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "ewm: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
ewm: Atlas::ts().ewm: alpha must be in (0, 1]
```
<!-- /example -->

### Example 7

A feature that is not numeric is left out of the result.

<!-- example: table/reference/atlas_ts/ewm_7.cpp -->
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
  std::cout << data.ts().ewm(0.5).frame(0) << "\n";
  return 0;
}
```

Output

```text
==================
     | price      
------------------
0    | 100        
1    | 106.6666667
------------------
[2 cs x 1 feat]
```
<!-- /example -->

### Example 8

An error: no feature is numeric.

<!-- example: table/reference/atlas_ts/ewm_8.cpp -->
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
    std::cout << data.ts().ewm(0.5).frame(0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "ewm: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
ewm: Atlas::ts: no features supplied; current frame contains no numeric Series feature to bind. Select time-series value feature(s) first, e.g. atlas.features({"price"}).ts()
```
<!-- /example -->

### Example 9

An error: an atlas declared without a value cannot be used.

<!-- example: table/reference/atlas_ts/ewm_9.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::table::Atlas;

int main() {
  const Atlas data;
  try {
    std::cout << data.ts().ewm(0.5).frame(0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "ewm: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
ewm: Atlas::ts: atlas is undefined. It has no value: it was declared without one, or its value was moved to another variable. Give it a value before passing it.
```
<!-- /example -->

## See Also

- [`returns`](returns.md): a neighbour
- [`log_returns`](log_returns.md): a neighbour
- [`diff`](diff.md): a neighbour
- [`lag`](lag.md): a neighbour
- [`lead`](lead.md): a neighbour

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="diff.html">
    <span class="label">Previous</span>
    <span class="title">diff</span>
  </a>
  <a class="next-link" href="expanding.html">
    <span class="label">Next</span>
    <span class="title">expanding</span>
  </a>
</div>
