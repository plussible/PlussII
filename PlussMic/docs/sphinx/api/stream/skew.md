<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: f0f8d4492b38 -->

# Stream::skew

[Back to Stream API Reference](../../stream_api_reference)

## Signature

```cpp
pluss::kindle::StreamValue pluss::kindle::Stream::skew(std::int64_t min_count = 3) const
```

## What It Does

How lopsided the present values are around their mean: 0 for a symmetric set, positive when the long tail is on the high side and negative when it is on the low side. The estimate is corrected for the size of the sample.

## Parameters

| Parameter | Meaning |
|---|---|
| `min_count` | The fewest present values that give a result. Values below 3 act as 3. |

## Returns

`StreamValue`, a single value. Read it with `to_dbl()`, `to_int()` or `to_str()`, or take the Pluss value with `as_series()`, `as_note()`, `as_timeline()` or `as_duration()`. Too few values give a missing value: the value inside it is null (`stream().nnull()` is 1).

## Errors

Raises `pluss::Error` when the stream holds text, times or durations and when the stream was declared without a value.

## Practical Examples

### Example 1

A set with one large value, and a symmetric one.

<!-- example: kindle/reference/stream/skew_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto tail = Stream(pluss::make_series({1.0, 1.0, 2.0, 2.0, 12.0}));
  const auto even = Stream(pluss::make_series({1.0, 2.0, 3.0, 4.0, 5.0}));
  std::cout << "long tail: " << tail.skew().to_dbl() << "\n";
  std::cout << "symmetric: " << even.skew().to_dbl() << "\n";
  return 0;
}
```

Output

```text
long tail: 2.17364
symmetric: 0
```
<!-- /example -->

### Example 2

`min_count` asks for more values than the 3 the formula needs.

<!-- example: kindle/reference/stream/skew_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  const auto enough = data.skew(5);
  const auto short_of_values = data.skew(6);
  std::cout << "5 of 5: " << enough.to_dbl() << "\n";
  std::cout << "6 asked: " << (short_of_values.stream().nnull() == 1 ? "NULL" : "a value") << "\n";
  return 0;
}
```

Output

```text
5 of 5: 0.0524078
6 asked: NULL
```
<!-- /example -->

### Example 3

With fewer than 3 values there is no result, and equal values give 0.

<!-- example: kindle/reference/stream/skew_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto two = Stream(pluss::make_series({2.0, 3.0}));
  const auto flat = Stream(pluss::make_series({2.0, 2.0, 2.0, 2.0}));
  const auto result = two.skew();
  std::cout << "two values: " << (result.stream().nnull() == 1 ? "NULL" : "a value") << "\n";
  std::cout << "equal values: " << flat.skew().to_dbl() << "\n";
  return 0;
}
```

Output

```text
two values: NULL
equal values: 0
```
<!-- /example -->

### Example 4

Missing values are skipped, and text is refused.

<!-- example: kindle/reference/stream/skew_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto gaps = Stream(pluss::make_series({1.0, 2.0, 9.0, 2.0, 1.0, 7.0}), pluss::make_series({true, true, true, true, true, false}));
  const auto words = Stream(pluss::make_note({"pear", "apple", "fig"}));
  std::cout << "with gaps: " << gaps.skew().to_dbl() << "\n";
  try {
    std::cout << "skew: " << words.skew().to_dbl() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "text: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
with gaps: 2.11547
skew: text: Stream::skew: expected a real numeric Series Stream
```
<!-- /example -->

### Example 5

An error: a stream declared without a value has nothing to work on.

<!-- example: kindle/reference/stream/skew_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  Stream nothing;
  try {
    std::cout << "skew: " << nothing.skew().to_dbl() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "skew: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
skew: skew: Stream: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`kurtosis`](kurtosis.md): another shape measure
- [`var`](var.md): spread
- [`std`](std.md): spread
- [`mean`](mean.md): centre
- [`percentiles`](percentiles.md): points of the distribution

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="size.html">
    <span class="label">Previous</span>
    <span class="title">size</span>
  </a>
  <a class="next-link" href="slice.html">
    <span class="label">Next</span>
    <span class="title">slice</span>
  </a>
</div>
