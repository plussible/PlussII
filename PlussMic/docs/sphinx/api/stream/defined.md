<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 3685d9f2e68b -->

# Stream::defined

[Back to Stream API Reference](../../stream_api_reference)

## Signature

```cpp
bool pluss::kindle::Stream::defined() const noexcept
```

## What It Does

Whether the stream holds a value. A stream declared without one, or moved from, does not; check before using a stream that may be empty-handed.

## Parameters

None.

## Returns

A `bool`.

## Errors

Raises nothing.

## Practical Examples

### Example 1

A constructed value is defined.

<!-- example: kindle/reference/stream/defined_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  std::cout << std::boolalpha << data.defined() << "\n";
  return 0;
}
```

Output

```text
true
```
<!-- /example -->

### Example 2

A declaration without a value is not, and asking does not raise.

<!-- example: kindle/reference/stream/defined_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const Stream data;
  std::cout << std::boolalpha << data.defined() << "\n";
  return 0;
}
```

Output

```text
false
```
<!-- /example -->

### Example 3

A selection with no positions is still defined: it is empty, not missing a value.

<!-- example: kindle/reference/stream/defined_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  const auto none = data.head(0);
  std::cout << std::boolalpha << none.defined() << " " << none.empty() << "\n";
  return 0;
}
```

Output

```text
true true
```
<!-- /example -->

## See Also

- [`empty`](empty.md): whether there are no positions
- [`size`](size.md): the number of positions

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="cumsum.html">
    <span class="label">Previous</span>
    <span class="title">cumsum</span>
  </a>
  <a class="next-link" href="describe.html">
    <span class="label">Next</span>
    <span class="title">describe</span>
  </a>
</div>
