<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 3561bd21dc24 -->

# Registry::contains

[Back to Registry API Reference](../../registry_api_reference)

## Signature

```cpp
bool pluss::scribble::Registry::contains(std::string_view key) const
```

## What It Does

Tells whether the registry has a track of this name.

## Parameters

| Parameter | Meaning |
|---|---|
| `field` | The name to look for; case counts. |

## Returns

`true` when the track exists.

## Errors

Raises `pluss::Error` when the registry was declared without a value.

## Practical Examples

### Example 1

A track that exists.

<!-- example: scribble/reference/registry/contains_1.cpp -->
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
  std::cout << std::boolalpha << data.contains("score") << "\n";
  return 0;
}
```

Output

```text
true
```
<!-- /example -->

### Example 2

A track that does not.

<!-- example: scribble/reference/registry/contains_2.cpp -->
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
  std::cout << std::boolalpha << data.contains("height") << "\n";
  return 0;
}
```

Output

```text
false
```
<!-- /example -->

### Example 3

Names are exact: case counts.

<!-- example: scribble/reference/registry/contains_3.cpp -->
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
  std::cout << std::boolalpha << data.contains("Score") << "\n";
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

<!-- example: scribble/reference/registry/contains_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;

int main() {
  const Registry data;
  try {
    std::cout << std::boolalpha << data.contains("score") << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "contains: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
contains: Registry: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`get`](get.md): read it if present
- [`has`](has.md): test the values, not the names

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="conform.html">
    <span class="label">Previous</span>
    <span class="title">conform</span>
  </a>
  <a class="next-link" href="contains_all.html">
    <span class="label">Next</span>
    <span class="title">contains_all</span>
  </a>
</div>
