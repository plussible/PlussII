<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 76c25b5d84d4 -->

# Stream::shape

[Back to Stream API Reference](../../stream_api_reference)

## Signature

```cpp
std::pair<std::int64_t, std::int64_t> pluss::kindle::Stream::shape() const
```

## What It Does

The number of positions and the number of columns, which is always 1.

## Parameters

None.

## Returns

A `std::pair<std::int64_t, std::int64_t>`.

## Errors

The last example shows the call on a stream declared without a value.

## Practical Examples

### Example 1

Positions and one column.

<!-- example: kindle/reference/stream/shape_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  const auto [rows, columns] = data.shape();
  std::cout << rows << " x " << columns << "\n";
  return 0;
}
```

Output

```text
5 x 1
```
<!-- /example -->

### Example 2

Missing values are still positions.

<!-- example: kindle/reference/stream/shape_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}), pluss::make_series({true, false, true, true, false}));
  std::cout << data.shape().first << "\n";
  return 0;
}
```

Output

```text
5
```
<!-- /example -->

### Example 3

An empty selection has no positions.

<!-- example: kindle/reference/stream/shape_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  const auto none = data.head(0);
  std::cout << none.shape().first << " x " << none.shape().second << "\n";
  return 0;
}
```

Output

```text
0 x 1
```
<!-- /example -->

### Example 4

A stream declared without a value.

<!-- example: kindle/reference/stream/shape_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const Stream data;
  try {
    std::cout << data.shape().first << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "shape: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
shape: Stream: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`size`](size.md): the number of positions
- [`empty`](empty.md): whether there are none
- [`count`](count.md): present values

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="select.html">
    <span class="label">Previous</span>
    <span class="title">select</span>
  </a>
  <a class="next-link" href="shift.html">
    <span class="label">Next</span>
    <span class="title">shift</span>
  </a>
</div>
