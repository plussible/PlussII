<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 413c2d4a24ca -->

# Stream::dropinvalid

[Back to Stream API Reference](../../stream_api_reference)

## Signature

```cpp
pluss::kindle::Stream pluss::kindle::Stream::dropinvalid() const
```

## What It Does

Removes what cannot be used in a calculation: missing values and, among numbers, not-a-number and infinity.

## Parameters

None.

## Returns

A new `Stream`. The original is unchanged.

## Errors

Raises `pluss::Error` when the stream was declared without a value.

## Practical Examples

### Example 1

Missing, not-a-number and infinity together.

<!-- example: kindle/reference/stream/dropinvalid_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>
#include <limits>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({1.0, std::numeric_limits<double>::quiet_NaN(), std::numeric_limits<double>::infinity(), 2.0}),
      pluss::make_series({true, true, true, false}));
  std::cout << data.dropinvalid().to_string() << "\n";
  return 0;
}
```

Output

```text
0  1
ptype: Series
```
<!-- /example -->

### Example 2

Clean data is untouched.

<!-- example: kindle/reference/stream/dropinvalid_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  std::cout << data.dropinvalid().to_string() << "\n";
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

### Example 3

Text is only invalid where missing.

<!-- example: kindle/reference/stream/dropinvalid_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_note({"a", "b"}), pluss::make_series({true, false}));
  std::cout << data.dropinvalid().to_string() << "\n";
  return 0;
}
```

Output

```text
0  a
ptype: Note
```
<!-- /example -->

### Example 4

An error: a stream declared without a value cannot be used.

<!-- example: kindle/reference/stream/dropinvalid_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const Stream data;
  try {
    std::cout << data.dropinvalid().to_string() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "dropinvalid: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
dropinvalid: Stream: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`invalid`](invalid.md): find them
- [`isnull`](isnull.md): missing values only

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="dropinf.html">
    <span class="label">Previous</span>
    <span class="title">dropinf</span>
  </a>
  <a class="next-link" href="dropnan.html">
    <span class="label">Next</span>
    <span class="title">dropnan</span>
  </a>
</div>
