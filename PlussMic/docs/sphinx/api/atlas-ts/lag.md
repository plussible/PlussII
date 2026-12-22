<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 44ac0d705b39 -->

# AtlasTsAccessor::lag

[Back to AtlasTsAccessor API Reference](../../atlas_ts_accessor_api_reference)

## Signature

```cpp
pluss::table::Atlas pluss::table::AtlasTsAccessor::lag(std::int64_t periods = 1) const
```

## What It Does

Moves the values later by `periods` positions: each case shows the value `periods` earlier. The first `periods` cases are missing.

## Parameters

| Parameter | Meaning |
|---|---|
| `periods` | How many positions to look back (default 1). Must be positive. |

## Returns

An `Atlas` of the same shape holding the lagged values.

## Errors

Raises `pluss::Error` when a frame has no numeric feature (a feature that is not numeric is left out of the result), and when the atlas was declared without a value.

## Practical Examples

### Example 1

One position later, the default.

<!-- example: table/reference/atlas_ts/lag_1.cpp -->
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
  std::cout << data.ts().lag().frame(0) << "\n";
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
2    | 110  
3    | 99   
------------
[4 cs x 1 feat]
```
<!-- /example -->

### Example 2

Two positions later.

<!-- example: table/reference/atlas_ts/lag_2.cpp -->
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
  std::cout << data.ts().lag(2).frame(0) << "\n";
  return 0;
}
```

Output

```text
============
     | price
------------
0    | NULL 
1    | NULL 
2    | 100  
3    | 110  
------------
[4 cs x 1 feat]
```
<!-- /example -->

### Example 3

Each frame is lagged on its own.

<!-- example: table/reference/atlas_ts/lag_3.cpp -->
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
  std::cout << data.ts().lag().frame(1) << "\n";
  return 0;
}
```

Output

```text
============
     | price
------------
0    | NULL 
1    | 50   
2    | 55   
3    | 60   
------------
[4 cs x 1 feat]
```
<!-- /example -->

### Example 4

A feature that is not numeric is left out of the result.

<!-- example: table/reference/atlas_ts/lag_4.cpp -->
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
  std::cout << data.ts().lag(1).frame(0) << "\n";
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
------------
[2 cs x 1 feat]
```
<!-- /example -->

### Example 5

An error: no feature is numeric.

<!-- example: table/reference/atlas_ts/lag_5.cpp -->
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
    std::cout << data.ts().lag(1).frame(0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "lag: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
lag: Atlas::ts: no features supplied; current frame contains no numeric Series feature to bind. Select time-series value feature(s) first, e.g. atlas.features({"price"}).ts()
```
<!-- /example -->

### Example 6

An error: an atlas declared without a value cannot be used.

<!-- example: table/reference/atlas_ts/lag_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::table::Atlas;

int main() {
  const Atlas data;
  try {
    std::cout << data.ts().lag(1).frame(0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "lag: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
lag: Atlas::ts: atlas is undefined. It has no value: it was declared without one, or its value was moved to another variable. Give it a value before passing it.
```
<!-- /example -->

## See Also

- [`returns`](returns.md): a neighbour
- [`log_returns`](log_returns.md): a neighbour
- [`diff`](diff.md): a neighbour
- [`lead`](lead.md): a neighbour
- [`rolling`](rolling.md): a neighbour

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="fill_gaps.html">
    <span class="label">Previous</span>
    <span class="title">fill_gaps</span>
  </a>
  <a class="next-link" href="lead.html">
    <span class="label">Next</span>
    <span class="title">lead</span>
  </a>
</div>
