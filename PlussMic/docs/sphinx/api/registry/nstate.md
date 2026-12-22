<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 959f74fe10d9 -->

# Registry::nstate

[Back to Registry API Reference](../../registry_api_reference)

## Signature

```cpp
std::int64_t pluss::scribble::Registry::nstate() const
```

## What It Does

Gives the number of states every track has. It raises for tracks of different lengths: use `minstate` or `maxstate`.

## Parameters

None.

## Returns

A whole number.

## Errors

Raises `pluss::Error` when the registry was declared without a value.

## Practical Examples

### Example 1

The number of states every track has.

<!-- example: scribble/reference/registry/nstate_1.cpp -->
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
  std::cout << data.nstate() << "\n";
  return 0;
}
```

Output

```text
4
```
<!-- /example -->

### Example 2

Tracks of different lengths.

<!-- example: scribble/reference/registry/nstate_2.cpp -->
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
  try {
    std::cout << data.nstate() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "nstate: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
nstate: Registry::nstate: registry has ragged slot lengths; use minstate()/maxstate() or shape()
```
<!-- /example -->

### Example 3

One track.

<!-- example: scribble/reference/registry/nstate_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"x", Slot(pluss::make_series({1.0, 2.0, 3.0}))},
  });
  std::cout << data.nstate() << "\n";
  return 0;
}
```

Output

```text
3
```
<!-- /example -->

### Example 4

An error: a registry declared without a value cannot be used.

<!-- example: scribble/reference/registry/nstate_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;

int main() {
  const Registry data;
  try {
    std::cout << data.nstate() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "nstate: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
nstate: Registry: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`shape`](shape.md): both counts
- [`empty`](empty.md): whether there is nothing

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="notnull.html">
    <span class="label">Previous</span>
    <span class="title">notnull</span>
  </a>
  <a class="next-link" href="nt.html">
    <span class="label">Next</span>
    <span class="title">nt</span>
  </a>
</div>
