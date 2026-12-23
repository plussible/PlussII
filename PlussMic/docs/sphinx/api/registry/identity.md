<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 148ab5181847 -->

# Registry::identity

[Back to Registry API Reference](../../registry_api_reference)

## Signature

```cpp
const void* pluss::scribble::Registry::identity() const noexcept
```

## What It Does

Gives an opaque address that is equal for copies of the same handle. Use it only to tell whether two registries are one handle; it is valid as a cache track only while a copy is kept alive.

## Parameters

None.

## Returns

An opaque pointer.

## Errors

Never raises.

## Practical Examples

### Example 1

A handle and its copy are the same handle.

<!-- example: scribble/reference/registry/identity_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"score", Slot(pluss::make_series({3.0, 1.0, 4.0, 2.0}))},
      {"visits", Slot(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  const auto same = data;
  std::cout << std::boolalpha << (data.identity() == same.identity()) << "\n";
  return 0;
}
```

Output

```text
true
```
<!-- /example -->

### Example 2

A deep copy is a different handle.

<!-- example: scribble/reference/registry/identity_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"score", Slot(pluss::make_series({3.0, 1.0, 4.0, 2.0}))},
      {"visits", Slot(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  std::cout << std::boolalpha << (data.identity() == data.copy().identity()) << "\n";
  return 0;
}
```

Output

```text
false
```
<!-- /example -->

### Example 3

A registry without a value has no handle, so its identity is null; nothing is raised.

<!-- example: scribble/reference/registry/identity_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;

int main() {
  Registry data;
  std::cout << std::boolalpha << (data.identity() == nullptr) << "\n";
  return 0;
}
```

Output

```text
true
```
<!-- /example -->

## See Also

- [`stamp`](stamp.md): a token for the storage
- [`unique`](unique.md): whether the handle is the only one

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="head.html">
    <span class="label">Previous</span>
    <span class="title">head</span>
  </a>
  <a class="next-link" href="info.html">
    <span class="label">Next</span>
    <span class="title">info</span>
  </a>
</div>
