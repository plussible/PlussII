<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 879f78c5f493 -->

# Stream::empty

[Back to Stream API Reference](../../stream_api_reference)

## Signature

```cpp
bool pluss::kindle::Stream::empty() const
```

## What It Does

Whether there are no positions.

## Parameters

None.

## Returns

A `bool`.

## Errors

The last example shows the call on a stream declared without a value.

## Practical Examples

### Example 1

A filled and an emptied selection.

<!-- example: kindle/reference/stream/empty_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  std::cout << std::boolalpha << data.empty() << " " << data.head(0).empty() << "\n";
  return 0;
}
```

Output

```text
false true
```
<!-- /example -->

### Example 2

Missing values are still positions.

<!-- example: kindle/reference/stream/empty_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({1.0}), pluss::make_series({false}));
  std::cout << std::boolalpha << data.empty() << "\n";
  return 0;
}
```

Output

```text
false
```
<!-- /example -->

### Example 3

Check before reducing a filtered result.

<!-- example: kindle/reference/stream/empty_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  const auto none = data.filter(pluss::make_series({false, false, false, false, false}));
  if (none.empty()) std::cout << "nothing to reduce\n";
  return 0;
}
```

Output

```text
nothing to reduce
```
<!-- /example -->

### Example 4

A stream declared without a value.

<!-- example: kindle/reference/stream/empty_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const Stream data;
  try {
    std::cout << data.empty() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "empty: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
empty: Stream: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`size`](size.md): the number of positions
- [`shape`](shape.md): positions and columns
- [`count`](count.md): present values

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="duplicated.html">
    <span class="label">Previous</span>
    <span class="title">duplicated</span>
  </a>
  <a class="next-link" href="eq.html">
    <span class="label">Next</span>
    <span class="title">eq</span>
  </a>
</div>
