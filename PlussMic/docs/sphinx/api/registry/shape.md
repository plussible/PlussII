<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 76c25b5d84d4 -->

# Registry::shape

[Back to Registry API Reference](../../registry_api_reference)

## Signature

```cpp
std::pair<std::int64_t, std::int64_t> pluss::scribble::Registry::shape() const
```

## What It Does

Gives the number of states and the number of tracks as a pair. With tracks of different lengths the states are those of the longest track.

## Parameters

None.

## Returns

A pair: states first, tracks second.

## Errors

Raises `pluss::Error` when the registry was declared without a value.

## Practical Examples

### Example 1

Entries and tracks as a pair.

<!-- example: scribble/reference/registry/shape_1.cpp -->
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
  const auto [states, fields] = data.shape();
  std::cout << states << " " << fields << "\n";
  return 0;
}
```

Output

```text
4 2
```
<!-- /example -->

### Example 2

Tracks of different lengths: the states are those of the longest track.

<!-- example: scribble/reference/registry/shape_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"score", Slot(pluss::make_series({3.0, 1.0, 4.0, 2.0}))},
      {"visits", Slot(pluss::make_series({10.0, 20.0}))},
  });
  const auto [states, fields] = data.shape();
  std::cout << states << " " << fields << "\n";
  return 0;
}
```

Output

```text
4 2
```
<!-- /example -->

### Example 3

A registry with no tracks.

<!-- example: scribble/reference/registry/shape_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry(std::vector<std::pair<std::string, Slot>>{});
  const auto [states, fields] = data.shape();
  std::cout << states << " " << fields << "\n";
  return 0;
}
```

Output

```text
0 0
```
<!-- /example -->

### Example 4

An error: a registry declared without a value cannot be used.

<!-- example: scribble/reference/registry/shape_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;

int main() {
  const Registry data;
  try {
    const auto [states, fields] = data.shape();
    std::cout << states << fields << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "shape: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
shape: Registry: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`nfields`](nfields.md): tracks only
- [`maxstate`](maxstate.md): states only

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="set.html">
    <span class="label">Previous</span>
    <span class="title">set</span>
  </a>
  <a class="next-link" href="shift.html">
    <span class="label">Next</span>
    <span class="title">shift</span>
  </a>
</div>
