<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 5ecdf2fdabd5 -->

# AtlasTsAccessor::lead

[Back to AtlasTsAccessor API Reference](../../atlas_ts_accessor_api_reference)

## Signature

```cpp
pluss::table::Atlas pluss::table::AtlasTsAccessor::lead(std::int64_t periods = 1) const
```

## What It Does

Moves the values earlier by `periods` positions: each case shows the value `periods` later. The last `periods` cases are missing.

## Parameters

| Parameter | Meaning |
|---|---|
| `periods` | How many positions to look back (default 1). Must be positive. |

## Returns

An `Atlas` of the same shape holding the led values.

## Errors

Raises `pluss::Error` when a frame has no numeric feature (a feature that is not numeric is left out of the result), and when the atlas was declared without a value.

## Practical Examples

### Example 1

One position earlier, the default.

<!-- example: table/reference/atlas_ts/lead_1.cpp -->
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
  std::cout << data.ts().lead().frame(0) << "\n";
  return 0;
}
```

Output

```text
============
     | price
------------
0    | 110  
1    | 99   
2    | 120  
3    | NULL 
------------
[4 cs x 1 feat]
```
<!-- /example -->

### Example 2

Two positions earlier.

<!-- example: table/reference/atlas_ts/lead_2.cpp -->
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
  std::cout << data.ts().lead(2).frame(0) << "\n";
  return 0;
}
```

Output

```text
============
     | price
------------
0    | 99   
1    | 120  
2    | NULL 
3    | NULL 
------------
[4 cs x 1 feat]
```
<!-- /example -->

### Example 3

Each frame is led on its own.

<!-- example: table/reference/atlas_ts/lead_3.cpp -->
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
  std::cout << data.ts().lead().frame(1) << "\n";
  return 0;
}
```

Output

```text
============
     | price
------------
0    | 55   
1    | 60   
2    | 54   
3    | NULL 
------------
[4 cs x 1 feat]
```
<!-- /example -->

### Example 4

A feature that is not numeric is left out of the result.

<!-- example: table/reference/atlas_ts/lead_4.cpp -->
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
  std::cout << data.ts().lead(1).frame(0) << "\n";
  return 0;
}
```

Output

```text
============
     | price
------------
0    | 110  
1    | NULL 
------------
[2 cs x 1 feat]
```
<!-- /example -->

### Example 5

An error: no feature is numeric.

<!-- example: table/reference/atlas_ts/lead_5.cpp -->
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
    std::cout << data.ts().lead(1).frame(0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "lead: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
lead: Atlas::ts: no features supplied; current frame contains no numeric Series feature to bind. Select time-series value feature(s) first, e.g. atlas.features({"price"}).ts()
```
<!-- /example -->

### Example 6

An error: an atlas declared without a value cannot be used.

<!-- example: table/reference/atlas_ts/lead_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::table::Atlas;

int main() {
  const Atlas data;
  try {
    std::cout << data.ts().lead(1).frame(0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "lead: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
lead: Atlas::ts: atlas is undefined. It has no value: it was declared without one, or its value was moved to another variable. Give it a value before passing it.
```
<!-- /example -->

## See Also

- [`returns`](returns.md): a neighbour
- [`log_returns`](log_returns.md): a neighbour
- [`diff`](diff.md): a neighbour
- [`lag`](lag.md): a neighbour
- [`rolling`](rolling.md): a neighbour

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="lag.html">
    <span class="label">Previous</span>
    <span class="title">lag</span>
  </a>
  <a class="next-link" href="log_returns.html">
    <span class="label">Next</span>
    <span class="title">log_returns</span>
  </a>
</div>
