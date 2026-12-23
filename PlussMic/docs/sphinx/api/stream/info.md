<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 0427c81c9d26 -->

# Stream::info

[Back to Stream API Reference](../../stream_api_reference)

## Signature

```cpp
void pluss::kindle::Stream::info() const
void pluss::kindle::Stream::info(std::ostream& os) const
```

## What It Does

Prints a short summary of the size and type.

## Parameters

| Parameter | Meaning |
|---|---|
| `os` | The stream to write to; without it the summary goes to the screen. |

## Returns

Nothing.

## Errors

Raises `pluss::Error` when the stream was declared without a value.

## Practical Examples

### Example 1

To the screen.

<!-- example: kindle/reference/stream/info_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  data.info();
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

To any output stream.

<!-- example: kindle/reference/stream/info_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>
#include <sstream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0}), pluss::make_series({true, false, true}));
  std::ostringstream report;
  data.info(report);
  std::cout << report.str();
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
```
<!-- /example -->

### Example 3

An error: a stream declared without a value cannot be used.

<!-- example: kindle/reference/stream/info_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const Stream data;
  try {
    data.info();
  } catch (const pluss::Error& e) {
    std::cout << "info: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
info: Stream: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`info_string`](info_string.md): the summary as text
- [`describe`](describe.md): statistics of the values

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="head.html">
    <span class="label">Previous</span>
    <span class="title">head</span>
  </a>
  <a class="next-link" href="info_string.html">
    <span class="label">Next</span>
    <span class="title">info_string</span>
  </a>
</div>
