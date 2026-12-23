<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 19029b85bc58 -->

# Stream::mul

[Back to Stream API Reference](../../stream_api_reference)

## Signature

```cpp
pluss::kindle::Stream pluss::kindle::Stream::mul(double other) const
pluss::kindle::Stream pluss::kindle::Stream::mul(const pluss::kindle::Stream& other) const
```

## What It Does

Multiplies every value by `other`.

## Parameters

| Parameter | Meaning |
|---|---|
| `other` | The number, or the stream of the same length, combined with every value. The result of each position is `value * other`. |

## Returns

A new `Stream` of the same length. A position that is null on either side is null in the result.

## Errors

Raises `pluss::Error` when `other` is a stream of a different length, when either side holds text, times or durations instead of numbers, and when a side has no value because it was declared without one.

## Practical Examples

### Example 1

A number applied to every value.

<!-- example: kindle/reference/stream/mul_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({6.0, 7.5, 9.0}));
  std::cout << data.mul(2.0).to_string() << "\n";
  return 0;
}
```

Output

```text
0  12
1  15
2  18
ptype: Series
```
<!-- /example -->

### Example 2

Two streams combine position by position.

<!-- example: kindle/reference/stream/mul_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({6.0, 7.5, 9.0}));
  const auto other = Stream(pluss::make_series({2.0, 2.0, 4.0}));
  std::cout << data.mul(other).to_string() << "\n";
  return 0;
}
```

Output

```text
0  12
1  15
2  36
ptype: Series
```
<!-- /example -->

### Example 3

A null on either side gives a null; the other positions are computed.

<!-- example: kindle/reference/stream/mul_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({6.0, 7.5, 9.0}), pluss::make_series({true, false, true}));
  const auto other = Stream(pluss::make_series({2.0, 2.0, 4.0}));
  std::cout << data.mul(other).to_string() << "\n";
  return 0;
}
```

Output

```text
0  12
1  NULL
2  36
ptype: Series
```
<!-- /example -->

### Example 4

An error: the two streams must have the same length.

<!-- example: kindle/reference/stream/mul_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({6.0, 7.5, 9.0}));
  const auto shorter = Stream(pluss::make_series({1.0, 2.0}));
  try {
    std::cout << data.mul(shorter).to_string() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "mul: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
mul: Stream::mul(Stream): positional operation requires identical lengths
```
<!-- /example -->

## See Also

- [`add`](add.md): sum
- [`sub`](sub.md): difference
- [`div`](div.md): quotient
- [`floordiv`](floordiv.md): rounded-down quotient
- [`mod`](mod.md): remainder
- [`rmul`](rmul.md): the same operation with the operands swapped

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="mode.html">
    <span class="label">Previous</span>
    <span class="title">mode</span>
  </a>
  <a class="next-link" href="name.html">
    <span class="label">Next</span>
    <span class="title">name</span>
  </a>
</div>
