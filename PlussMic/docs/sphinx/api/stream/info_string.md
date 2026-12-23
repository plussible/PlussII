<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: b1a2aeba4233 -->

# Stream::info_string

[Back to Stream API Reference](../../stream_api_reference)

## Signature

```cpp
std::string pluss::kindle::Stream::info_string() const
```

## What It Does

Gives the printed summary as text, so that it can be stored or logged.

## Parameters

None.

## Returns

A `std::string`.

## Errors

Raises `pluss::Error` when the stream was declared without a value.

## Practical Examples

### Example 1

A summary of size and type.

<!-- example: kindle/reference/stream/info_string_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  std::cout << data.info_string() << "\n";
  return 0;
}
```

Output

```text
Stream Info
Name: <unnamed>
Kind: Series
Dtype: float64
Cases: 5
Non-Null Cases: 5
Null Cases: 0
```
<!-- /example -->

### Example 2

Missing values and text.

<!-- example: kindle/reference/stream/info_string_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0}), pluss::make_series({true, false, true}));
  std::cout << data.info_string() << "\n";
  const auto words = Stream(pluss::make_note({"a"}));
  std::cout << words.info_string() << "\n";
  return 0;
}
```

Output

```text
Stream Info
Name: <unnamed>
Kind: Series
Dtype: float64
Cases: 3
Non-Null Cases: 2
Null Cases: 1
Stream Info
Name: <unnamed>
Kind: Note
Dtype: utf8
Cases: 1
Non-Null Cases: 1
Null Cases: 0
```
<!-- /example -->

### Example 3

An error: a stream declared without a value cannot be used.

<!-- example: kindle/reference/stream/info_string_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const Stream data;
  try {
    std::cout << data.info_string() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "info_string: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
info_string: Stream: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`info`](info.md): print it
- [`describe`](describe.md): statistics of the values

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="info.html">
    <span class="label">Previous</span>
    <span class="title">info</span>
  </a>
  <a class="next-link" href="interp.html">
    <span class="label">Next</span>
    <span class="title">interp</span>
  </a>
</div>
