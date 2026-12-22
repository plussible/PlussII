<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 5ae879c44554 -->

# AtlasTsResampler::first

[Back to AtlasTsResampler API Reference](../../atlas_ts_resampler_api_reference)

## Signature

```cpp
pluss::table::Atlas pluss::table::AtlasTsResampler::first() const
```

## What It Does

Gives the first case in each period.

## Parameters

None.

## Returns

An `Atlas` with one case per period, in every frame.

## Errors

Raises `pluss::Error` when the frequency text is empty or the step is not positive (when `resample` is called), when a feature has no time labels, and when the atlas was declared without a value.

## Practical Examples

### Example 1

The first case for each day.

<!-- example: table/reference/atlas_ts_resampler/first_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::table::Atlas;
using pluss::table::DataFrame;
using pluss::table::Shelf;

int main() {
  const auto data = Atlas({
      DataFrame({{"price", Shelf(pluss::make_series({1.0, 2.0, 3.0, 4.0, 5.0, 6.0}))}}, Shelf(pluss::make_timeline({"2024-01-01T00:00:00Z", "2024-01-01T12:00:00Z", "2024-01-02T00:00:00Z", "2024-01-02T12:00:00Z", "2024-01-04T00:00:00Z", "2024-01-04T12:00:00Z"}))),
      DataFrame({{"price", Shelf(pluss::make_series({10.0, 20.0, 30.0, 40.0, 50.0, 60.0}))}}, Shelf(pluss::make_timeline({"2024-01-01T00:00:00Z", "2024-01-01T12:00:00Z", "2024-01-02T00:00:00Z", "2024-01-02T12:00:00Z", "2024-01-04T00:00:00Z", "2024-01-04T12:00:00Z"}))),
  });
  std::cout << data.ts().resample("D").first().frame(0) << "\n";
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
2024-01-03 | NaN  
2024-01-04 | 5    
------------------
[4 cs x 1 feat]
```
<!-- /example -->

### Example 2

The first case for each two days (`step` 2).

<!-- example: table/reference/atlas_ts_resampler/first_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::table::Atlas;
using pluss::table::DataFrame;
using pluss::table::Shelf;

int main() {
  const auto data = Atlas({
      DataFrame({{"price", Shelf(pluss::make_series({1.0, 2.0, 3.0, 4.0, 5.0, 6.0}))}}, Shelf(pluss::make_timeline({"2024-01-01T00:00:00Z", "2024-01-01T12:00:00Z", "2024-01-02T00:00:00Z", "2024-01-02T12:00:00Z", "2024-01-04T00:00:00Z", "2024-01-04T12:00:00Z"}))),
      DataFrame({{"price", Shelf(pluss::make_series({10.0, 20.0, 30.0, 40.0, 50.0, 60.0}))}}, Shelf(pluss::make_timeline({"2024-01-01T00:00:00Z", "2024-01-01T12:00:00Z", "2024-01-02T00:00:00Z", "2024-01-02T12:00:00Z", "2024-01-04T00:00:00Z", "2024-01-04T12:00:00Z"}))),
  });
  std::cout << data.ts().resample("D", 2).first().frame(0) << "\n";
  return 0;
}
```

Output

```text
==================
           | price
------------------
2024-01-01 | 1    
2024-01-03 | 5    
------------------
[2 cs x 1 feat]
```
<!-- /example -->

### Example 3

The first case for each month, starting on the first.

<!-- example: table/reference/atlas_ts_resampler/first_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::table::Atlas;
using pluss::table::DataFrame;
using pluss::table::Shelf;

int main() {
  const auto data = Atlas({
      DataFrame({{"price", Shelf(pluss::make_series({100.0, 104.0, 108.0, 107.0}))}}, Shelf(pluss::make_timeline({"2024-01-05T00:00:00Z", "2024-01-20T00:00:00Z", "2024-02-03T00:00:00Z", "2024-03-02T00:00:00Z"}))),
  });
  std::cout << data.ts().resample("MS").first().frame(0) << "\n";
  return 0;
}
```

Output

```text
==================
           | price
------------------
2024-01-01 | 100  
2024-02-01 | 108  
2024-03-01 | 107  
------------------
[3 cs x 1 feat]
```
<!-- /example -->

### Example 4

An error: cases with no time labels cannot be put into periods.

<!-- example: table/reference/atlas_ts_resampler/first_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::table::Atlas;
using pluss::table::DataFrame;
using pluss::table::Shelf;

int main() {
  const auto data = Atlas({
      DataFrame({{"price", Shelf(pluss::make_series({1.0, 2.0, 3.0}))}}),
  });
  try {
    std::cout << data.ts().resample("D").first().frame(0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "first: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
first: Atlas::ts().resample: cases must be Timeline. Set the case labels of each frame to a timeline first, with frame.label().set("date")
```
<!-- /example -->

### Example 5

An error: the step must be positive.

<!-- example: table/reference/atlas_ts_resampler/first_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::table::Atlas;
using pluss::table::DataFrame;
using pluss::table::Shelf;

int main() {
  const auto data = Atlas({
      DataFrame({{"price", Shelf(pluss::make_series({1.0, 2.0, 3.0, 4.0, 5.0, 6.0}))}}, Shelf(pluss::make_timeline({"2024-01-01T00:00:00Z", "2024-01-01T12:00:00Z", "2024-01-02T00:00:00Z", "2024-01-02T12:00:00Z", "2024-01-04T00:00:00Z", "2024-01-04T12:00:00Z"}))),
      DataFrame({{"price", Shelf(pluss::make_series({10.0, 20.0, 30.0, 40.0, 50.0, 60.0}))}}, Shelf(pluss::make_timeline({"2024-01-01T00:00:00Z", "2024-01-01T12:00:00Z", "2024-01-02T00:00:00Z", "2024-01-02T12:00:00Z", "2024-01-04T00:00:00Z", "2024-01-04T12:00:00Z"}))),
  });
  try {
    std::cout << data.ts().resample("D", 0).first().frame(0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "first: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
first: Atlas::ts().resample: step must be positive
```
<!-- /example -->

### Example 6

An error: an atlas declared without a value cannot be used.

<!-- example: table/reference/atlas_ts_resampler/first_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::table::Atlas;

int main() {
  const Atlas data;
  try {
    std::cout << data.ts().resample("D").first().frame(0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "first: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
first: Atlas::ts: atlas is undefined. It has no value: it was declared without one, or its value was moved to another variable. Give it a value before passing it.
```
<!-- /example -->

## See Also

- [`mean`](mean.md): another way to combine
- [`sum`](sum.md): another way to combine
- [`min`](min.md): another way to combine
- [`max`](max.md): another way to combine
- [`last`](last.md): another way to combine

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="ffill.html">
    <span class="label">Previous</span>
    <span class="title">ffill</span>
  </a>
  <a class="next-link" href="last.html">
    <span class="label">Next</span>
    <span class="title">last</span>
  </a>
</div>
