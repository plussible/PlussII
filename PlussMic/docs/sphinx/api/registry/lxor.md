<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: e7163456a1fd -->

# Registry::lxor

[Back to Registry API Reference](../../registry_api_reference)

## Signature

```cpp
pluss::scribble::Registry pluss::scribble::Registry::lxor(const pluss::scribble::Registry& other) const
pluss::scribble::Registry pluss::scribble::Registry::lxor(const pluss::scribble::Registry& other, const pluss::mic::Policy::Ragged& policy) const
pluss::scribble::Registry pluss::scribble::Registry::lxor(const pluss::scribble::Registry& other, const pluss::mic::Policy::Ragged& policy, const pluss::scribble::Policy::Kinds& kinds) const
pluss::scribble::Registry pluss::scribble::Registry::lxor(const pluss::scribble::Registry& other, const pluss::scribble::Policy::Kinds& kinds) const
```

## What It Does

Gives true where exactly one is true, state by state, for every track. Both registries hold true and false, as the comparison methods give.

## Parameters

| Parameter | Meaning |
|---|---|
| `other` | A registry of true and false; its tracks are paired with this one's by name. |
| `policy` | How a ragged registry is lined up with the other, as for [`Registry::add`](add.md). |

## Returns

A new `Registry`. The original is unchanged.

## Errors

Raises `pluss::Error` when a paired track does not hold true and false, when the policy cannot be applied to the lengths given, and when either registry was declared without a value. Tracks only one side has are kept as they are.

## Practical Examples

### Example 1

True where exactly one is true.

<!-- example: scribble/reference/registry/lxor_1.cpp -->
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

### Example 2

A shorter registry: a policy sets what the absent states become.

<!-- example: scribble/reference/registry/lxor_2.cpp -->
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
  std::cout << a.lxor(b, policy) << "\n";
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

### Example 3

A missing value gives a missing answer.

<!-- example: scribble/reference/registry/lxor_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"x", Slot(pluss::make_series({1.0, 0.0, 1.0}), pluss::make_series({true, false, true}))},
  });
  const auto other = Registry({
      {"x", Slot(pluss::make_series({1.0, 1.0, 0.0}))},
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
states=3
------------------------------------------------------------------------------------------------------------------------
track | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
x     | Series | 3      | [false, NULL, true]
========================================================================================================================
```
<!-- /example -->

### Example 4

A track only one side has is kept as it is.

<!-- example: scribble/reference/registry/lxor_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"x", Slot(pluss::make_series({1.0, 0.0}))},
  });
  const auto other = Registry({
      {"y", Slot(pluss::make_series({1.0, 0.0}))},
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
scribble::Registry  tracks=2
states=2
------------------------------------------------------------------------------------------------------------------------
track | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
x     | Series | 2      | [true, false]
y     | Series | 2      | [true, false]
========================================================================================================================
```
<!-- /example -->

### Example 5

An error: the tracks must hold true and false.

<!-- example: scribble/reference/registry/lxor_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"x", Slot(pluss::make_series({1.0, 0.0}))},
  });
  try {
    std::cout << data.lxor(data) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "lxor: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
lxor: Registry::lxor(Registry): operation requires a Bool Series payload
```
<!-- /example -->

### Example 6

An error: a registry declared without a value cannot be used.

<!-- example: scribble/reference/registry/lxor_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;

int main() {
  const Registry data;
  try {
    std::cout << data.lxor(data) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "lxor: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
lxor: Registry::lxor: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`lor`](lor.md): the other logic methods

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="lt.html">
    <span class="label">Previous</span>
    <span class="title">lt</span>
  </a>
  <a class="next-link" href="map.html">
    <span class="label">Next</span>
    <span class="title">map</span>
  </a>
</div>
