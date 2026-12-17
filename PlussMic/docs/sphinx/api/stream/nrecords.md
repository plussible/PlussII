<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 62bf86d0fb06 -->

# Stream::nrecords

[Back to Stream API Reference](../../stream_api_reference)

## Signature

```cpp
std::int64_t pluss::kindle::Stream::nrecords() const
```

## What It Does

The number of records. For a stream every position is one record, so it equals `size`.

## Parameters

None.

## Returns

A `std::int64_t`.

## Errors

Raises `pluss::Error` when the stream was declared without a value.

## Practical Examples

### Example 1

One per position.

<!-- example: kindle/reference/stream/nrecords_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  std::cout << data.nrecords() << "\n";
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

<!-- example: kindle/reference/stream/nrecords_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0}), pluss::make_series({true, false, true}));
  std::cout << data.nrecords() << "\n";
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

<!-- example: kindle/reference/stream/nrecords_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  std::cout << data.head(0).nrecords() << "\n";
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

<!-- example: kindle/reference/stream/nrecords_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const Stream data;
  try {
    std::cout << data.nrecords() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "nrecords: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
nrecords: Stream: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`size`](size.md): the same number
- [`ncases`](ncases.md): the same number

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="nposinf.html">
    <span class="label">Previous</span>
    <span class="title">nposinf</span>
  </a>
  <a class="next-link" href="nt.html">
    <span class="label">Next</span>
    <span class="title">nt</span>
  </a>
</div>
