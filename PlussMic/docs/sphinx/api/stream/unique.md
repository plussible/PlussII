<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 405866cfe223 -->

# Stream::unique

[Back to Stream API Reference](../../stream_api_reference)

## Signature

```cpp
bool pluss::kindle::Stream::unique() const noexcept
```

## What It Does

Whether this handle is the only one that refers to the data. It is about sharing between handles, not about repeated values: for those use `distinct` or `duplicated`.

## Parameters

None.

## Returns

A `bool`.

## Errors

Raises nothing. A stream declared without a value gives `false`.

## Practical Examples

### Example 1

A new value is held by one handle.

<!-- example: kindle/reference/stream/unique_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  std::cout << std::boolalpha << data.unique() << "\n";
  return 0;
}
```

Output

```text
true
```
<!-- /example -->

### Example 2

A copy of the handle shares the data, so neither is the only one.

<!-- example: kindle/reference/stream/unique_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  const Stream second = data;
  std::cout << std::boolalpha << data.unique() << " " << second.unique() << "\n";
  return 0;
}
```

Output

```text
false false
```
<!-- /example -->

### Example 3

Repeated values do not matter here; `ndistinct` answers that question.

<!-- example: kindle/reference/stream/unique_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({1.0, 1.0}));
  std::cout << std::boolalpha << data.unique() << " " << data.ndistinct().to_int() << "\n";
  return 0;
}
```

Output

```text
true 1
```
<!-- /example -->

### Example 4

A value declared without data is not unique, and asking does not raise.

<!-- example: kindle/reference/stream/unique_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const Stream data;
  std::cout << std::boolalpha << data.unique() << "\n";
  return 0;
}
```

Output

```text
false
```
<!-- /example -->

## See Also

- [`distinct`](distinct.md): each different value
- [`duplicated`](duplicated.md): which positions repeat
- [`ndistinct`](ndistinct.md): how many different values

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="ts.html">
    <span class="label">Previous</span>
    <span class="title">ts</span>
  </a>
  <a class="next-link" href="unname.html">
    <span class="label">Next</span>
    <span class="title">unname</span>
  </a>
</div>
