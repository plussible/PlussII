<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 2b7b63087bee -->

# AtlasTsAccessor::resample

[Back to AtlasTsAccessor API Reference](../../atlas_ts_accessor_api_reference)

## Signature

```cpp
pluss::table::AtlasTsResampler pluss::table::AtlasTsAccessor::resample(std::string_view freq, std::int64_t step = 1) const
```

## What It Does

Groups the cases of every frame into regular periods and returns a resampler: a second call (`mean()`, `sum()`, `asfreq()` and the rest) says how the cases of each period are combined or how empty periods are filled. The period is a frequency text such as `"D"` (day) or `"MS"` (month start) and a `step`, the number of those units in one period. The cases need time labels.

## Parameters

| Parameter | Meaning |
|---|---|
| `freq` | The period unit as text, such as `"D"`, `"MS"`. |
| `step` | How many units make one period (default 1); positive. |

## Returns

An [`AtlasTsResampler`](../../atlas_ts_resampler_api_reference).

## Errors

Raises `pluss::Error` when the frequency is empty, when the step is not positive, when a feature has no time labels, and when the atlas was declared without a value.

## Practical Examples

### Example 1

A daily mean.

<!-- example: table/reference/atlas_ts/resample_1.cpp -->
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
  std::cout << data.ts().resample("D").mean().frame(0) << "\n";
  return 0;
}
```

Output

```text
==================
           | price
------------------
2024-01-01 | 1.5  
2024-01-02 | 3.5  
2024-01-03 | NaN  
2024-01-04 | 5.5  
------------------
[4 cs x 1 feat]
```
<!-- /example -->

### Example 2

A two-day sum: `step` is 2.

<!-- example: table/reference/atlas_ts/resample_2.cpp -->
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
  std::cout << data.ts().resample("D", 2).sum().frame(0) << "\n";
  return 0;
}
```

Output

```text
==================
           | price
------------------
2024-01-01 | 10   
2024-01-03 | 11   
------------------
[2 cs x 1 feat]
```
<!-- /example -->

### Example 3

A monthly last case.

<!-- example: table/reference/atlas_ts/resample_3.cpp -->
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
  std::cout << data.ts().resample("MS").last().frame(0) << "\n";
  return 0;
}
```

Output

```text
==================
           | price
------------------
2024-01-01 | 104  
2024-02-01 | 108  
2024-03-01 | 107  
------------------
[3 cs x 1 feat]
```
<!-- /example -->

### Example 4

An error: an empty frequency.

<!-- example: table/reference/atlas_ts/resample_4.cpp -->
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
    std::cout << data.ts().resample("").mean().frame(0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "resample: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
resample: Atlas::ts().resample: freq cannot be empty
```
<!-- /example -->

### Example 5

An error: a step that is not positive.

<!-- example: table/reference/atlas_ts/resample_5.cpp -->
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
    std::cout << data.ts().resample("D", 0).mean().frame(0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "resample: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
resample: Atlas::ts().resample: step must be positive
```
<!-- /example -->

### Example 6

An error: an atlas declared without a value cannot be used.

<!-- example: table/reference/atlas_ts/resample_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::table::Atlas;

int main() {
  const Atlas data;
  try {
    std::cout << data.ts().resample("D").mean().frame(0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "resample: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
resample: Atlas::ts: atlas is undefined. It has no value: it was declared without one, or its value was moved to another variable. Give it a value before passing it.
```
<!-- /example -->

## See Also

- [`returns`](returns.md): a neighbour
- [`diff`](diff.md): a neighbour
- [`rolling`](rolling.md): a neighbour
- [`fill_gaps`](fill_gaps.md): a neighbour
- [`sort`](sort.md): a neighbour
- [`asfreq`](asfreq.md): resample and fill in one call

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="log_returns.html">
    <span class="label">Previous</span>
    <span class="title">log_returns</span>
  </a>
  <a class="next-link" href="returns.html">
    <span class="label">Next</span>
    <span class="title">returns</span>
  </a>
</div>
