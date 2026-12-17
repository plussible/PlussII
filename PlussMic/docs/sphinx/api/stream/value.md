<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: a14cec5d62a9 -->

# Stream::value

[Back to Stream API Reference](../../stream_api_reference)

## Signature

```cpp
pluss::kindle::StreamValue pluss::kindle::Stream::value() const
```

## What It Does

Wraps the stream as a `StreamValue`, the type reductions give back. With one position it reads as a plain number or text.

## Parameters

None.

## Returns

A `StreamValue`; read it with `as_series()`, `as_note()`, `as_timeline()`, `as_duration()`, `to_dbl()`, `to_int()` or `to_str()`.

## Errors

Raises `pluss::Error` when the stream was declared without a value; reading a plain number or text raises when there is not exactly one.

## Practical Examples

### Example 1

Read a one-position stream as a plain number.

<!-- example: kindle/reference/stream/value_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  std::cout << data.head(1).value().to_dbl() << "\n";
  return 0;
}
```

Output

```text
3
```
<!-- /example -->

### Example 2

Text.

<!-- example: kindle/reference/stream/value_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_note({"fig", "apple", "fig"}));
  std::cout << data.head(1).value().to_str() << "\n";
  return 0;
}
```

Output

```text
fig
```
<!-- /example -->

### Example 3

A longer stream gives its whole column.

<!-- example: kindle/reference/stream/value_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  std::cout << data.value().as_series() << "\n";
  return 0;
}
```

Output

```text
pluss::Series(shape=[5], strides=[1], dtype=float64, platform=cpu, numel=5, contiguous=true)
data=[3, 1, 4, 1, 5]
```
<!-- /example -->

### Example 4

An error: a plain number needs exactly one value.

<!-- example: kindle/reference/stream/value_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  try {
    std::cout << data.value().to_dbl() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "value: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
value: StreamValue::host: Stream must contain exactly one value
```
<!-- /example -->

### Example 5

An error: a stream declared without a value cannot be used.

<!-- example: kindle/reference/stream/value_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const Stream data;
  try {
    std::cout << data.value().to_dbl() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "value: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
value: StreamValue::host: value is undefined. It has no value: it was declared without one, or its value was moved to another variable. Give it a value before passing it.
```
<!-- /example -->

## See Also

- [`size`](size.md): how many there are
- [`take`](take.md): pick positions

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="unname.html">
    <span class="label">Previous</span>
    <span class="title">unname</span>
  </a>
  <a class="next-link" href="var.html">
    <span class="label">Next</span>
    <span class="title">var</span>
  </a>
</div>
