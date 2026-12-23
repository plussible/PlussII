<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: e66cdd87645b -->

# Stream::prod

[Back to Stream API Reference](../../stream_api_reference)

## Signature

```cpp
pluss::kindle::StreamValue pluss::kindle::Stream::prod() const
```

## What It Does

Multiplies the present values of a stream of numbers or of true and false values. Use `cumprod` for the running product at every position.

## Parameters

None.

## Returns

`StreamValue`, a single value. Read it with `to_dbl()`, `to_int()` or `to_str()`, or take the Pluss value with `as_series()`, `as_note()`, `as_timeline()` or `as_duration()`. Missing values are skipped. The result of integers is a whole number; floating numbers give a floating result. A NaN makes the product NaN.

## Errors

Raises `pluss::Error` when the stream holds text, times or durations, when there is no present value to work on, and when the stream was declared without a value.

## Practical Examples

### Example 1

A number column, then one with missing positions, which are skipped.

<!-- example: kindle/reference/stream/prod_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  const auto gaps = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}), pluss::make_series({true, false, true, true, false}));
  std::cout << "prod: " << data.prod().to_dbl() << "\n";
  std::cout << "with gaps: " << gaps.prod().to_dbl() << "\n";
  return 0;
}
```

Output

```text
prod: 60
with gaps: 12
```
<!-- /example -->

### Example 2

Integers, and true and false values.

<!-- example: kindle/reference/stream/prod_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto counts = Stream(pluss::make_series(std::vector<std::int64_t>{3, 1, 4}, {3}));
  const auto flags = Stream(pluss::make_series({true, false, true}));
  std::cout << "integers: " << counts.prod().to_dbl() << "\n";
  std::cout << "true and false: " << flags.prod().to_dbl() << "\n";
  return 0;
}
```

Output

```text
integers: 12
true and false: 0
```
<!-- /example -->

### Example 3

A NaN is a value, not a missing one, so it carries into the result. `dropnan` removes it first.

<!-- example: kindle/reference/stream/prod_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>
#include <limits>

using pluss::kindle::Stream;

int main() {
  const double nan = std::numeric_limits<double>::quiet_NaN();
  const auto data = Stream(pluss::make_series({3.0, nan, 4.0}));
  std::cout << "prod: " << data.prod().to_dbl() << "\n";
  std::cout << "without NaN: " << data.dropnan().prod().to_dbl() << "\n";
  return 0;
}
```

Output

```text
prod: nan
without NaN: 12
```
<!-- /example -->

### Example 4

Errors: text has no numbers, and a column of only missing values has nothing to work on.

<!-- example: kindle/reference/stream/prod_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto words = Stream(pluss::make_note({"pear", "apple", "fig"}));
  const auto none = Stream(pluss::make_series({3.0, 1.0}), pluss::make_series({false, false}));
  try {
    std::cout << "prod: " << words.prod().to_dbl() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "text: " << e.message() << "\n";
  }
  try {
    std::cout << "prod: " << none.prod().to_dbl() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "all missing: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
prod: text: Stream::prod is only valid for Series payload
prod: all missing: Stream::prod on an empty (all-null) selection
```
<!-- /example -->

### Example 5

An error: a stream declared without a value has nothing to work on.

<!-- example: kindle/reference/stream/prod_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  Stream nothing;
  try {
    std::cout << "prod: " << nothing.prod().to_dbl() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "prod: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
prod: prod: Stream: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`sum`](sum.md): another summary of the same values
- [`mean`](mean.md): another summary of the same values
- [`median`](median.md): another summary of the same values
- [`cumsum`](cumsum.md): running totals
- [`percentiles`](percentiles.md): several points at once
- [`std`](std.md): spread around the mean

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="pow.html">
    <span class="label">Previous</span>
    <span class="title">pow</span>
  </a>
  <a class="next-link" href="ptype.html">
    <span class="label">Next</span>
    <span class="title">ptype</span>
  </a>
</div>
