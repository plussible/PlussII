<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 879f78c5f493 -->

# Registry::empty

[Back to Registry API Reference](../../registry_api_reference)

## Signature

```cpp
bool pluss::scribble::Registry::empty() const
```

## What It Does

Tells whether the registry has no tracks. A registry whose tracks have no states is not empty.

## Parameters

None.

## Returns

`true` when there are no tracks.

## Errors

Raises `pluss::Error` when the registry was declared without a value.

## Practical Examples

### Example 1

A registry with data.

<!-- example: scribble/reference/registry/empty_1.cpp -->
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
  std::cout << std::boolalpha << data.empty() << "\n";
  return 0;
}
```

Output

```text
false
```
<!-- /example -->

### Example 2

A registry with no tracks.

<!-- example: scribble/reference/registry/empty_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry(std::vector<std::pair<std::string, Slot>>{});
  std::cout << std::boolalpha << data.empty() << "\n";
  return 0;
}
```

Output

```text
true
```
<!-- /example -->

### Example 3

Tracks with no states.

<!-- example: scribble/reference/registry/empty_3.cpp -->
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
  const auto none = data.head(0);
  std::cout << std::boolalpha << none.empty() << "\n";
  return 0;
}
```

Output

```text
false
```
<!-- /example -->

### Example 4

An error: a registry declared without a value cannot be used.

<!-- example: scribble/reference/registry/empty_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;

int main() {
  const Registry data;
  try {
    std::cout << std::boolalpha << data.empty() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "empty: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
empty: Registry: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`nfields`](nfields.md): count the tracks
- [`shape`](shape.md): both counts

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="duplicated.html">
    <span class="label">Previous</span>
    <span class="title">duplicated</span>
  </a>
  <a class="next-link" href="encode.html">
    <span class="label">Next</span>
    <span class="title">encode</span>
  </a>
</div>
