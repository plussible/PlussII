<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 3a3b14b6311d -->

# Atlas::ts

[Back to Atlas API Reference](../../atlas_api_reference)

## Signature

```cpp
pluss::table::AtlasTsAccessor pluss::table::Atlas::ts() const
```

## What It Does

Returns the accessor for time-series operations: returns, differences, lags, rolling and expanding windows, resampling and the rest, each applied to every frame. See [`AtlasTsAccessor`](../../atlas_ts_accessor_api_reference).

## Parameters

None.

## Returns

An `AtlasTsAccessor`.

## Errors

Raises `pluss::Error` when the atlas was declared without a value.

## Practical Examples

### Example 1

The one-step difference of each series.

<!-- example: table/reference/atlas/ts_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::table::Atlas;
using pluss::table::DataFrame;
using pluss::table::Shelf;

int main() {
  const auto data = Atlas({
      DataFrame({{"price", Shelf(pluss::make_series({100.0, 101.0, 103.0, 102.0}))}}, Shelf(pluss::make_timeline({"2024-01-01T00:00:00Z", "2024-01-02T00:00:00Z", "2024-01-03T00:00:00Z", "2024-01-05T00:00:00Z"}))),
      DataFrame({{"price", Shelf(pluss::make_series({50.0, 51.0, 55.0, 54.0}))}}, Shelf(pluss::make_timeline({"2024-01-01T00:00:00Z", "2024-01-02T00:00:00Z", "2024-01-03T00:00:00Z", "2024-01-05T00:00:00Z"}))),
  });
  std::cout << data.ts().diff().frame(0) << "\n";
  return 0;
}
```

Output

```text
==================
           | price
------------------
2024-01-01 | NULL 
2024-01-02 |  1   
2024-01-03 |  2   
2024-01-05 | -1   
------------------
[4 cs x 1 feat]
```
<!-- /example -->

### Example 2

The value one step earlier.

<!-- example: table/reference/atlas/ts_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::table::Atlas;
using pluss::table::DataFrame;
using pluss::table::Shelf;

int main() {
  const auto data = Atlas({
      DataFrame({{"price", Shelf(pluss::make_series({100.0, 101.0, 103.0, 102.0}))}}, Shelf(pluss::make_timeline({"2024-01-01T00:00:00Z", "2024-01-02T00:00:00Z", "2024-01-03T00:00:00Z", "2024-01-05T00:00:00Z"}))),
      DataFrame({{"price", Shelf(pluss::make_series({50.0, 51.0, 55.0, 54.0}))}}, Shelf(pluss::make_timeline({"2024-01-01T00:00:00Z", "2024-01-02T00:00:00Z", "2024-01-03T00:00:00Z", "2024-01-05T00:00:00Z"}))),
  });
  std::cout << data.ts().lag().frame(0) << "\n";
  return 0;
}
```

Output

```text
==================
           | price
------------------
2024-01-01 | NULL 
2024-01-02 | 100  
2024-01-03 | 101  
2024-01-05 | 103  
------------------
[4 cs x 1 feat]
```
<!-- /example -->

### Example 3

A rolling mean over two cases.

<!-- example: table/reference/atlas/ts_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::table::Atlas;
using pluss::table::DataFrame;
using pluss::table::Shelf;

int main() {
  const auto data = Atlas({
      DataFrame({{"price", Shelf(pluss::make_series({100.0, 101.0, 103.0, 102.0}))}}, Shelf(pluss::make_timeline({"2024-01-01T00:00:00Z", "2024-01-02T00:00:00Z", "2024-01-03T00:00:00Z", "2024-01-05T00:00:00Z"}))),
      DataFrame({{"price", Shelf(pluss::make_series({50.0, 51.0, 55.0, 54.0}))}}, Shelf(pluss::make_timeline({"2024-01-01T00:00:00Z", "2024-01-02T00:00:00Z", "2024-01-03T00:00:00Z", "2024-01-05T00:00:00Z"}))),
  });
  std::cout << data.ts().rolling(2).frame(0) << "\n";
  return 0;
}
```

Output

```text
==================
           | price
------------------
2024-01-01 | 100  
2024-01-02 | 100.5
2024-01-03 | 102  
2024-01-05 | 102.5
------------------
[4 cs x 1 feat]
```
<!-- /example -->

### Example 4

An error: an atlas declared without a value cannot be used.

<!-- example: table/reference/atlas/ts_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::table::Atlas;

int main() {
  const Atlas data;
  try {
    std::cout << data.ts().diff().frame(0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "ts: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
ts: Atlas::ts: atlas is undefined. It has no value: it was declared without one, or its value was moved to another variable. Give it a value before passing it.
```
<!-- /example -->

## See Also

- [`tl`](tl.md): time features

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="to_string.html">
    <span class="label">Previous</span>
    <span class="title">to_string</span>
  </a>
  <a class="next-link" href="unique.html">
    <span class="label">Next</span>
    <span class="title">unique</span>
  </a>
</div>
