<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 59f60fb6476b -->

# Stream::cumsum

[Back to Stream API Reference](../../stream_api_reference)

## Signature

```cpp
pluss::kindle::Stream pluss::kindle::Stream::cumsum(bool skip_nulls = true) const
```

## What It Does

A new stream of the same length in which every position holds the sum of the values up to and including it. Use `scan` to choose the statistic as a value, and `sum` for the final result only.

## Parameters

| Parameter | Meaning |
|---|---|
| `skip_nulls` | True (the default) keeps a missing position missing and continues after it. False makes every position from the first missing one on missing. |

## Returns

A new `Stream` of numbers with the same length and labels.

## Errors

Raises `pluss::Error` when the stream holds text, times or durations and when the stream was declared without a value.

## Practical Examples

### Example 1

Each position holds the total.

<!-- example: kindle/reference/stream/cumsum_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  std::cout << data.cumsum().to_string() << "\n";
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

### Example 2

By default a missing position stays missing and the running result carries on after it. With `skip_nulls` false, everything from the first missing position on is missing.

<!-- example: kindle/reference/stream/cumsum_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto gaps = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}), pluss::make_series({true, false, true, true, false}));
  std::cout << gaps.cumsum().to_string() << "\n";
  std::cout << gaps.cumsum(false).to_string() << "\n";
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

Integers stay whole numbers, and true and false values count as 1 and 0.

<!-- example: kindle/reference/stream/cumsum_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto counts = Stream(pluss::make_series(std::vector<std::int64_t>{3, 1, 4}, {3}));
  const auto flags = Stream(pluss::make_series({true, false, true}));
  std::cout << counts.cumsum().to_string() << "\n";
  std::cout << flags.cumsum().to_string() << "\n";
  return 0;
}
```

Output

```text
0  3
1  4
2  8
ptype: Series
0  1
1  1
2  2
ptype: Series
```
<!-- /example -->

### Example 4

A NaN is a value and stays in the running result.

<!-- example: kindle/reference/stream/cumsum_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>
#include <limits>

using pluss::kindle::Stream;

int main() {
  const double nan = std::numeric_limits<double>::quiet_NaN();
  const auto data = Stream(pluss::make_series({3.0, nan, 4.0}));
  std::cout << data.cumsum().to_string() << "\n";
  return 0;
}
```

Output

```text
0  3
1  NaN
2  NaN
ptype: Series
```
<!-- /example -->

### Example 5

An error: text, times and durations have no running result.

<!-- example: kindle/reference/stream/cumsum_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto words = Stream(pluss::make_note({"pear", "apple", "fig"}));
  try {
    std::cout << words.cumsum().to_string() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "text: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
text: Stream::cumsum: expected a real numeric Series Stream
```
<!-- /example -->

### Example 6

An error: a stream declared without a value has nothing to work on.

<!-- example: kindle/reference/stream/cumsum_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  Stream nothing;
  try {
    std::cout << nothing.cumsum().to_string() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "cumsum: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
cumsum: Stream: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`cumprod`](cumprod.md): another running result
- [`cummin`](cummin.md): another running result
- [`cummax`](cummax.md): another running result
- [`scan`](scan.md): choose the statistic
- [`sum`](sum.md): the final result only

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="cumprod.html">
    <span class="label">Previous</span>
    <span class="title">cumprod</span>
  </a>
  <a class="next-link" href="defined.html">
    <span class="label">Next</span>
    <span class="title">defined</span>
  </a>
</div>
