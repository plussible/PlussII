<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: b580397e4b47 -->

# Registry::ragged

[Back to Registry API Reference](../../registry_api_reference)

## Signature

```cpp
pluss::scribble::Registry pluss::scribble::Registry::ragged(const pluss::mic::Policy::Ragged& policy) const
pluss::scribble::Registry pluss::scribble::Registry::ragged(std::nullopt_t) const
std::optional<pluss::mic::Policy::Ragged> pluss::scribble::Registry::ragged() const
```

## What It Does

Reads, sets or clears the ragged policy a registry carries. A carried policy is used by operations on tracks of different lengths unless one is passed to the call.

## Parameters

| Parameter | Meaning |
|---|---|
| `policy` | The policy to carry. |
| `nullopt` | Clears the carried policy. |

## Returns

With no argument, an optional policy. With a policy or `std::nullopt`, a new `Registry` that carries it or none.

## Errors

Raises `pluss::Error` when the registry was declared without a value.

## Practical Examples

### Example 1

A registry starts with no ragged policy of its own.

<!-- example: scribble/reference/registry/ragged_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"v", Slot(pluss::make_series({1.0, 5.0, 9.0, 12.0}))},
      {"w", Slot(pluss::make_series({2.0, 4.0, 6.0, 8.0}))},
  });
  std::cout << data.ragged().has_value() << "\n";
  return 0;
}
```

Output

```text
0
```
<!-- /example -->

### Example 2

Set one; it is carried by the registry and the results made from it.

<!-- example: scribble/reference/registry/ragged_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"v", Slot(pluss::make_series({1.0, 5.0, 9.0, 12.0}))},
      {"w", Slot(pluss::make_series({2.0, 4.0, 6.0, 8.0}))},
  });
  const auto policy = pluss::kindle::RaggedPolicy::defaults(pluss::kindle::OpClass::Elementwise);
  const auto carried = data.ragged(policy);
  std::cout << carried.ragged().has_value() << "\n";
  return 0;
}
```

Output

```text
1
```
<!-- /example -->

### Example 3

Remove it again.

<!-- example: scribble/reference/registry/ragged_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"v", Slot(pluss::make_series({1.0, 5.0, 9.0, 12.0}))},
      {"w", Slot(pluss::make_series({2.0, 4.0, 6.0, 8.0}))},
  });
  const auto policy = pluss::kindle::RaggedPolicy::defaults(pluss::kindle::OpClass::Elementwise);
  const auto carried = data.ragged(policy);
  std::cout << carried.ragged(std::nullopt).ragged().has_value() << "\n";
  return 0;
}
```

Output

```text
0
```
<!-- /example -->

### Example 4

An error: a registry declared without a value cannot be used.

<!-- example: scribble/reference/registry/ragged_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;

int main() {
  Registry none;
  try {
    std::cout << none.ragged().has_value() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "ragged: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
ragged: Registry: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`add`](add.md): an operation that uses it

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="radd.html">
    <span class="label">Previous</span>
    <span class="title">radd</span>
  </a>
  <a class="next-link" href="rand.html">
    <span class="label">Next</span>
    <span class="title">rand</span>
  </a>
</div>
