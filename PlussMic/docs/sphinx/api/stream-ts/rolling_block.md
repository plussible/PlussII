<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: f5a4b3434b0b -->

# StreamTimeSeriesAccessor::rolling_block

[Back to StreamTimeSeriesAccessor API Reference](../../stream_ts_accessor_api_reference)

## Signature

```cpp
pluss::kindle::Catalog pluss::kindle::StreamTimeSeriesAccessor::rolling_block(pluss::msharp::RangeView::Int windows, const pluss::table::TsRollingBlockOptions& options = {}) const
```

## What It Does

Computes several trailing-window statistics for several window sizes at once and returns each as its own key, named `roll_` followed by the statistic, `_w` and the window size. It takes the windows of `rolling` in one call. The standard deviation and variance divide by n-1, so a window of one value gives NaN.

## Parameters

| Parameter | Meaning |
|---|---|
| `windows` | The window sizes, in the order given. At least one is needed. |
| `options` | A `TsRollingBlockOptions`; its fields are listed below. |

### Fields of `pluss::table::TsRollingBlockOptions`

| Field | Type | Default | Effect and when to change it |
|---|---|---|---|
| `include_mean` | `bool` | `true` | Adds the mean of each window. |
| `include_std` | `bool` | `true` | Adds the standard deviation of each window. |
| `include_min` | `bool` | `false` | Adds the smallest value of each window. |
| `include_max` | `bool` | `false` | Adds the largest value of each window. |
| `include_sum` | `bool` | `false` | Adds the sum of each window. |
| `include_var` | `bool` | `false` | Adds the variance of each window. |
| `min_periods` | `std::int64_t` | `1` | The fewest values a window needs to give a result; below it the entry is missing. Raise it to ask for full windows. |

## Returns

A `Catalog` with one key for each statistic and window, ordered by window and then by mean, standard deviation, minimum, maximum, sum, variance; as long as the stream.

## Errors

Raises `pluss::Error` when `windows` is empty or holds a window that is not positive, and when the stream does not hold numbers or was declared without a value.

## Practical Examples

### Example 1

The mean and standard deviation, the defaults, for two windows.

<!-- example: kindle/reference/stream_ts/rolling_block_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({10.0, 20.0, 15.0, 30.0, 25.0}));
  std::cout << data.ts().rolling_block({2, 3}) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=4
keys: [roll_mean_w2, roll_std_w2, roll_mean_w3, roll_std_w3]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
roll_mean_w2             | Series       | Series[float64]  | 5       | [10, 15, 17.5, ..., 27.5]                        
roll_std_w2              | Series       | Series[float64]  | 5       | [NaN, 7.07106781187, 3.53553390593, ..., 3.53553~
roll_mean_w3             | Series       | Series[float64]  | 5       | [10, 15, 15, ..., 23.3333333333]                 
roll_std_w3              | Series       | Series[float64]  | 5       | [NaN, 7.07106781187, 5, ..., 7.63762615826]      
========================================================================================================================
```
<!-- /example -->

### Example 2

Every statistic for one window.

<!-- example: kindle/reference/stream_ts/rolling_block_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({10.0, 20.0, 15.0, 30.0, 25.0}));
  pluss::table::TsRollingBlockOptions options;
  options.include_min = true;
  options.include_max = true;
  options.include_sum = true;
  options.include_var = true;
  std::cout << data.ts().rolling_block({3}, options) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=6
keys: [roll_mean_w3, roll_std_w3, roll_min_w3, roll_max_w3, roll_sum_w3, roll_var_w3]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
roll_mean_w3             | Series       | Series[float64]  | 5       | [10, 15, 15, ..., 23.3333333333]                 
roll_std_w3              | Series       | Series[float64]  | 5       | [NaN, 7.07106781187, 5, ..., 7.63762615826]      
roll_min_w3              | Series       | Series[float64]  | 5       | [10, 10, 10, ..., 15]                            
roll_max_w3              | Series       | Series[float64]  | 5       | [10, 20, 20, ..., 30]                            
roll_sum_w3              | Series       | Series[float64]  | 5       | [10, 30, 45, ..., 70]                            
roll_var_w3              | Series       | Series[float64]  | 5       | [NaN, 50, 25, ..., 58.3333333333]                
========================================================================================================================
```
<!-- /example -->

### Example 3

Only full windows give a result when `min_periods` equals the window.

<!-- example: kindle/reference/stream_ts/rolling_block_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({10.0, 20.0, 15.0, 30.0, 25.0}));
  pluss::table::TsRollingBlockOptions options;
  options.min_periods = 3;
  std::cout << data.ts().rolling_block({3}, options) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=2
keys: [roll_mean_w3, roll_std_w3]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
roll_mean_w3             | Series       | Series[float64]  | 5       | [NULL, NULL, 15, ..., 23.3333333333]             
roll_std_w3              | Series       | Series[float64]  | 5       | [NULL, NULL, 5, ..., 7.63762615826]              
========================================================================================================================
```
<!-- /example -->

### Example 4

An entry that is missing stays missing in every statistic.

<!-- example: kindle/reference/stream_ts/rolling_block_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({1.0, 2.0, 3.0, 4.0, 5.0}), pluss::make_series({true, true, false, true, true}));
  std::cout << data.ts().rolling_block({2}) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=2
keys: [roll_mean_w2, roll_std_w2]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
roll_mean_w2             | Series       | Series[float64]  | 5       | [1, 1.5, NULL, ..., 4.5]                         
roll_std_w2              | Series       | Series[float64]  | 5       | [NaN, 0.707106781187, NaN, ..., 0.707106781187]  
========================================================================================================================
```
<!-- /example -->

### Example 5

An empty list of windows raises.

<!-- example: kindle/reference/stream_ts/rolling_block_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({10.0, 20.0, 15.0, 30.0, 25.0}));
  try {
    std::cout << data.ts().rolling_block(std::vector<std::int64_t>{}) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "rolling_block: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
rolling_block: TimeSeriesAccessor::rolling_block: expected at least one window
```
<!-- /example -->

## See Also

- [`StreamTimeSeriesAccessor::rolling`](rolling.md): one window and statistic that skips missing entries.
- [`StreamTimeSeriesAccessor::lag_block`](lag_block.md): several lags at once.
