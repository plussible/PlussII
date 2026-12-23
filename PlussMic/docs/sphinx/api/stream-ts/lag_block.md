<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 4851a884b6d3 -->

# StreamTimeSeriesAccessor::lag_block

[Back to StreamTimeSeriesAccessor API Reference](../../stream_ts_accessor_api_reference)

## Signature

```cpp
pluss::kindle::Catalog pluss::kindle::StreamTimeSeriesAccessor::lag_block(pluss::msharp::RangeView::Int lags) const
```

## What It Does

Shifts the stream by several distances at once and returns each shift as its own key, named `lag` followed by the distance. It is `lag` for a list of distances; entries that have no earlier value are missing.

## Parameters

| Parameter | Meaning |
|---|---|
| `lags` | The distances to shift by, in the order given, as a braced list or a vector. At least one is needed. |

## Returns

A `Catalog` with one key for each distance (`lag1`, `lag2`, ...), as long as the stream.

## Errors

Raises `pluss::Error` when `lags` is empty, and when the stream does not hold numbers or was declared without a value.

## Practical Examples

### Example 1

Two lags of a stream.

<!-- example: kindle/reference/stream_ts/lag_block_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({10.0, 20.0, 15.0, 30.0, 25.0}));
  std::cout << data.ts().lag_block({1, 2}) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=2
keys: [lag1, lag2]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
lag1                     | Series       | Series[float64]  | 5       | [NULL, 10, 20, ..., 30]                          
lag2                     | Series       | Series[float64]  | 5       | [NULL, NULL, 10, ..., 15]                        
========================================================================================================================
```
<!-- /example -->

### Example 2

One lag gives a catalog of one key.

<!-- example: kindle/reference/stream_ts/lag_block_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({10.0, 20.0, 15.0, 30.0, 25.0}));
  std::cout << data.ts().lag_block({3}) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=1
keys: [lag3]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
lag3                     | Series       | Series[float64]  | 5       | [NULL, NULL, NULL, ..., 20]                      
========================================================================================================================
```
<!-- /example -->

### Example 3

A missing entry stays missing in every lag that reaches it.

<!-- example: kindle/reference/stream_ts/lag_block_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({1.0, 2.0, 3.0, 4.0}), pluss::make_series({true, false, true, true}));
  std::cout << data.ts().lag_block({1, 2}) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=2
keys: [lag1, lag2]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
lag1                     | Series       | Series[float64]  | 4       | [NULL, 1, NULL, 3]                               
lag2                     | Series       | Series[float64]  | 4       | [NULL, NULL, 1, NULL]                            
========================================================================================================================
```
<!-- /example -->

### Example 4

An empty list of lags raises.

<!-- example: kindle/reference/stream_ts/lag_block_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({10.0, 20.0, 15.0, 30.0, 25.0}));
  try {
    std::cout << data.ts().lag_block(std::vector<std::int64_t>{}) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "lag_block: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
lag_block: TimeSeriesAccessor::lag_block: expected at least one lag
```
<!-- /example -->

### Example 5

A stream of text raises.

<!-- example: kindle/reference/stream_ts/lag_block_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_note({"a", "b"}));
  try {
    std::cout << data.ts().lag_block({1}) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "lag_block: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
lag_block: TimeSeriesAccessor::lag_block: source must be Series
```
<!-- /example -->

## See Also

- [`StreamTimeSeriesAccessor::lag`](lag.md): one shift.
- [`StreamTimeSeriesAccessor::rolling_block`](rolling_block.md): several windows at once.
