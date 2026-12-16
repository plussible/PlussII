<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 4b1b10e4f9fd -->

# Stream::clip

[Back to Stream API Reference](../../stream_api_reference)

## Signature

```cpp
pluss::kindle::Stream pluss::kindle::Stream::clip(double min_value, double max_value) const
```

## What It Does

Limits every value to the range from `min_value` to `max_value`: a value below the range becomes `min_value` and a value above it becomes `max_value`. Use it to cap outliers or keep a value inside a valid range. Values already inside the range, and nulls, are unchanged.

## Parameters

| Parameter | Meaning |
|---|---|
| `min_value` | The lowest value that is kept; smaller values become this. |
| `max_value` | The highest value that is kept; larger values become this. It must not be below `min_value`. |

## Returns

A new `Stream` of the same length. Each null stays null.

## Errors

Raises `pluss::Error` when the stream holds text, times or durations instead of numbers, and when it has no value because it was declared without one.

## Practical Examples

### Example 1

Values outside the range are pulled to its ends.

<!-- example: kindle/reference/stream/clip_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({-4.0, 0.5, 3.0, 12.0}));
  std::cout << data.clip(0.0, 5.0).to_string() << "\n";
  return 0;
}
```

Output

```text
0  0
1  0.5
2  3
3  5
ptype: Series
```
<!-- /example -->

### Example 2

A null stays null; it is not clipped to an end.

<!-- example: kindle/reference/stream/clip_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({1.0, 20.0, 3.0}), pluss::make_series({true, false, true}));
  std::cout << data.clip(0.0, 5.0).to_string() << "\n";
  return 0;
}
```

Output

```text
0  1
1  NULL
2  3
ptype: Series
```
<!-- /example -->

### Example 3

An error: the lower end must not be above the upper end.

<!-- example: kindle/reference/stream/clip_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  try {
    std::cout << Stream(pluss::make_series({1.0, 2.0})).clip(5.0, 1.0).to_string() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "clip: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
clip: Stream::clip: min_value must not be above max_value
```
<!-- /example -->

## See Also

- [`abs`](abs.md): absolute value
- [`round`](round.md): rounds to a number of decimals
- [`exp`](exp.md): the exponential
- [`log`](log.md): the natural logarithm

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="clear_label_.html">
    <span class="label">Previous</span>
    <span class="title">clear_label_</span>
  </a>
  <a class="next-link" href="compare.html">
    <span class="label">Next</span>
    <span class="title">compare</span>
  </a>
</div>
