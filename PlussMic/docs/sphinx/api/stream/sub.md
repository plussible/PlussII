<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 05d8be481377 -->

# Stream::sub

[Back to Stream API Reference](../../stream_api_reference)

## Signature

```cpp
pluss::kindle::Stream pluss::kindle::Stream::sub(double other) const
pluss::kindle::Stream pluss::kindle::Stream::sub(const pluss::kindle::Stream& other) const
```

## What It Does

Subtracts `other` from every value (value - other).

## Parameters

| Parameter | Meaning |
|---|---|
| `other` | The number, or the stream of the same length, combined with every value. The result of each position is `value - other`. |

## Returns

A new `Stream` of the same length. A position that is null on either side is null in the result.

## Errors

Raises `pluss::Error` when `other` is a stream of a different length, when either side holds text, times or durations instead of numbers, and when a side has no value because it was declared without one.

## Practical Examples

### Example 1

A number applied to every value.

<!-- example: kindle/reference/stream/sub_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({6.0, 7.5, 9.0}));
  std::cout << data.sub(2.0).to_string() << "\n";
  return 0;
}
```

Output

```text
0  4
1  5.5
2  7
ptype: Series
```
<!-- /example -->

### Example 2

Two streams combine position by position.

<!-- example: kindle/reference/stream/sub_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({6.0, 7.5, 9.0}));
  const auto other = Stream(pluss::make_series({2.0, 2.0, 4.0}));
  std::cout << data.sub(other).to_string() << "\n";
  return 0;
}
```

Output

```text
0  4
1  5.5
2  5
ptype: Series
```
<!-- /example -->

### Example 3

A null on either side gives a null; the other positions are computed.

<!-- example: kindle/reference/stream/sub_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({6.0, 7.5, 9.0}), pluss::make_series({true, false, true}));
  const auto other = Stream(pluss::make_series({2.0, 2.0, 4.0}));
  std::cout << data.sub(other).to_string() << "\n";
  return 0;
}
```

Output

```text
0  4
1  NULL
2  5
ptype: Series
```
<!-- /example -->

### Example 4

An error: the two streams must have the same length.

<!-- example: kindle/reference/stream/sub_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({6.0, 7.5, 9.0}));
  const auto shorter = Stream(pluss::make_series({1.0, 2.0}));
  try {
    std::cout << data.sub(shorter).to_string() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "sub: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
sub: Stream::sub(Stream): positional operation requires identical lengths
```
<!-- /example -->

## See Also

- [`add`](add.md): sum
- [`mul`](mul.md): product
- [`div`](div.md): quotient
- [`floordiv`](floordiv.md): rounded-down quotient
- [`mod`](mod.md): remainder
- [`rsub`](rsub.md): the same operation with the operands swapped

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="std.html">
    <span class="label">Previous</span>
    <span class="title">std</span>
  </a>
  <a class="next-link" href="sum.html">
    <span class="label">Next</span>
    <span class="title">sum</span>
  </a>
</div>
