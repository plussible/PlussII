<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 79bf9123403b -->

# Registry::rxor

[Back to Registry API Reference](../../registry_api_reference)

## Signature

```cpp
pluss::scribble::Registry pluss::scribble::Registry::rxor(const pluss::scribble::Registry& other) const
pluss::scribble::Registry pluss::scribble::Registry::rxor(const pluss::scribble::Registry& other, const pluss::mic::Policy::Ragged& policy) const
pluss::scribble::Registry pluss::scribble::Registry::rxor(const pluss::scribble::Registry& other, const pluss::mic::Policy::Ragged& policy, const pluss::scribble::Policy::Kinds& kinds) const
pluss::scribble::Registry pluss::scribble::Registry::rxor(const pluss::scribble::Registry& other, const pluss::scribble::Policy::Kinds& kinds) const
```

## What It Does

The reflected form of `lxor`: `a.rxor(b)` is `b.lxor(a)`. The result is the same for these symmetric operations.

## Parameters

| Parameter | Meaning |
|---|---|
| `other` | A registry of true and false with the same tracks. |
| `policy` | How a ragged registry is lined up with the other. |

## Returns

A new `Registry`. The original is unchanged.

## Errors

Raises `pluss::Error` when the registry was declared without a value.

## Practical Examples

### Example 1

The right-hand form of the same operation.

<!-- example: scribble/reference/registry/rxor_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"x", Slot(pluss::make_series({1.0, 0.0, 1.0, 0.0}))},
  });
  const auto other = Registry({
      {"x", Slot(pluss::make_series({1.0, 1.0, 0.0, 0.0}))},
  });
  const auto a = data.gt(0.5);
  const auto b = other.gt(0.5);
  std::cout << a.rxor(b) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=1
states=4
------------------------------------------------------------------------------------------------------------------------
track | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
x     | Series | 4      | [false, true, true, false]
========================================================================================================================
```
<!-- /example -->

### Example 2

Same result as the `l` form for these symmetric operations.

<!-- example: scribble/reference/registry/rxor_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"x", Slot(pluss::make_series({1.0, 0.0, 1.0, 0.0}))},
  });
  const auto other = Registry({
      {"x", Slot(pluss::make_series({1.0, 1.0, 0.0, 0.0}))},
  });
  const auto a = data.gt(0.5);
  const auto b = other.gt(0.5);
  std::cout << a.lxor(b) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=1
states=4
------------------------------------------------------------------------------------------------------------------------
track | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
x     | Series | 4      | [false, true, true, false]
========================================================================================================================
```
<!-- /example -->

### Example 3

A policy for a shorter registry.

<!-- example: scribble/reference/registry/rxor_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"x", Slot(pluss::make_series({1.0, 0.0, 1.0, 0.0}))},
  });
  const auto other = Registry({
      {"x", Slot(pluss::make_series({1.0, 1.0}))},
  });
  const auto a = data.gt(0.5);
  const auto b = other.gt(0.5);
  pluss::mic::Policy::Ragged policy;
  policy.absent = pluss::mic::Policy::Absent::Null;
  std::cout << a.rxor(b, policy) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=1
states=4
------------------------------------------------------------------------------------------------------------------------
track | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
x     | Series | 4      | [false, true, NULL, NULL]
========================================================================================================================
```
<!-- /example -->

### Example 4

An error: a registry declared without a value cannot be used.

<!-- example: scribble/reference/registry/rxor_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;

int main() {
  const Registry data;
  try {
    std::cout << data.rxor(data) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "rxor: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
rxor: Registry::rxor: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`lxor`](lxor.md): the plain form

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="rtruediv.html">
    <span class="label">Previous</span>
    <span class="title">rtruediv</span>
  </a>
  <a class="next-link" href="sample.html">
    <span class="label">Next</span>
    <span class="title">sample</span>
  </a>
</div>
