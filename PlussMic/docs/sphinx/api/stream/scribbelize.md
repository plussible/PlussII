<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: b44f43aadb0d -->

# Stream::scribbelize

[Back to Stream API Reference](../../stream_api_reference)

## Signature

```cpp
pluss::scribble::Slot pluss::kindle::Stream::scribbelize() const
```

## What It Does

Converts to a `Slot`. A slot can then hold other kinds beside these values.

## Parameters

None.

## Returns

A `Slot`.

## Errors

Raises `pluss::Error` when the stream was declared without a value.

## Practical Examples

### Example 1

Convert numbers.

<!-- example: kindle/reference/stream/scribbelize_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  std::cout << data.scribbelize() << "\n";
  return 0;
}
```

Output

```text
0  3
1  1
2  4
3  1
4  5
ptype: Series
```
<!-- /example -->

### Example 2

Missing values come across.

<!-- example: kindle/reference/stream/scribbelize_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0}), pluss::make_series({true, false, true}));
  std::cout << data.scribbelize() << "\n";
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

### Example 3

Text.

<!-- example: kindle/reference/stream/scribbelize_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_note({"fig", "apple", "fig"}));
  std::cout << data.scribbelize() << "\n";
  return 0;
}
```

Output

```text
0  fig
1  apple
2  fig
ptype: Note
```
<!-- /example -->

### Example 4

An error: a stream declared without a value cannot be used.

<!-- example: kindle/reference/stream/scribbelize_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const Stream data;
  try {
    std::cout << data.scribbelize() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "scribbelize: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
scribbelize: Stream::scribbelize: stream undefined
```
<!-- /example -->

## See Also

- [`tabelize`](tabelize.md): a plain column

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="scan.html">
    <span class="label">Previous</span>
    <span class="title">scan</span>
  </a>
  <a class="next-link" href="se.html">
    <span class="label">Next</span>
    <span class="title">se</span>
  </a>
</div>
