<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 1452420d0fec -->

# Stream::dtype

[Back to Stream API Reference](../../stream_api_reference)

## Signature

```cpp
std::string pluss::kindle::Stream::dtype() const
```

## What It Does

Gives the stored type of the values as a word.

## Parameters

None.

## Returns

A `std::string`.

## Errors

Raises `pluss::Error` when the stream was declared without a value.

## Practical Examples

### Example 1

Numbers report their storage type.

<!-- example: kindle/reference/stream/dtype_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  std::cout << data.dtype() << "\n";
  const auto whole = Stream(pluss::series::arange(0, 3, pluss::ScalarType::Int64));
  std::cout << whole.dtype() << "\n";
  return 0;
}
```

Output

```text
Series[float64]
Series[int64]
```
<!-- /example -->

### Example 2

Text and times.

<!-- example: kindle/reference/stream/dtype_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_note({"fig", "apple", "fig"}));
  std::cout << data.dtype() << "\n";
  const auto days = Stream(pluss::make_timeline({"2025-01-01", "2025-06-15"}));
  std::cout << days.dtype() << "\n";
  return 0;
}
```

Output

```text
Note
Timeline
```
<!-- /example -->

### Example 3

A comparison stores true and false.

<!-- example: kindle/reference/stream/dtype_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  std::cout << data.gt(2.0).dtype() << "\n";
  return 0;
}
```

Output

```text
Series[bool]
```
<!-- /example -->

### Example 4

An error: a stream declared without a value cannot be used.

<!-- example: kindle/reference/stream/dtype_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const Stream data;
  try {
    std::cout << data.dtype() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "dtype: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
dtype: Stream: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`ptype`](ptype.md): the family
- [`astype`](astype.md): change the number type

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="dropposinf.html">
    <span class="label">Previous</span>
    <span class="title">dropposinf</span>
  </a>
  <a class="next-link" href="duplicated.html">
    <span class="label">Next</span>
    <span class="title">duplicated</span>
  </a>
</div>
