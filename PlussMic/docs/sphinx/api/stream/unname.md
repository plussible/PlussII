<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: fa8ce46f05fe -->

# Stream::unname

[Back to Stream API Reference](../../stream_api_reference)

## Signature

```cpp
pluss::kindle::Stream pluss::kindle::Stream::unname() const
```

## What It Does

Gives a copy without a name.

## Parameters

None.

## Returns

A new `Stream`. The original is unchanged.

## Errors

Raises `pluss::Error` when the stream was declared without a value.

## Practical Examples

### Example 1

Remove a name.

<!-- example: kindle/reference/stream/unname_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  const auto price = data.name("price");
  std::cout << std::boolalpha << price.unname().named() << "\n";
  return 0;
}
```

Output

```text
false
```
<!-- /example -->

### Example 2

The named original is unchanged.

<!-- example: kindle/reference/stream/unname_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  const auto price = data.name("price");
  const auto bare = price.unname();
  std::cout << std::boolalpha << price.named() << " " << bare.named() << "\n";
  return 0;
}
```

Output

```text
true false
```
<!-- /example -->

### Example 3

Removing a name that was never set does nothing.

<!-- example: kindle/reference/stream/unname_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  std::cout << std::boolalpha << data.unname().named() << "\n";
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

<!-- example: kindle/reference/stream/unname_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const Stream data;
  try {
    std::cout << std::boolalpha << data.unname().named() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "unname: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
unname: Stream: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`name`](name.md): set a name
- [`named`](named.md): whether one is set

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="unique.html">
    <span class="label">Previous</span>
    <span class="title">unique</span>
  </a>
  <a class="next-link" href="value.html">
    <span class="label">Next</span>
    <span class="title">value</span>
  </a>
</div>
