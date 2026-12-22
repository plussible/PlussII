<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: f780f5a72430 -->

# AtlasTsAccessor::log_returns

[Back to AtlasTsAccessor API Reference](../../atlas_ts_accessor_api_reference)

## Signature

```cpp
pluss::table::Atlas pluss::table::AtlasTsAccessor::log_returns(std::int64_t periods = 1) const
```

## What It Does

Gives the logarithmic return of each case against the case `periods` positions earlier: `log(x[i] / x[i - periods])`. The first `periods` cases of each frame are missing.

## Parameters

| Parameter | Meaning |
|---|---|
| `periods` | How many positions to look back (default 1). Must be positive. |

## Returns

An `Atlas` of the same shape holding the log returns.

## Errors

Raises `pluss::Error` when a frame has no numeric feature (a feature that is not numeric is left out of the result), and when the atlas was declared without a value.

## Practical Examples

### Example 1

One-step log returns, the default.

<!-- example: table/reference/atlas_ts/log_returns_1.cpp -->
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
  std::cout << data.ts().log_returns().frame(0) << "\n";
  return 0;
}
```

Output

```text
====================
     | price        
--------------------
0    | NULL         
1    |  0.0953101798
2    | -0.1053605157
3    |  0.1923718926
--------------------
[4 cs x 1 feat]
```
<!-- /example -->

### Example 2

Two-step log returns.

<!-- example: table/reference/atlas_ts/log_returns_2.cpp -->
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
  std::cout << data.ts().log_returns(2).frame(0) << "\n";
  return 0;
}
```

Output

```text
=====================
     | price         
---------------------
0    | NULL          
1    | NULL          
2    | -0.01005033585
3    |  0.08701137699
---------------------
[4 cs x 1 feat]
```
<!-- /example -->

### Example 3

A missing value makes the returns that use it missing.

<!-- example: table/reference/atlas_ts/log_returns_3.cpp -->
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
  std::cout << data.ts().log_returns().frame(0) << "\n";
  return 0;
}
```

Output

```text
===================
     | price       
-------------------
0    | NULL        
1    | NULL        
2    | NULL        
3    | 0.1923718926
-------------------
[4 cs x 1 feat]
```
<!-- /example -->

### Example 4

A feature that is not numeric is left out of the result.

<!-- example: table/reference/atlas_ts/log_returns_4.cpp -->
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
  std::cout << data.ts().log_returns(1).frame(0) << "\n";
  return 0;
}
```

Output

```text
===================
     | price       
-------------------
0    | NULL        
1    | 0.0953101798
-------------------
[2 cs x 1 feat]
```
<!-- /example -->

### Example 5

An error: no feature is numeric.

<!-- example: table/reference/atlas_ts/log_returns_5.cpp -->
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
    std::cout << data.ts().log_returns(1).frame(0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "log_returns: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
log_returns: Atlas::ts: no features supplied; current frame contains no numeric Series feature to bind. Select time-series value feature(s) first, e.g. atlas.features({"price"}).ts()
```
<!-- /example -->

### Example 6

An error: an atlas declared without a value cannot be used.

<!-- example: table/reference/atlas_ts/log_returns_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::table::Atlas;

int main() {
  const Atlas data;
  try {
    std::cout << data.ts().log_returns(1).frame(0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "log_returns: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
log_returns: Atlas::ts: atlas is undefined. It has no value: it was declared without one, or its value was moved to another variable. Give it a value before passing it.
```
<!-- /example -->

## See Also

- [`returns`](returns.md): a neighbour
- [`diff`](diff.md): a neighbour
- [`lag`](lag.md): a neighbour
- [`lead`](lead.md): a neighbour
- [`rolling`](rolling.md): a neighbour

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="lead.html">
    <span class="label">Previous</span>
    <span class="title">lead</span>
  </a>
  <a class="next-link" href="resample.html">
    <span class="label">Next</span>
    <span class="title">resample</span>
  </a>
</div>
