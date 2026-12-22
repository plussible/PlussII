<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 3685d9f2e68b -->

# Registry::defined

[Back to Registry API Reference](../../registry_api_reference)

## Signature

```cpp
bool pluss::scribble::Registry::defined() const noexcept
```

## What It Does

Tells whether the registry has a value. A registry declared without one, or moved from, is not defined and raises an error when used.

## Parameters

None.

## Returns

`true` when the registry has a value.

## Errors

Never raises.

## Practical Examples

### Example 1

A registry built from tracks.

<!-- example: scribble/reference/registry/defined_1.cpp -->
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

A registry declared without a value.

<!-- example: scribble/reference/registry/defined_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;

int main() {
  Registry data;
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

A moved-from registry has no value.

<!-- example: scribble/reference/registry/defined_3.cpp -->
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
  const auto moved = std::move(data);
  std::cout << std::boolalpha << data.defined() << "\n";
  return 0;
}
```

Output

```text
true
```
<!-- /example -->

### Example 4

A registry with no tracks is still defined.

<!-- example: scribble/reference/registry/defined_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry(std::vector<std::pair<std::string, Slot>>{});
  std::cout << std::boolalpha << data.defined() << "\n";
  return 0;
}
```

Output

```text
true
```
<!-- /example -->

## See Also

- [`empty`](empty.md): whether it holds data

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
