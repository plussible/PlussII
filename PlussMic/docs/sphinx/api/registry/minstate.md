<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 1dceb4414975 -->

# Registry::minstate

[Back to Registry API Reference](../../registry_api_reference)

## Signature

```cpp
std::int64_t pluss::scribble::Registry::minstate() const
```

## What It Does

Gives the number of states of the shortest track.

## Parameters

None.

## Returns

A whole number.

## Errors

Raises `pluss::Error` when the registry was declared without a value.

## Practical Examples

### Example 1

The number of states of the shortest track.

<!-- example: scribble/reference/registry/minstate_1.cpp -->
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
  std::cout << data.minstate() << "\n";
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

<!-- example: scribble/reference/registry/minstate_2.cpp -->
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
  std::cout << data.minstate() << "\n";
  return 0;
}
```

Output

```text
2
```
<!-- /example -->

### Example 3

One track.

<!-- example: scribble/reference/registry/minstate_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"x", Slot(pluss::make_series({1.0, 2.0, 3.0}))},
  });
  std::cout << data.minstate() << "\n";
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

<!-- example: scribble/reference/registry/minstate_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;

int main() {
  const Registry data;
  try {
    std::cout << data.minstate() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "minstate: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
minstate: Registry: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`shape`](shape.md): both counts
- [`empty`](empty.md): whether there is nothing

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="min.html">
    <span class="label">Previous</span>
    <span class="title">min</span>
  </a>
  <a class="next-link" href="mod.html">
    <span class="label">Next</span>
    <span class="title">mod</span>
  </a>
</div>
