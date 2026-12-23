<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: e022345df4f4 -->

# Stream::cumprod

[Back to Stream API Reference](../../stream_api_reference)

## Signature

```cpp
pluss::kindle::Stream pluss::kindle::Stream::cumprod(bool skip_nulls = true) const
```

## What It Does

A new stream of the same length in which every position holds the product of the values up to and including it. Use `scan` to choose the statistic as a value, and `prod` for the final result only.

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

Each position holds the product.

<!-- example: kindle/reference/stream/cumprod_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  std::cout << data.cumprod().to_string() << "\n";
  return 0;
}
```

Output

```text
0  3
1  3
2  12
3  12
4  60
ptype: Series
```
<!-- /example -->

### Example 2

By default a missing position stays missing and the running result carries on after it. With `skip_nulls` false, everything from the first missing position on is missing.

<!-- example: kindle/reference/stream/cumprod_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto gaps = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}), pluss::make_series({true, false, true, true, false}));
  std::cout << gaps.cumprod().to_string() << "\n";
  std::cout << gaps.cumprod(false).to_string() << "\n";
  return 0;
}
```

Output

```text
0  3
1  NULL
2  12
3  12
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

<!-- example: kindle/reference/stream/cumprod_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto counts = Stream(pluss::make_series(std::vector<std::int64_t>{3, 1, 4}, {3}));
  const auto flags = Stream(pluss::make_series({true, false, true}));
  std::cout << counts.cumprod().to_string() << "\n";
  std::cout << flags.cumprod().to_string() << "\n";
  return 0;
}
```

Output

```text
0  3
1  3
2  12
ptype: Series
0  1
1  0
2  0
ptype: Series
```
<!-- /example -->

### Example 4

A NaN is a value and stays in the running result.

<!-- example: kindle/reference/stream/cumprod_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>
#include <limits>

using pluss::kindle::Stream;

int main() {
  const double nan = std::numeric_limits<double>::quiet_NaN();
  const auto data = Stream(pluss::make_series({3.0, nan, 4.0}));
  std::cout << data.cumprod().to_string() << "\n";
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

<!-- example: kindle/reference/stream/cumprod_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto words = Stream(pluss::make_note({"pear", "apple", "fig"}));
  try {
    std::cout << words.cumprod().to_string() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "text: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
text: Stream::cumprod: expected a real numeric Series Stream
```
<!-- /example -->

### Example 6

An error: a stream declared without a value has nothing to work on.

<!-- example: kindle/reference/stream/cumprod_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  Stream nothing;
  try {
    std::cout << nothing.cumprod().to_string() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "cumprod: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
cumprod: Stream: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`cumsum`](cumsum.md): another running result
- [`cummin`](cummin.md): another running result
- [`cummax`](cummax.md): another running result
- [`scan`](scan.md): choose the statistic
- [`prod`](prod.md): the final result only

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="cummin.html">
    <span class="label">Previous</span>
    <span class="title">cummin</span>
  </a>
  <a class="next-link" href="cumsum.html">
    <span class="label">Next</span>
    <span class="title">cumsum</span>
  </a>
</div>
