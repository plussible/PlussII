<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 9d39b1108865 -->

# Registry::matmul

[Back to Registry API Reference](../../registry_api_reference)

## Signature

```cpp
pluss::scribble::Registry pluss::scribble::Registry::matmul(const pluss::scribble::Registry& other) const
```

## What It Does

Multiplies two registries as matrices: each state is a state, each track a column. Every track must be numbers of the same length.

## Parameters

| Parameter | Meaning |
|---|---|
| `other` | The right-hand registry; its number of states must equal this registry's number of tracks. |

## Returns

A new `Registry` with the tracks of the other registry.

## Errors

Raises `pluss::Error` when the registry was declared without a value.

## Practical Examples

### Example 1

Matrix product: the tracks of this registry times the states of the other.

<!-- example: scribble/reference/registry/matmul_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto m = Registry({
      {"a", Slot(pluss::make_series({1.0, 2.0}))},
      {"b", Slot(pluss::make_series({3.0, 4.0}))},
  });
  std::cout << m.matmul(m) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=2
states=2
------------------------------------------------------------------------------------------------------------------------
track | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
a     | Series | 2      | [7, 10]
b     | Series | 2      | [15, 22]
========================================================================================================================
```
<!-- /example -->

### Example 2

A non-square product.

<!-- example: scribble/reference/registry/matmul_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto m = Registry({
      {"a", Slot(pluss::make_series({1.0, 2.0}))},
      {"b", Slot(pluss::make_series({3.0, 4.0}))},
  });
  const auto n = Registry({
      {"c", Slot(pluss::make_series({1.0, 1.0}))},
  });
  std::cout << m.matmul(n) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=1
states=2
------------------------------------------------------------------------------------------------------------------------
track | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
c     | Series | 2      | [4, 6]
========================================================================================================================
```
<!-- /example -->

### Example 3

An error: the number of tracks must equal the other's number of states.

<!-- example: scribble/reference/registry/matmul_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto m = Registry({
      {"a", Slot(pluss::make_series({1.0, 2.0}))},
      {"b", Slot(pluss::make_series({3.0, 4.0}))},
  });
  const auto n = Registry({
      {"c", Slot(pluss::make_series({1.0, 1.0, 1.0}))},
  });
  try {
    std::cout << m.matmul(n) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "matmul: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
matmul: Registry::matmul: the number of tracks of this registry must equal the number of states of the other
```
<!-- /example -->

### Example 4

An error: a registry declared without a value cannot be used.

<!-- example: scribble/reference/registry/matmul_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;

int main() {
  Registry none;
  try {
    std::cout << none.matmul(none) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "matmul: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
matmul: Registry::matmul: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`stats`](stats.md): summary of tracks
- [`tabelize`](tabelize.md): make the registry rectangular first

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="match_keys.html">
    <span class="label">Previous</span>
    <span class="title">match_keys</span>
  </a>
  <a class="next-link" href="max.html">
    <span class="label">Next</span>
    <span class="title">max</span>
  </a>
</div>
