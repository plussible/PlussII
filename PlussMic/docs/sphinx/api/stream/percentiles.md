<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 7cb0b13d41fd -->

# Stream::percentiles

[Back to Stream API Reference](../../stream_api_reference)

## Signature

```cpp
pluss::kindle::Stream pluss::kindle::Stream::percentiles(pluss::msharp::RangeView::Double points =
```

## What It Does

The values below which a given share of the present values lie, found by interpolating between the two nearest. 0.5 is the median.

## Parameters

| Parameter | Meaning |
|---|---|
| `points` | The shares wanted, each from 0 to 1. The default is 0.25, 0.5 and 0.75. |
| `min_count` | The fewest present values that give answers; with fewer, every answer is missing. The default is 0. |

## Returns

A new `Stream` of floating numbers, one for each point, in the order of the points.

## Errors

Raises `pluss::Error` for a point outside 0 to 1, for no points, for a negative `min_count`, when the stream holds text, times or durations, and when the stream was declared without a value.

## Practical Examples

### Example 1

The quartiles are the default.

<!-- example: kindle/reference/stream/percentiles_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  std::cout << data.percentiles().to_string() << "\n";
  return 0;
}
```

Output

```text
0  1
1  3
2  4
ptype: Series
```
<!-- /example -->

### Example 2

Any points from 0 to 1, in the order given.

<!-- example: kindle/reference/stream/percentiles_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  std::cout << data.percentiles({1.0, 0.0, 0.9}).to_string() << "\n";
  return 0;
}
```

Output

```text
0  5
1  1
2  4.6
ptype: Series
```
<!-- /example -->

### Example 3

Missing values are skipped. `min_count` sets the fewest values that give answers.

<!-- example: kindle/reference/stream/percentiles_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto gaps = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}), pluss::make_series({true, false, true, true, false}));
  std::cout << gaps.percentiles({0.5}).to_string() << "\n";
  std::cout << gaps.percentiles({0.5}, 4).to_string() << "\n";
  return 0;
}
```

Output

```text
0  3
ptype: Series
0  NULL
ptype: Series
```
<!-- /example -->

### Example 4

Integers interpolate to fractions.

<!-- example: kindle/reference/stream/percentiles_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto counts = Stream(pluss::make_series(std::vector<std::int64_t>{3, 1, 4}, {3}));
  std::cout << counts.percentiles({0.5, 0.75}).to_string() << "\n";
  return 0;
}
```

Output

```text
0  3
1  3.5
ptype: Series
```
<!-- /example -->

### Example 5

Errors: a point outside 0 to 1, no points, and text.

<!-- example: kindle/reference/stream/percentiles_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  const auto words = Stream(pluss::make_note({"pear", "apple", "fig"}));
  try {
    std::cout << data.percentiles({1.5}).to_string() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "point: " << e.message() << "\n";
  }
  try {
    std::cout << data.percentiles({}).to_string() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "no points: " << e.message() << "\n";
  }
  try {
    std::cout << words.percentiles().to_string() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "text: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
point: Stream::percentiles: points must be in [0, 1]
no points: Stream::percentiles: expected at least one point
text: Stream::percentiles: expected a real numeric Series Stream
```
<!-- /example -->

### Example 6

An error: a stream declared without a value has nothing to work on.

<!-- example: kindle/reference/stream/percentiles_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  Stream nothing;
  try {
    std::cout << nothing.percentiles().to_string() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "percentiles: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
percentiles: Stream: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`median`](median.md): the 0.5 point
- [`min`](min.md): the 0 point
- [`max`](max.md): the 1 point
- [`describe`](describe.md): a summary table
- [`rank`](rank.md): the place of each value

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="nt.html">
    <span class="label">Previous</span>
    <span class="title">nt</span>
  </a>
  <a class="next-link" href="plot.html">
    <span class="label">Next</span>
    <span class="title">plot</span>
  </a>
</div>
