<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: ce018407ae91 -->

# Stream::matmul

[Back to Stream API Reference](../../stream_api_reference)

## Signature

```cpp
pluss::kindle::StreamValue pluss::kindle::Stream::matmul(const pluss::kindle::Stream& other) const
```

## What It Does

Multiplies two columns of numbers position by position and adds the products.

## Parameters

| Parameter | Meaning |
|---|---|
| `other` | The second column, of the same length. |

## Returns

A `StreamValue` holding the sum.

## Errors

Raises `pluss::Error` when the lengths differ or the values are not numbers.

## Practical Examples

### Example 1

The dot product of two columns of numbers.

<!-- example: kindle/reference/stream/matmul_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto a = Stream(pluss::make_series({1.0, 2.0, 3.0}));
  const auto b = Stream(pluss::make_series({4.0, 5.0, 6.0}));
  std::cout << a.matmul(b).as_series() << "\n";
  return 0;
}
```

Output

```text
pluss::Series(shape=[1], strides=[1], dtype=float64, platform=cpu, numel=1, contiguous=true)
data=[32]
```
<!-- /example -->

### Example 2

With itself it gives the sum of squares.

<!-- example: kindle/reference/stream/matmul_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  std::cout << data.matmul(data).as_series() << "\n";
  return 0;
}
```

Output

```text
pluss::Series(shape=[1], strides=[1], dtype=float64, platform=cpu, numel=1, contiguous=true)
data=[52]
```
<!-- /example -->

### Example 3

An error: the lengths must match.

<!-- example: kindle/reference/stream/matmul_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  const auto more = Stream(pluss::make_series({9.0, 2.0}));
  try {
    std::cout << data.matmul(more).as_series() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "matmul: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
matmul: Stream::matmul: null values are not supported
```
<!-- /example -->

## See Also

- [`mul`](mul.md): the products without adding
- [`sum`](sum.md): add one column

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="map.html">
    <span class="label">Previous</span>
    <span class="title">map</span>
  </a>
  <a class="next-link" href="max.html">
    <span class="label">Next</span>
    <span class="title">max</span>
  </a>
</div>
