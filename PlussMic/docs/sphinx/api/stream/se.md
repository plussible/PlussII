<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 5b5785a256b4 -->

# Stream::se

[Back to Stream API Reference](../../stream_api_reference)

## Signature

```cpp
pluss::kindle::StreamValue pluss::kindle::Stream::se(pluss::table::ErrorTarget target = pluss::table::ErrorTarget::Mean, const pluss::table::StatisticOptions& options =
```

## What It Does

The standard error of the mean: how precisely the average of the present values is known. It shrinks as the number of values grows, where `std` does not.

## Parameters

| Parameter | Meaning |
|---|---|
| `target` | Which summary the error belongs to. Only `pluss::table::ErrorTarget::Mean` (the default) is available. |
| `options` | `ddof` (default 1) and `min_count` (default 1), as in `var`. |

## Returns

`StreamValue`, a single value. Read it with `to_dbl()`, `to_int()` or `to_str()`, or take the Pluss value with `as_series()`, `as_note()`, `as_timeline()` or `as_duration()`. Too few values give a missing value: the value inside it is null (`stream().nnull()` is 1).

## Errors

Raises `pluss::Error` for `ErrorTarget::Median`, when the stream holds text, times or durations, when `ddof` or `min_count` is negative, and when the stream was declared without a value.

## Practical Examples

### Example 1

The standard error of the mean, the standard deviation divided by the square root of the number of values.

<!-- example: kindle/reference/stream/se_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  std::cout << "se: " << data.se().to_dbl() << "\n";
  std::cout << "std: " << data.std().to_dbl() << "\n";
  return 0;
}
```

Output

```text
se: 0.8
std: 1.78885
```
<!-- /example -->

### Example 2

`ErrorTarget::Mean` is the only target that is available, and `StatisticOptions` sets the divisor.

<!-- example: kindle/reference/stream/se_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  pluss::table::StatisticOptions options;
  options.ddof = 0;
  std::cout << "ddof 0: " << data.se(pluss::table::ErrorTarget::Mean, options).to_dbl() << "\n";
  return 0;
}
```

Output

```text
ddof 0: 0.715542
```
<!-- /example -->

### Example 3

Missing values are skipped. One value gives NaN, and a `min_count` that is not met gives a missing value.

<!-- example: kindle/reference/stream/se_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto gaps = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}), pluss::make_series({true, false, true, true, false}));
  const auto one = Stream(pluss::make_series({2.0}));
  std::cout << "with gaps: " << gaps.se().to_dbl() << "\n";
  std::cout << "one value: " << one.se().to_dbl() << "\n";
  pluss::table::StatisticOptions options;
  options.min_count = 2;
  const auto result = one.se(pluss::table::ErrorTarget::Mean, options);
  std::cout << "two values wanted: " << (result.stream().nnull() == 1 ? "NULL" : "a value") << "\n";
  return 0;
}
```

Output

```text
with gaps: 0.881917
one value: nan
two values wanted: NULL
```
<!-- /example -->

### Example 4

Errors: the median target is not available, and text has no numbers.

<!-- example: kindle/reference/stream/se_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  const auto words = Stream(pluss::make_note({"pear", "apple", "fig"}));
  try {
    std::cout << "se: " << data.se(pluss::table::ErrorTarget::Median).to_dbl() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "median: " << e.message() << "\n";
  }
  try {
    std::cout << "se: " << words.se().to_dbl() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "text: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
se: median: Stream::se: only ErrorTarget::Mean is implemented in this pass
se: text: Stream::se: expected a real numeric Series Stream
```
<!-- /example -->

### Example 5

An error: a stream declared without a value has nothing to work on.

<!-- example: kindle/reference/stream/se_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  Stream nothing;
  try {
    std::cout << "se: " << nothing.se().to_dbl() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "se: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
se: se: Stream: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`std`](std.md): the spread of the values
- [`var`](var.md): its square
- [`mean`](mean.md): the summary the error belongs to
- [`corr`](corr.md): relation between two columns

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="scribbelize.html">
    <span class="label">Previous</span>
    <span class="title">scribbelize</span>
  </a>
  <a class="next-link" href="select.html">
    <span class="label">Next</span>
    <span class="title">select</span>
  </a>
</div>
