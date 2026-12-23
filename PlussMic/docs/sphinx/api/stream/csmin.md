<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 6970b0c36bd5 -->

# Stream::csmin

[Back to Stream API Reference](../../stream_api_reference)

## Signature

```cpp
pluss::kindle::StreamValue pluss::kindle::Stream::csmin() const
```

## What It Does

The label of the position that holds the smallest present value. Use it to find where the extreme is, for example to look up the matching entry of another column; use `min` for the value itself.

## Parameters

None.

## Returns

`StreamValue`, a single value. Read it with `to_dbl()`, `to_int()` or `to_str()`, or take the Pluss value with `as_series()`, `as_note()`, `as_timeline()` or `as_duration()`. The value is the case label of the position.

## Errors

Raises `pluss::Error` when the stream has no present value and when the stream was declared without a value.

## Practical Examples

### Example 1

The answer is the label of the position, which counts from 0 unless the values carry other labels.

<!-- example: kindle/reference/stream/csmin_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  std::cout << "label: " << data.csmin().to_int() << "\n";
  std::cout << "value: " << data.min().to_dbl() << "\n";
  return 0;
}
```

Output

```text
label: 1
value: 1
```
<!-- /example -->

### Example 2

Text and times have a position of their smallest and largest value too.

<!-- example: kindle/reference/stream/csmin_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto words = Stream(pluss::make_note({"pear", "apple", "fig"}));
  const auto times = Stream(pluss::make_timeline({"2025-03-01", "2025-01-01", "2025-02-01"}));
  std::cout << "text: " << words.csmin().to_int() << "\n";
  std::cout << "time: " << times.csmin().to_int() << "\n";
  return 0;
}
```

Output

```text
text: 1
time: 1
```
<!-- /example -->

### Example 3

Missing positions are skipped, and of equal values the first wins.

<!-- example: kindle/reference/stream/csmin_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto gaps = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}), pluss::make_series({true, false, true, true, false}));
  const auto tied = Stream(pluss::make_series({2.0, 7.0, 2.0, 7.0}));
  std::cout << "with gaps: " << gaps.csmin().to_int() << "\n";
  std::cout << "tied: " << tied.csmin().to_int() << "\n";
  return 0;
}
```

Output

```text
with gaps: 3
tied: 0
```
<!-- /example -->

### Example 4

Errors: a column of only missing values has no position to name.

<!-- example: kindle/reference/stream/csmin_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto none = Stream(pluss::make_series({3.0, 1.0}), pluss::make_series({false, false}));
  try {
    std::cout << "csmin: " << none.csmin().to_int() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "all missing: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
csmin: all missing: Stream::csmin on an all-null Stream
```
<!-- /example -->

### Example 5

An error: a stream declared without a value has nothing to work on.

<!-- example: kindle/reference/stream/csmin_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  Stream nothing;
  try {
    std::cout << "csmin: " << nothing.csmin().to_int() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "csmin: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
csmin: csmin: Stream: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`min`](min.md): the value itself
- [`csmax`](csmax.md): the opposite end
- [`rank`](rank.md): the order of every value
- [`sort`](sort.md): the values in order

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="csmax.html">
    <span class="label">Previous</span>
    <span class="title">csmax</span>
  </a>
  <a class="next-link" href="cummax.html">
    <span class="label">Next</span>
    <span class="title">cummax</span>
  </a>
</div>
