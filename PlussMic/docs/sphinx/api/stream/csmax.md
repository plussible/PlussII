<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 2968cdbce77c -->

# Stream::csmax

[Back to Stream API Reference](../../stream_api_reference)

## Signature

```cpp
pluss::kindle::StreamValue pluss::kindle::Stream::csmax() const
```

## What It Does

The label of the position that holds the largest present value. Use it to find where the extreme is, for example to look up the matching entry of another column; use `max` for the value itself.

## Parameters

None.

## Returns

`StreamValue`, a single value. Read it with `to_dbl()`, `to_int()` or `to_str()`, or take the Pluss value with `as_series()`, `as_note()`, `as_timeline()` or `as_duration()`. The value is the case label of the position.

## Errors

Raises `pluss::Error` when the stream has no present value and when the stream was declared without a value.

## Practical Examples

### Example 1

The answer is the label of the position, which counts from 0 unless the values carry other labels.

<!-- example: kindle/reference/stream/csmax_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  std::cout << "label: " << data.csmax().to_int() << "\n";
  std::cout << "value: " << data.max().to_dbl() << "\n";
  return 0;
}
```

Output

```text
label: 4
value: 5
```
<!-- /example -->

### Example 2

Text and times have a position of their smallest and largest value too.

<!-- example: kindle/reference/stream/csmax_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto words = Stream(pluss::make_note({"pear", "apple", "fig"}));
  const auto times = Stream(pluss::make_timeline({"2025-03-01", "2025-01-01", "2025-02-01"}));
  std::cout << "text: " << words.csmax().to_int() << "\n";
  std::cout << "time: " << times.csmax().to_int() << "\n";
  return 0;
}
```

Output

```text
text: 0
time: 0
```
<!-- /example -->

### Example 3

Missing positions are skipped, and of equal values the first wins.

<!-- example: kindle/reference/stream/csmax_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto gaps = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}), pluss::make_series({true, false, true, true, false}));
  const auto tied = Stream(pluss::make_series({2.0, 7.0, 2.0, 7.0}));
  std::cout << "with gaps: " << gaps.csmax().to_int() << "\n";
  std::cout << "tied: " << tied.csmax().to_int() << "\n";
  return 0;
}
```

Output

```text
with gaps: 2
tied: 1
```
<!-- /example -->

### Example 4

Errors: a column of only missing values has no position to name.

<!-- example: kindle/reference/stream/csmax_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto none = Stream(pluss::make_series({3.0, 1.0}), pluss::make_series({false, false}));
  try {
    std::cout << "csmax: " << none.csmax().to_int() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "all missing: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
csmax: all missing: Stream::csmax on an all-null Stream
```
<!-- /example -->

### Example 5

An error: a stream declared without a value has nothing to work on.

<!-- example: kindle/reference/stream/csmax_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  Stream nothing;
  try {
    std::cout << "csmax: " << nothing.csmax().to_int() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "csmax: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
csmax: csmax: Stream: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`max`](max.md): the value itself
- [`csmin`](csmin.md): the opposite end
- [`rank`](rank.md): the order of every value
- [`sort`](sort.md): the values in order

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="covar.html">
    <span class="label">Previous</span>
    <span class="title">covar</span>
  </a>
  <a class="next-link" href="csmin.html">
    <span class="label">Next</span>
    <span class="title">csmin</span>
  </a>
</div>
