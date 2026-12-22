<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: f85908f71e5a -->

# AtlasTsResampler::asfreq

[Back to AtlasTsResampler API Reference](../../atlas_ts_resampler_api_reference)

## Signature

```cpp
pluss::table::Atlas pluss::table::AtlasTsResampler::asfreq(std::optional<double> fill_value = std::nullopt) const
```

## What It Does

Puts the cases on a regular calendar and leaves a period without a case empty, or fills it with one value. Records are not combined: the value of each period is the case that falls on it.

## Parameters

| Parameter | Meaning |
|---|---|
| `fill_value` | What goes into a period with no case; without it the period is missing. |

## Returns

An `Atlas` on the regular calendar, in every frame.

## Errors

Raises `pluss::Error` when the frequency text is empty or the step is not positive (when `resample` is called), when a feature has no time labels, and when the atlas was declared without a value.

## Practical Examples

### Example 1

Daily periods, where a day without cases is filled.

<!-- example: table/reference/atlas_ts_resampler/asfreq_1.cpp -->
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
  std::cout << data.ts().resample("D").asfreq().frame(0) << "\n";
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
2024-01-03 | NULL 
2024-01-04 | 5    
------------------
[4 cs x 1 feat]
```
<!-- /example -->

### Example 2

Two-day periods.

<!-- example: table/reference/atlas_ts_resampler/asfreq_2.cpp -->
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
  std::cout << data.ts().resample("D", 2).asfreq().frame(0) << "\n";
  return 0;
}
```

Output

```text
==================
           | price
------------------
2024-01-01 | 1    
2024-01-03 | NULL 
------------------
[2 cs x 1 feat]
```
<!-- /example -->

### Example 3

Each frame is resampled on its own.

<!-- example: table/reference/atlas_ts_resampler/asfreq_3.cpp -->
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
  std::cout << data.ts().resample("D").asfreq().frame(1) << "\n";
  return 0;
}
```

Output

```text
==================
           | price
------------------
2024-01-01 | 10   
2024-01-02 | 30   
2024-01-03 | NULL 
2024-01-04 | 50   
------------------
[4 cs x 1 feat]
```
<!-- /example -->

### Example 4

Fill the empty periods with a value.

<!-- example: table/reference/atlas_ts_resampler/asfreq_4.cpp -->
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
  std::cout << data.ts().resample("D").asfreq(0.0).frame(0) << "\n";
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
2024-01-03 | 0    
2024-01-04 | 5    
------------------
[4 cs x 1 feat]
```
<!-- /example -->

### Example 5

An error: an atlas declared without a value cannot be used.

<!-- example: table/reference/atlas_ts_resampler/asfreq_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::table::Atlas;

int main() {
  const Atlas data;
  try {
    std::cout << data.ts().resample("D").asfreq().frame(0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "asfreq: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
asfreq: Atlas::ts: atlas is undefined. It has no value: it was declared without one, or its value was moved to another variable. Give it a value before passing it.
```
<!-- /example -->

## See Also

- [`mean`](mean.md): another way to combine
- [`sum`](sum.md): another way to combine
- [`min`](min.md): another way to combine
- [`max`](max.md): another way to combine
- [`first`](first.md): another way to combine

<div class="pluss-inline-prev-next">
  <a class="next-link" href="bfill.html">
    <span class="label">Next</span>
    <span class="title">bfill</span>
  </a>
</div>
