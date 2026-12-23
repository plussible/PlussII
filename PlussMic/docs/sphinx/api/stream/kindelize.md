<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 7088edc6c9f9 -->

# Stream::kindelize

[Back to Stream API Reference](../../stream_api_reference)

## Signature

```cpp
pluss::kindle::Stream pluss::kindle::Stream::kindelize() const
```

## What It Does

Returns the stream itself. It exists so that generic code can ask any container for a `Stream`.

## Parameters

None.

## Returns

A `Stream`.

## Errors

Raises `pluss::Error` when the stream was declared without a value.

## Practical Examples

### Example 1

Convert numbers.

<!-- example: kindle/reference/stream/kindelize_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  std::cout << data.kindelize().to_string() << "\n";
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

<!-- example: kindle/reference/stream/kindelize_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0}), pluss::make_series({true, false, true}));
  std::cout << data.kindelize().to_string() << "\n";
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

<!-- example: kindle/reference/stream/kindelize_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_note({"fig", "apple", "fig"}));
  std::cout << data.kindelize().to_string() << "\n";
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

<!-- example: kindle/reference/stream/kindelize_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const Stream data;
  try {
    std::cout << data.kindelize().to_string() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "kindelize: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
kindelize: Stream: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`tabelize`](tabelize.md): a plain column

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="kind.html">
    <span class="label">Previous</span>
    <span class="title">kind</span>
  </a>
  <a class="next-link" href="kurtosis.html">
    <span class="label">Next</span>
    <span class="title">kurtosis</span>
  </a>
</div>
