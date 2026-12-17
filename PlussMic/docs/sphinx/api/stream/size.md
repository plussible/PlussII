<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 1ce95b95829f -->

# Stream::size

[Back to Stream API Reference](../../stream_api_reference)

## Signature

```cpp
std::int64_t pluss::kindle::Stream::size() const
```

## What It Does

The number of positions, missing ones included.

## Parameters

None.

## Returns

A `std::int64_t`.

## Errors

The last example shows the call on a stream declared without a value.

## Practical Examples

### Example 1

Missing values count as positions.

<!-- example: kindle/reference/stream/size_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}), pluss::make_series({true, false, true, true, false}));
  std::cout << data.size() << "\n";
  return 0;
}
```

Output

```text
5
```
<!-- /example -->

### Example 2

Text, and an empty selection.

<!-- example: kindle/reference/stream/size_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_note({"fig", "apple", "pear", "fig", "kiwi"}));
  std::cout << data.size() << " " << data.head(0).size() << "\n";
  return 0;
}
```

Output

```text
5 0
```
<!-- /example -->

### Example 3

`count` leaves out the missing values.

<!-- example: kindle/reference/stream/size_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}), pluss::make_series({true, false, true, true, false}));
  std::cout << data.size() << " positions, " << data.count().to_int() << " present" << "\n";
  return 0;
}
```

Output

```text
5 positions, 3 present
```
<!-- /example -->

### Example 4

A stream declared without a value.

<!-- example: kindle/reference/stream/size_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const Stream data;
  try {
    std::cout << data.size() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "size: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
size: Stream: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`empty`](empty.md): whether there are none
- [`shape`](shape.md): positions and columns
- [`count`](count.md): present values

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="shuffle.html">
    <span class="label">Previous</span>
    <span class="title">shuffle</span>
  </a>
  <a class="next-link" href="skew.html">
    <span class="label">Next</span>
    <span class="title">skew</span>
  </a>
</div>
