<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 40142a80b2d1 -->

# Stream::rtruediv

[Back to Stream API Reference](../../stream_api_reference)

## Signature

```cpp
pluss::kindle::Stream pluss::kindle::Stream::rtruediv(double other) const
pluss::kindle::Stream pluss::kindle::Stream::rtruediv(const pluss::kindle::Stream& other) const
```

## What It Does

The reflected form of `truediv`: the same operation with the operands the other way round, so each result is `other / value`. Use it when the number is on the left and the stream on the right, for example `10 - value`, which `sub` cannot express.

## Parameters

| Parameter | Meaning |
|---|---|
| `other` | The number, or the stream of the same length, combined with every value. The result of each position is `other / value`. |

## Returns

A new `Stream` of the same length. A position that is null on either side is null in the result.

## Errors

Raises `pluss::Error` when `other` is a stream of a different length, when either side holds text, times or durations instead of numbers, and when a side has no value because it was declared without one.

## Practical Examples

### Example 1

A number applied to every value.

<!-- example: kindle/reference/stream/rtruediv_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({6.0, 7.5, 9.0}));
  std::cout << data.rtruediv(2.0).to_string() << "\n";
  return 0;
}
```

Output

```text
0  0.3333333333
1  0.2666666667
2  0.2222222222
ptype: Series
```
<!-- /example -->

### Example 2

Two streams combine position by position.

<!-- example: kindle/reference/stream/rtruediv_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({6.0, 7.5, 9.0}));
  const auto other = Stream(pluss::make_series({2.0, 2.0, 4.0}));
  std::cout << data.rtruediv(other).to_string() << "\n";
  return 0;
}
```

Output

```text
0  0.3333333333
1  0.2666666667
2  0.4444444444
ptype: Series
```
<!-- /example -->

### Example 3

A null on either side gives a null; the other positions are computed.

<!-- example: kindle/reference/stream/rtruediv_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({6.0, 7.5, 9.0}), pluss::make_series({true, false, true}));
  const auto other = Stream(pluss::make_series({2.0, 2.0, 4.0}));
  std::cout << data.rtruediv(other).to_string() << "\n";
  return 0;
}
```

Output

```text
0  0.3333333333
1  NULL
2  0.4444444444
ptype: Series
```
<!-- /example -->

### Example 4

An error: the two streams must have the same length.

<!-- example: kindle/reference/stream/rtruediv_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({6.0, 7.5, 9.0}));
  const auto shorter = Stream(pluss::make_series({1.0, 2.0}));
  try {
    std::cout << data.rtruediv(shorter).to_string() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "rtruediv: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
rtruediv: Stream::rtruediv(Stream): positional operation requires identical lengths
```
<!-- /example -->

### Example 5

A zero in the stream gives infinity or NaN in the result, which are values and not nulls.

<!-- example: kindle/reference/stream/rtruediv_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({0.0, 4.0}));
  const auto out = data.rtruediv(1.0);
  std::cout << out.to_string() << "\ninfinite: " << (out.nposinf() + out.nneginf()) << "\n";
  return 0;
}
```

Output

```text
0  inf
1  0.25
ptype: Series
infinite: 1
```
<!-- /example -->

## See Also

- [`add`](add.md): sum
- [`sub`](sub.md): difference
- [`mul`](mul.md): product
- [`div`](div.md): quotient
- [`floordiv`](floordiv.md): rounded-down quotient
- [`truediv`](truediv.md): the same operation with the operands swapped

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="rsub.html">
    <span class="label">Previous</span>
    <span class="title">rsub</span>
  </a>
  <a class="next-link" href="rxor.html">
    <span class="label">Next</span>
    <span class="title">rxor</span>
  </a>
</div>
