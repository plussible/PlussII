<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 7308505a9b38 -->

# Stream::ts

[Back to Stream API Reference](../../stream_api_reference)

## Signature

```cpp
StreamTimeSeriesAccessor pluss::kindle::Stream::ts() const
```

## What It Does

Opens the time-series accessor: differences, returns, lags and windows that follow the order of the values.

## Parameters

None.

## Returns

A `pluss::kindle::StreamTimeSeriesAccessor`.

## Errors

Raises `pluss::Error` when a method is given an unusable argument or values it cannot work on.

## Practical Examples

### Example 1

Change from the value before.

<!-- example: kindle/reference/stream/ts_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  std::cout << data.ts().diff(1).to_string() << "\n";
  return 0;
}
```

Output

```text
0  NULL
1  -2
2  3
3  -3
4  4
ptype: Series
```
<!-- /example -->

### Example 2

Earlier and later values.

<!-- example: kindle/reference/stream/ts_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  std::cout << data.ts().lag(1).to_string() << "\n";
  std::cout << data.ts().lead(1).to_string() << "\n";
  return 0;
}
```

Output

```text
0  NULL
1  3
2  1
3  4
4  1
ptype: Series
0  1
1  4
2  1
3  5
4  NULL
ptype: Series
```
<!-- /example -->

### Example 3

A moving average over two values.

<!-- example: kindle/reference/stream/ts_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  std::cout << data.ts().rolling(2, pluss::table::WindowStatistic::Mean).to_string() << "\n";
  return 0;
}
```

Output

```text
0  3
1  2
2  2.5
3  2.5
4  3
ptype: Series
```
<!-- /example -->

### Example 4

Growth over everything so far.

<!-- example: kindle/reference/stream/ts_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  std::cout << data.ts().expanding(pluss::table::WindowStatistic::Sum).to_string() << "\n";
  return 0;
}
```

Output

```text
0  3
1  4
2  8
3  9
4  14
ptype: Series
```
<!-- /example -->

### Example 5

An error: a window must be positive.

<!-- example: kindle/reference/stream/ts_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  try {
    std::cout << data.ts().rolling(0, pluss::table::WindowStatistic::Mean).to_string() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "ts: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
ts: Stream::moving: window must be > 0
```
<!-- /example -->

## See Also

- [`window`](window.md): a single window call
- [`shift`](shift.md): move values

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="truediv.html">
    <span class="label">Previous</span>
    <span class="title">truediv</span>
  </a>
  <a class="next-link" href="unique.html">
    <span class="label">Next</span>
    <span class="title">unique</span>
  </a>
</div>
