<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 6af5646f5d13 -->

# Stream::ncases

[Back to Stream API Reference](../../stream_api_reference)

## Signature

```cpp
std::int64_t pluss::kindle::Stream::ncases() const
```

## What It Does

The number of positions, missing ones included. It is `size` under the name used by the tables.

## Parameters

None.

## Returns

A `std::int64_t`.

## Errors

Raises `pluss::Error` when the stream was declared without a value.

## Practical Examples

### Example 1

One per position.

<!-- example: kindle/reference/stream/ncases_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  std::cout << data.ncases() << "\n";
  return 0;
}
```

Output

```text
5
```
<!-- /example -->

### Example 2

Missing values count.

<!-- example: kindle/reference/stream/ncases_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0}), pluss::make_series({true, false, true}));
  std::cout << data.ncases() << "\n";
  return 0;
}
```

Output

```text
3
```
<!-- /example -->

### Example 3

An empty selection has none.

<!-- example: kindle/reference/stream/ncases_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  std::cout << data.head(0).ncases() << "\n";
  return 0;
}
```

Output

```text
0
```
<!-- /example -->

### Example 4

An error: a stream declared without a value cannot be used.

<!-- example: kindle/reference/stream/ncases_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const Stream data;
  try {
    std::cout << data.ncases() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "ncases: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
ncases: Stream: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`size`](size.md): the same number
- [`count`](count.md): present values only

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="named.html">
    <span class="label">Previous</span>
    <span class="title">named</span>
  </a>
  <a class="next-link" href="ndistinct.html">
    <span class="label">Next</span>
    <span class="title">ndistinct</span>
  </a>
</div>
