<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 5836ce0cd1f0 -->

# Stream::scan

[Back to Stream API Reference](../../stream_api_reference)

## Signature

```cpp
pluss::kindle::Stream pluss::kindle::Stream::scan(pluss::table::ScanStatistic statistic, bool skip_nulls = true) const
```

## What It Does

A running result at every position, with the statistic passed as a value. `scan(pluss::table::ScanStatistic::Sum)` is `cumsum`, and likewise for the other three.

## Parameters

| Parameter | Meaning |
|---|---|
| `statistic` | `pluss::table::ScanStatistic::Sum`, `Product`, `Minimum` or `Maximum`. |
| `skip_nulls` | As in `cumsum`: true (the default) continues after a missing position, false leaves every later position missing. |

## Returns

A new `Stream` of numbers with the same length and labels.

## Errors

Raises `pluss::Error` when the stream holds text, times or durations and when the stream was declared without a value.

## Practical Examples

### Example 1

The four statistics.

<!-- example: kindle/reference/stream/scan_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  std::cout << data.scan(pluss::table::ScanStatistic::Sum).to_string() << "\n";
  std::cout << data.scan(pluss::table::ScanStatistic::Product).to_string() << "\n";
  std::cout << data.scan(pluss::table::ScanStatistic::Minimum).to_string() << "\n";
  std::cout << data.scan(pluss::table::ScanStatistic::Maximum).to_string() << "\n";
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
0  3
1  3
2  12
3  12
4  60
ptype: Series
0  3
1  1
2  1
3  1
4  1
ptype: Series
0  3
1  3
2  4
3  4
4  5
ptype: Series
```
<!-- /example -->

### Example 2

`skip_nulls` decides what a missing position does to the rest.

<!-- example: kindle/reference/stream/scan_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto gaps = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}), pluss::make_series({true, false, true, true, false}));
  std::cout << gaps.scan(pluss::table::ScanStatistic::Sum).to_string() << "\n";
  std::cout << gaps.scan(pluss::table::ScanStatistic::Sum, false).to_string() << "\n";
  return 0;
}
```

Output

```text
0  3
1  NULL
2  7
3  8
4  NULL
ptype: Series
0  3
1  NULL
2  NULL
3  NULL
4  NULL
ptype: Series
```
<!-- /example -->

### Example 3

The statistic is a value, so a program can pick it while it runs.

<!-- example: kindle/reference/stream/scan_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  for (const auto statistic : {pluss::table::ScanStatistic::Sum, pluss::table::ScanStatistic::Maximum}) {
    std::cout << data.scan(statistic).to_string() << "\n";
  }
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
0  3
1  3
2  4
3  4
4  5
ptype: Series
```
<!-- /example -->

### Example 4

An error: text has no running result.

<!-- example: kindle/reference/stream/scan_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto words = Stream(pluss::make_note({"pear", "apple", "fig"}));
  try {
    std::cout << words.scan(pluss::table::ScanStatistic::Sum).to_string() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "text: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
text: Stream::scan: expected a real numeric Series Stream
```
<!-- /example -->

### Example 5

An error: a stream declared without a value has nothing to work on.

<!-- example: kindle/reference/stream/scan_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  Stream nothing;
  try {
    std::cout << nothing.scan(pluss::table::ScanStatistic::Sum).to_string() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "scan: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
scan: Stream: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`cumsum`](cumsum.md): running sum
- [`cumprod`](cumprod.md): running product
- [`cummin`](cummin.md): running minimum
- [`cummax`](cummax.md): running maximum

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="sample.html">
    <span class="label">Previous</span>
    <span class="title">sample</span>
  </a>
  <a class="next-link" href="scribbelize.html">
    <span class="label">Next</span>
    <span class="title">scribbelize</span>
  </a>
</div>
