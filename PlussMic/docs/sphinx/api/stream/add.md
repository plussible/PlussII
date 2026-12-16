<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 36cd460f95af -->

# Stream::add

[Back to Stream API Reference](../../stream_api_reference)

## Signature

```cpp
pluss::kindle::Stream pluss::kindle::Stream::add(double other) const
pluss::kindle::Stream pluss::kindle::Stream::add(const pluss::kindle::Stream& other) const
```

## What It Does

Adds `other` to every value.

## Parameters

| Parameter | Meaning |
|---|---|
| `other` | The number, or the stream of the same length, combined with every value. The result of each position is `value + other`. |

## Returns

A new `Stream` of the same length. A position that is null on either side is null in the result.

## Errors

Raises `pluss::Error` when `other` is a stream of a different length, when either side holds text, times or durations instead of numbers, and when a side has no value because it was declared without one.

## Practical Examples

### Example 1

A number applied to every value.

<!-- example: kindle/reference/stream/add_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({6.0, 7.5, 9.0}));
  std::cout << data.add(2.0).to_string() << "\n";
  return 0;
}
```

Output

```text
0  8
1  9.5
2  11
ptype: Series
```
<!-- /example -->

### Example 2

Two streams combine position by position.

<!-- example: kindle/reference/stream/add_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({6.0, 7.5, 9.0}));
  const auto other = Stream(pluss::make_series({2.0, 2.0, 4.0}));
  std::cout << data.add(other).to_string() << "\n";
  return 0;
}
```

Output

```text
0  8
1  9.5
2  13
ptype: Series
```
<!-- /example -->

### Example 3

A null on either side gives a null; the other positions are computed.

<!-- example: kindle/reference/stream/add_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({6.0, 7.5, 9.0}), pluss::make_series({true, false, true}));
  const auto other = Stream(pluss::make_series({2.0, 2.0, 4.0}));
  std::cout << data.add(other).to_string() << "\n";
  return 0;
}
```

Output

```text
0  8
1  NULL
2  13
ptype: Series
```
<!-- /example -->

### Example 4

An error: the two streams must have the same length.

<!-- example: kindle/reference/stream/add_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({6.0, 7.5, 9.0}));
  const auto shorter = Stream(pluss::make_series({1.0, 2.0}));
  try {
    std::cout << data.add(shorter).to_string() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "add: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
add: Stream::add(Stream): positional operation requires identical lengths
```
<!-- /example -->

## See Also

- [`sub`](sub.md): difference
- [`mul`](mul.md): product
- [`div`](div.md): quotient
- [`floordiv`](floordiv.md): rounded-down quotient
- [`mod`](mod.md): remainder
- [`radd`](radd.md): the same operation with the operands swapped

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="abs.html">
    <span class="label">Previous</span>
    <span class="title">abs</span>
  </a>
  <a class="next-link" href="all.html">
    <span class="label">Next</span>
    <span class="title">all</span>
  </a>
</div>
