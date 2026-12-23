<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 5c34095a8292 -->

# Stream::floordiv

[Back to Stream API Reference](../../stream_api_reference)

## Signature

```cpp
pluss::kindle::Stream pluss::kindle::Stream::floordiv(double other) const
pluss::kindle::Stream pluss::kindle::Stream::floordiv(const pluss::kindle::Stream& other) const
```

## What It Does

Divides every value by `other` and rounds the result down to a whole number (value // other): 7 // 2 is 3 and -7 // 2 is -4.

## Parameters

| Parameter | Meaning |
|---|---|
| `other` | The number, or the stream of the same length, combined with every value. The result of each position is `value // other`. |

## Returns

A new `Stream` of the same length. A position that is null on either side is null in the result.

## Errors

Raises `pluss::Error` when `other` is a stream of a different length, when either side holds text, times or durations instead of numbers, and when a side has no value because it was declared without one.

## Practical Examples

### Example 1

A number applied to every value.

<!-- example: kindle/reference/stream/floordiv_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({7.0, -7.0, 9.5}));
  std::cout << data.floordiv(2.0).to_string() << "\n";
  return 0;
}
```

Output

```text
0  3
1  -4
2  4
ptype: Series
```
<!-- /example -->

### Example 2

Two streams combine position by position.

<!-- example: kindle/reference/stream/floordiv_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({7.0, -7.0, 9.5}));
  const auto other = Stream(pluss::make_series({2.0, 2.0, 4.0}));
  std::cout << data.floordiv(other).to_string() << "\n";
  return 0;
}
```

Output

```text
0  3
1  -4
2  2
ptype: Series
```
<!-- /example -->

### Example 3

A null on either side gives a null; the other positions are computed.

<!-- example: kindle/reference/stream/floordiv_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({7.0, -7.0, 9.5}), pluss::make_series({true, false, true}));
  const auto other = Stream(pluss::make_series({2.0, 2.0, 4.0}));
  std::cout << data.floordiv(other).to_string() << "\n";
  return 0;
}
```

Output

```text
0  3
1  NULL
2  2
ptype: Series
```
<!-- /example -->

### Example 4

An error: the two streams must have the same length.

<!-- example: kindle/reference/stream/floordiv_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({7.0, -7.0, 9.5}));
  const auto shorter = Stream(pluss::make_series({1.0, 2.0}));
  try {
    std::cout << data.floordiv(shorter).to_string() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "floordiv: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
floordiv: Stream::floordiv(Stream): positional operation requires identical lengths
```
<!-- /example -->

### Example 5

Dividing by zero is not an error: it gives infinity or NaN, which are values and not nulls.

<!-- example: kindle/reference/stream/floordiv_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({7.0, -7.0, 9.5}));
  const auto out = data.floordiv(0.0);
  std::cout << out.to_string() << "\ninfinite: " << (out.nposinf() + out.nneginf()) << ", nan: " << out.nnan() << "\n";
  return 0;
}
```

Output

```text
0  inf
1  -inf
2  inf
ptype: Series
infinite: 3, nan: 0
```
<!-- /example -->

### Example 6

A negative value shows the rule: the quotient rounds down and the remainder takes the sign of the divisor.

<!-- example: kindle/reference/stream/floordiv_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({-7.0, 7.0}));
  std::cout << "floordiv(2.0):\n" << data.floordiv(2.0).to_string() << "\nfloordiv(-2.0):\n" << data.floordiv(-2.0).to_string() << "\n";
  return 0;
}
```

Output

```text
floordiv(2.0):
0  -4
1  3
ptype: Series
floordiv(-2.0):
0  3
1  -4
ptype: Series
```
<!-- /example -->

## See Also

- [`add`](add.md): sum
- [`sub`](sub.md): difference
- [`mul`](mul.md): product
- [`div`](div.md): quotient
- [`mod`](mod.md): remainder
- [`rfloordiv`](rfloordiv.md): the same operation with the operands swapped

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="fingerprint.html">
    <span class="label">Previous</span>
    <span class="title">fingerprint</span>
  </a>
  <a class="next-link" href="flow.html">
    <span class="label">Next</span>
    <span class="title">flow</span>
  </a>
</div>
