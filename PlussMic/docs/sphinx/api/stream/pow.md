<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 1a4f1cf54ad4 -->

# Stream::pow

[Back to Stream API Reference](../../stream_api_reference)

## Signature

```cpp
pluss::kindle::Stream pluss::kindle::Stream::pow(double other) const
pluss::kindle::Stream pluss::kindle::Stream::pow(const pluss::kindle::Stream& other) const
```

## What It Does

Raises every value to the power `other` (value ** other).

## Parameters

| Parameter | Meaning |
|---|---|
| `other` | The number, or the stream of the same length, combined with every value. The result of each position is `value ** other`. |

## Returns

A new `Stream` of the same length. A position that is null on either side is null in the result.

## Errors

Raises `pluss::Error` when `other` is a stream of a different length, when either side holds text, times or durations instead of numbers, and when a side has no value because it was declared without one.

## Practical Examples

### Example 1

A number applied to every value.

<!-- example: kindle/reference/stream/pow_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({2.0, 3.0, 4.0}));
  std::cout << data.pow(2.0).to_string() << "\n";
  return 0;
}
```

Output

```text
0  4
1  9
2  16
ptype: Series
```
<!-- /example -->

### Example 2

Two streams combine position by position.

<!-- example: kindle/reference/stream/pow_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({2.0, 3.0, 4.0}));
  const auto other = Stream(pluss::make_series({2.0, 1.0, 0.5}));
  std::cout << data.pow(other).to_string() << "\n";
  return 0;
}
```

Output

```text
0  4
1  3
2  2
ptype: Series
```
<!-- /example -->

### Example 3

A null on either side gives a null; the other positions are computed.

<!-- example: kindle/reference/stream/pow_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({2.0, 3.0, 4.0}), pluss::make_series({true, false, true}));
  const auto other = Stream(pluss::make_series({2.0, 1.0, 0.5}));
  std::cout << data.pow(other).to_string() << "\n";
  return 0;
}
```

Output

```text
0  4
1  NULL
2  2
ptype: Series
```
<!-- /example -->

### Example 4

An error: the two streams must have the same length.

<!-- example: kindle/reference/stream/pow_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({2.0, 3.0, 4.0}));
  const auto shorter = Stream(pluss::make_series({1.0, 2.0}));
  try {
    std::cout << data.pow(shorter).to_string() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "pow: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
pow: Stream::pow(Stream): positional operation requires identical lengths
```
<!-- /example -->

## See Also

- [`add`](add.md): sum
- [`sub`](sub.md): difference
- [`mul`](mul.md): product
- [`div`](div.md): quotient
- [`floordiv`](floordiv.md): rounded-down quotient
- [`rpow`](rpow.md): the same operation with the operands swapped

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="plot.html">
    <span class="label">Previous</span>
    <span class="title">plot</span>
  </a>
  <a class="next-link" href="prod.html">
    <span class="label">Next</span>
    <span class="title">prod</span>
  </a>
</div>
