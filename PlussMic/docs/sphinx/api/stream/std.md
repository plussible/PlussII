<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 3974092e3750 -->

# Stream::std

[Back to Stream API Reference](../../stream_api_reference)

## Signature

```cpp
pluss::kindle::StreamValue pluss::kindle::Stream::std(bool unbiased = true) const
pluss::kindle::StreamValue pluss::kindle::Stream::std(const pluss::table::StatisticOptions& options) const
```

## What It Does

The standard deviation, the square root of the variance of the present values: how far they spread around their mean. Use `se` for how precisely the mean is known, and `var` for the same spread on the other scale.

## Parameters

| Parameter | Meaning |
|---|---|
| `unbiased` | True (the default) divides by one less than the number of values, the usual estimate from a sample. False divides by the number of values. |
| `options` | `ddof` is what is subtracted from the number of values before dividing (default 1; 0 is the same as `unbiased` false). `min_count` is the fewest present values that give a result (default 1). More than one value but no more than `ddof` also gives no result. |

## Returns

`StreamValue`, a single value. Read it with `to_dbl()`, `to_int()` or `to_str()`, or take the Pluss value with `as_series()`, `as_note()`, `as_timeline()` or `as_duration()`. With `options`, too few values give a missing value: the value inside it is null (`stream().nnull()` is 1).

## Errors

Raises `pluss::Error` when the stream holds text, times or durations, when the plain form finds no present value, when `ddof` or `min_count` is negative, and when the stream was declared without a value.

## Practical Examples

### Example 1

The default divides by one less than the number of values; `false` divides by the number of values.

<!-- example: kindle/reference/stream/std_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  std::cout << "sample: " << data.std().to_dbl() << "\n";
  std::cout << "population: " << data.std(false).to_dbl() << "\n";
  return 0;
}
```

Output

```text
sample: 1.78885
population: 1.6
```
<!-- /example -->

### Example 2

Missing values are skipped, and integers give a floating result.

<!-- example: kindle/reference/stream/std_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto gaps = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}), pluss::make_series({true, false, true, true, false}));
  const auto counts = Stream(pluss::make_series(std::vector<std::int64_t>{3, 1, 4}, {3}));
  std::cout << "with gaps: " << gaps.std().to_dbl() << "\n";
  std::cout << "integers: " << counts.std().to_dbl() << "\n";
  return 0;
}
```

Output

```text
with gaps: 1.52753
integers: 1.52753
```
<!-- /example -->

### Example 3

`StatisticOptions` sets the divisor, and a fewest number of values below which there is no result.

<!-- example: kindle/reference/stream/std_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  pluss::table::StatisticOptions options;
  options.ddof = 0;
  std::cout << "ddof 0: " << data.std(options).to_dbl() << "\n";
  options.min_count = 10;
  const auto short_of_values = data.std(options);
  std::cout << "fewer than 10 values: " << (short_of_values.stream().nnull() == 1 ? "NULL" : "a value") << "\n";
  return 0;
}
```

Output

```text
ddof 0: 1.6
fewer than 10 values: NULL
```
<!-- /example -->

### Example 4

One value has no sample spread: the formula is 0 divided by (1 - 1), so the answer is NaN. Dividing by the number of values gives 0, and a `min_count` of 2 asks for a missing value instead.

<!-- example: kindle/reference/stream/std_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto one = Stream(pluss::make_series({2.0}));
  std::cout << "plain: " << one.std().to_dbl() << "\n";
  std::cout << "with options: " << one.std(pluss::table::StatisticOptions{}).to_dbl() << "\n";
  std::cout << "divided by n: " << one.std(false).to_dbl() << "\n";
  pluss::table::StatisticOptions options;
  options.min_count = 2;
  const auto result = one.std(options);
  std::cout << "two values wanted: " << (result.stream().nnull() == 1 ? "NULL" : "a value") << "\n";
  return 0;
}
```

Output

```text
plain: nan
with options: nan
divided by n: 0
two values wanted: NULL
```
<!-- /example -->

### Example 5

Errors: text has no numbers, and a column of only missing values has nothing to measure with the plain form.

<!-- example: kindle/reference/stream/std_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto words = Stream(pluss::make_note({"pear", "apple", "fig"}));
  const auto none = Stream(pluss::make_series({3.0, 1.0}), pluss::make_series({false, false}));
  try {
    std::cout << "std: " << words.std().to_dbl() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "text: " << e.message() << "\n";
  }
  try {
    std::cout << "std: " << none.std().to_dbl() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "all missing: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
std: text: Stream::std is only valid for Series payload
std: all missing: Stream::std on an empty (all-null) selection
```
<!-- /example -->

### Example 6

An error: a stream declared without a value has nothing to work on.

<!-- example: kindle/reference/stream/std_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  Stream nothing;
  try {
    std::cout << "std: " << nothing.std().to_dbl() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "std: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
std: std: Stream: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`var`](var.md): the same spread on the other scale
- [`se`](se.md): precision of the mean
- [`mean`](mean.md): the centre
- [`skew`](skew.md): lopsidedness
- [`covar`](covar.md): spread shared by two columns

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="stamp.html">
    <span class="label">Previous</span>
    <span class="title">stamp</span>
  </a>
  <a class="next-link" href="sub.html">
    <span class="label">Next</span>
    <span class="title">sub</span>
  </a>
</div>
