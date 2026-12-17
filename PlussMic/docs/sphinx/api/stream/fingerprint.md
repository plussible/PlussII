<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 5245a91e3b16 -->

# Stream::fingerprint

[Back to Stream API Reference](../../stream_api_reference)

## Signature

```cpp
std::uint64_t pluss::kindle::Stream::fingerprint() const
```

## What It Does

Gives a number computed from the contents: kind, length, which values are missing, and the values. Equal contents give equal numbers, so it can detect that data changed or that two copies match.

## Parameters

None.

## Returns

A `std::uint64_t`.

## Errors

Raises `pluss::Error` when the stream was declared without a value.

## Practical Examples

### Example 1

Equal contents, equal numbers.

<!-- example: kindle/reference/stream/fingerprint_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  const auto other = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  std::cout << std::boolalpha << (data.fingerprint() == other.fingerprint()) << "\n";
  return 0;
}
```

Output

```text
true
```
<!-- /example -->

### Example 2

One different value changes it.

<!-- example: kindle/reference/stream/fingerprint_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  const auto other = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 6.0}));
  std::cout << std::boolalpha << (data.fingerprint() == other.fingerprint()) << "\n";
  return 0;
}
```

Output

```text
false
```
<!-- /example -->

### Example 3

Which values are missing is part of the contents.

<!-- example: kindle/reference/stream/fingerprint_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0}), pluss::make_series({true, false, true}));
  const auto other = Stream(pluss::make_series({3.0, 1.0, 4.0}));
  std::cout << std::boolalpha << (data.fingerprint() == other.fingerprint()) << "\n";
  return 0;
}
```

Output

```text
false
```
<!-- /example -->

### Example 4

An error: a stream declared without a value cannot be used.

<!-- example: kindle/reference/stream/fingerprint_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const Stream data;
  try {
    std::cout << std::boolalpha << (data.fingerprint() == 0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "fingerprint: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
fingerprint: Stream: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`stamp`](stamp.md): identifies the handle's data, not the contents
- [`eq`](eq.md): compare value by value

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="filter.html">
    <span class="label">Previous</span>
    <span class="title">filter</span>
  </a>
  <a class="next-link" href="floordiv.html">
    <span class="label">Next</span>
    <span class="title">floordiv</span>
  </a>
</div>
