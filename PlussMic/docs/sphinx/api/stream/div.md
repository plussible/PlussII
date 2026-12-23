<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: c7e680732503 -->

# Stream::div

[Back to Stream API Reference](../../stream_api_reference)

## Signature

```cpp
pluss::kindle::Stream pluss::kindle::Stream::div(double other) const
pluss::kindle::Stream pluss::kindle::Stream::div(const pluss::kindle::Stream& other) const
```

## What It Does

Divides every value by `other` (value / other). The result is a real number even when both sides hold whole numbers, so 7 / 2 is 3.5.

## Parameters

| Parameter | Meaning |
|---|---|
| `other` | The number, or the stream of the same length, combined with every value. The result of each position is `value / other`. |

## Returns

A new `Stream` of the same length. A position that is null on either side is null in the result.

## Errors

Raises `pluss::Error` when `other` is a stream of a different length, when either side holds text, times or durations instead of numbers, and when a side has no value because it was declared without one.

## Practical Examples

### Example 1

A number applied to every value.

<!-- example: kindle/reference/stream/div_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({6.0, 7.5, 9.0}));
  std::cout << data.div(2.0).to_string() << "\n";
  return 0;
}
```

Output

```text
0  3
1  3.75
2  4.5
ptype: Series
```
<!-- /example -->

### Example 2

Two streams combine position by position.

<!-- example: kindle/reference/stream/div_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({6.0, 7.5, 9.0}));
  const auto other = Stream(pluss::make_series({2.0, 2.0, 4.0}));
  std::cout << data.div(other).to_string() << "\n";
  return 0;
}
```

Output

```text
0  3
1  3.75
2  2.25
ptype: Series
```
<!-- /example -->

### Example 3

A null on either side gives a null; the other positions are computed.

<!-- example: kindle/reference/stream/div_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({6.0, 7.5, 9.0}), pluss::make_series({true, false, true}));
  const auto other = Stream(pluss::make_series({2.0, 2.0, 4.0}));
  std::cout << data.div(other).to_string() << "\n";
  return 0;
}
```

Output

```text
0  3
1  NULL
2  2.25
ptype: Series
```
<!-- /example -->

### Example 4

An error: the two streams must have the same length.

<!-- example: kindle/reference/stream/div_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({6.0, 7.5, 9.0}));
  const auto shorter = Stream(pluss::make_series({1.0, 2.0}));
  try {
    std::cout << data.div(shorter).to_string() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "div: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
div: Stream::truediv(Stream): positional operation requires identical lengths
```
<!-- /example -->

### Example 5

Dividing by zero is not an error: it gives infinity or NaN, which are values and not nulls.

<!-- example: kindle/reference/stream/div_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({6.0, 7.5, 9.0}));
  const auto out = data.div(0.0);
  std::cout << out.to_string() << "\ninfinite: " << (out.nposinf() + out.nneginf()) << ", nan: " << out.nnan() << "\n";
  return 0;
}
```

Output

```text
0  inf
1  inf
2  inf
ptype: Series
infinite: 3, nan: 0
```
<!-- /example -->

## See Also

- [`add`](add.md): sum
- [`sub`](sub.md): difference
- [`mul`](mul.md): product
- [`floordiv`](floordiv.md): rounded-down quotient
- [`mod`](mod.md): remainder
- [`rdiv`](rdiv.md): the same operation with the operands swapped

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="distinct.html">
    <span class="label">Previous</span>
    <span class="title">distinct</span>
  </a>
  <a class="next-link" href="drop_meta.html">
    <span class="label">Next</span>
    <span class="title">drop_meta</span>
  </a>
</div>
