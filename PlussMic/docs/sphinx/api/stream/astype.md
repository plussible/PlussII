<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 59869aeeb7b1 -->

# Stream::astype

[Back to Stream API Reference](../../stream_api_reference)

## Signature

```cpp
pluss::kindle::Stream pluss::kindle::Stream::astype(pluss::codem::ScalarType dtype) const
```

## What It Does

Changes the number type of the values. Use `cast` to change the kind, for example text to numbers.

## Parameters

| Parameter | Meaning |
|---|---|
| `dtype` | The `pluss::ScalarType` to convert to. |

## Returns

A new `Stream`. The original is unchanged.

## Errors

Raises `pluss::Error` when the stream was declared without a value.

## Practical Examples

### Example 1

Change whole numbers to decimals.

<!-- example: kindle/reference/stream/astype_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::series::arange(0, 3, pluss::ScalarType::Int64));
  std::cout << data.astype(pluss::ScalarType::Float64).to_string() << "\n";
  return 0;
}
```

Output

```text
0  0
1  1
2  2
ptype: Series
```
<!-- /example -->

### Example 2

Decimals cut to whole numbers.

<!-- example: kindle/reference/stream/astype_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({1.9, -1.9}));
  std::cout << data.astype(pluss::ScalarType::Int64).to_string() << "\n";
  return 0;
}
```

Output

```text
0  1
1  -1
ptype: Series
```
<!-- /example -->

### Example 3

Missing values stay missing.

<!-- example: kindle/reference/stream/astype_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0}), pluss::make_series({true, false, true}));
  std::cout << data.astype(pluss::ScalarType::Float32).to_string() << "\n";
  return 0;
}
```

Output

```text
0  3
1  NULL
2  4
ptype: Series
```
<!-- /example -->

### Example 4

An error: a stream declared without a value cannot be used.

<!-- example: kindle/reference/stream/astype_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const Stream data;
  try {
    std::cout << data.astype(pluss::ScalarType::Float32).to_string() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "astype: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
astype: Stream: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`cast`](cast.md): change the kind
- [`dtype`](dtype.md): the current type

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="as_timeline.html">
    <span class="label">Previous</span>
    <span class="title">as_timeline</span>
  </a>
  <a class="next-link" href="between.html">
    <span class="label">Next</span>
    <span class="title">between</span>
  </a>
</div>
