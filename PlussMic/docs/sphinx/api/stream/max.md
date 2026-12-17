<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: fed93d0c325e -->

# Stream::max

[Back to Stream API Reference](../../stream_api_reference)

## Signature

```cpp
pluss::kindle::StreamValue pluss::kindle::Stream::max() const
```

## What It Does

The largest present value of a stream of any one kind: numbers, true and false values, text, times or durations. Use `csmax` for the position label of that value rather than the value.

## Parameters

None.

## Returns

`StreamValue`, a single value. Read it with `to_dbl()`, `to_int()` or `to_str()`, or take the Pluss value with `as_series()`, `as_note()`, `as_timeline()` or `as_duration()`. It has the kind of the input. Missing values are skipped.

## Errors

Raises `pluss::Error` when there is no present value and when the stream was declared without a value.

## Practical Examples

### Example 1

Numbers, with the missing positions skipped.

<!-- example: kindle/reference/stream/max_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  const auto gaps = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}), pluss::make_series({true, false, true, true, false}));
  std::cout << "max: " << data.max().to_dbl() << "\n";
  std::cout << "with gaps: " << gaps.max().to_dbl() << "\n";
  return 0;
}
```

Output

```text
max: 5
with gaps: 4
```
<!-- /example -->

### Example 2

Text is compared by its characters, times by when they happen and durations by their length.

<!-- example: kindle/reference/stream/max_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto words = Stream(pluss::make_note({"pear", "apple", "fig"}));
  const auto times = Stream(pluss::make_timeline({"2025-03-01", "2025-01-01", "2025-02-01"}));
  const auto spans = Stream(pluss::make_duration({"PT3H", "PT1H", "PT2H"}));
  std::cout << "text: " << words.max().to_str() << "\n";
  std::cout << "time: " << times.max().to_str() << "\n";
  std::cout << "duration: " << spans.max().to_str() << "\n";
  return 0;
}
```

Output

```text
text: pear
time: 2025-03-01T00:00:00.000000000+00:00
duration: PT3H
```
<!-- /example -->

### Example 3

True and false values, and a NaN, which is a value and becomes the result.

<!-- example: kindle/reference/stream/max_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>
#include <limits>

using pluss::kindle::Stream;

int main() {
  const double nan = std::numeric_limits<double>::quiet_NaN();
  const auto flags = Stream(pluss::make_series({true, false, true}));
  const auto data = Stream(pluss::make_series({3.0, nan, 4.0}));
  std::cout << "flags: " << flags.max().to_int() << "\n";
  std::cout << "with NaN: " << data.max().to_dbl() << "\n";
  return 0;
}
```

Output

```text
flags: 1
with NaN: nan
```
<!-- /example -->

### Example 4

Errors: a column of only missing values has no answer.

<!-- example: kindle/reference/stream/max_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto none = Stream(pluss::make_series({3.0, 1.0}), pluss::make_series({false, false}));
  try {
    std::cout << "max: " << none.max().to_dbl() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "all missing: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
max: all missing: Stream::max on an empty (all-null) selection
```
<!-- /example -->

### Example 5

An error: a stream declared without a value has nothing to work on.

<!-- example: kindle/reference/stream/max_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  Stream nothing;
  try {
    std::cout << "max: " << nothing.max().to_dbl() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "max: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
max: max: Stream: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`min`](min.md): the opposite end
- [`csmax`](csmax.md): the label of that value
- [`percentiles`](percentiles.md): points in between
- [`cummax`](cummax.md): running version
- [`sort`](sort.md): the values in order

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="matmul.html">
    <span class="label">Previous</span>
    <span class="title">matmul</span>
  </a>
  <a class="next-link" href="mean.html">
    <span class="label">Next</span>
    <span class="title">mean</span>
  </a>
</div>
