<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 799bf39dca81 -->

# Stream::kurtosis

[Back to Stream API Reference](../../stream_api_reference)

## Signature

```cpp
pluss::kindle::StreamValue pluss::kindle::Stream::kurtosis(std::int64_t min_count = 4) const
```

## What It Does

How heavy the tails of the present values are compared with a bell-shaped distribution, which gives 0. Positive means heavier tails, negative means lighter ones. The estimate is corrected for the size of the sample.

## Parameters

| Parameter | Meaning |
|---|---|
| `min_count` | The fewest present values that give a result. Values below 4 act as 4. |

## Returns

`StreamValue`, a single value. Read it with `to_dbl()`, `to_int()` or `to_str()`, or take the Pluss value with `as_series()`, `as_note()`, `as_timeline()` or `as_duration()`. Too few values give a missing value: the value inside it is null (`stream().nnull()` is 1).

## Errors

Raises `pluss::Error` when the stream holds text, times or durations and when the stream was declared without a value.

## Practical Examples

### Example 1

A set with one large value, and a symmetric one.

<!-- example: kindle/reference/stream/kurtosis_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto tail = Stream(pluss::make_series({1.0, 1.0, 2.0, 2.0, 12.0}));
  const auto even = Stream(pluss::make_series({1.0, 2.0, 3.0, 4.0, 5.0}));
  std::cout << "long tail: " << tail.kurtosis().to_dbl() << "\n";
  std::cout << "symmetric: " << even.kurtosis().to_dbl() << "\n";
  return 0;
}
```

Output

```text
long tail: 4.77729
symmetric: -1.2
```
<!-- /example -->

### Example 2

`min_count` asks for more values than the 4 the formula needs.

<!-- example: kindle/reference/stream/kurtosis_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  const auto enough = data.kurtosis(5);
  const auto short_of_values = data.kurtosis(6);
  std::cout << "5 of 5: " << enough.to_dbl() << "\n";
  std::cout << "6 asked: " << (short_of_values.stream().nnull() == 1 ? "NULL" : "a value") << "\n";
  return 0;
}
```

Output

```text
5 of 5: -2.32422
6 asked: NULL
```
<!-- /example -->

### Example 3

With fewer than 4 values there is no result, and equal values give 0.

<!-- example: kindle/reference/stream/kurtosis_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto two = Stream(pluss::make_series({2.0, 3.0}));
  const auto flat = Stream(pluss::make_series({2.0, 2.0, 2.0, 2.0}));
  const auto result = two.kurtosis();
  std::cout << "two values: " << (result.stream().nnull() == 1 ? "NULL" : "a value") << "\n";
  std::cout << "equal values: " << flat.kurtosis().to_dbl() << "\n";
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

<!-- example: kindle/reference/stream/kurtosis_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto gaps = Stream(pluss::make_series({1.0, 2.0, 9.0, 2.0, 1.0, 7.0}), pluss::make_series({true, true, true, true, true, false}));
  const auto words = Stream(pluss::make_note({"pear", "apple", "fig"}));
  std::cout << "with gaps: " << gaps.kurtosis().to_dbl() << "\n";
  try {
    std::cout << "kurtosis: " << words.kurtosis().to_dbl() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "text: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
with gaps: 4.57089
kurtosis: text: Stream::kurtosis: expected a real numeric Series Stream
```
<!-- /example -->

### Example 5

An error: a stream declared without a value has nothing to work on.

<!-- example: kindle/reference/stream/kurtosis_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  Stream nothing;
  try {
    std::cout << "kurtosis: " << nothing.kurtosis().to_dbl() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "kurtosis: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
kurtosis: kurtosis: Stream: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`skew`](skew.md): another shape measure
- [`var`](var.md): spread
- [`std`](std.md): spread
- [`mean`](mean.md): centre
- [`percentiles`](percentiles.md): points of the distribution

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="kindelize.html">
    <span class="label">Previous</span>
    <span class="title">kindelize</span>
  </a>
  <a class="next-link" href="label.html">
    <span class="label">Next</span>
    <span class="title">label</span>
  </a>
</div>
