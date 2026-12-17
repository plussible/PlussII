<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: bd286dc1ef2e -->

# Stream::stamp

[Back to Stream API Reference](../../stream_api_reference)

## Signature

```cpp
std::uint64_t pluss::kindle::Stream::stamp() const
```

## What It Does

Gives a number that identifies this handle's data as it is now. It changes when the data is edited in place, so it can tell a cache whether an earlier result still applies. It does not compare contents: use `fingerprint` for that.

## Parameters

None.

## Returns

A `std::uint64_t`. Its value differs between runs; compare two, do not store one.

## Errors

Raises `pluss::Error` when the stream was declared without a value.

## Practical Examples

### Example 1

Asking twice gives the same number.

<!-- example: kindle/reference/stream/stamp_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  std::cout << std::boolalpha << (data.stamp() == data.stamp()) << "\n";
  return 0;
}
```

Output

```text
true
```
<!-- /example -->

### Example 2

A copy of the handle refers to the same data.

<!-- example: kindle/reference/stream/stamp_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  const Stream second = data;
  std::cout << std::boolalpha << (data.stamp() == second.stamp()) << "\n";
  return 0;
}
```

Output

```text
true
```
<!-- /example -->

### Example 3

Equal contents built separately have different stamps.

<!-- example: kindle/reference/stream/stamp_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  const auto other = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  std::cout << std::boolalpha << (data.stamp() == other.stamp()) << "\n";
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

<!-- example: kindle/reference/stream/stamp_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const Stream data;
  try {
    std::cout << std::boolalpha << (data.stamp() == 0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "stamp: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
stamp: Stream: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`unique`](unique.md): whether the handle is the only one
- [`fingerprint`](fingerprint.md): a number for the contents

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="sort.html">
    <span class="label">Previous</span>
    <span class="title">sort</span>
  </a>
  <a class="next-link" href="std.html">
    <span class="label">Next</span>
    <span class="title">std</span>
  </a>
</div>
