<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: a231e0541418 -->

# Registry::isabsent

[Back to Registry API Reference](../../registry_api_reference)

## Signature

```cpp
pluss::scribble::Registry pluss::scribble::Registry::isabsent() const
pluss::scribble::Registry pluss::scribble::Registry::isabsent(const pluss::kindle::TabelizePolicy& policy) const
```

## What It Does

Marks the states a shorter track does not have. A missing value inside a track is not absent.

## Parameters

| Parameter | Meaning |
|---|---|
| `policy` | How the tracks line up; default `Outer` pads to the longest. |

## Returns

A new `Registry` of true and false.

## Errors

Raises `pluss::Error` when the registry was declared without a value.

## Practical Examples

### Example 1

Entries a shorter track does not have are true.

<!-- example: scribble/reference/registry/isabsent_1.cpp -->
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
  std::cout << data.isabsent() << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=2
states=4
------------------------------------------------------------------------------------------------------------------------
track  | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
score  | Series | 4      | [false, false, false, false]
visits | Series | 4      | [false, false, true, true]
========================================================================================================================
```
<!-- /example -->

### Example 2

Equal lengths: nothing is absent.

<!-- example: scribble/reference/registry/isabsent_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"a", Slot(pluss::make_series({1.0, 2.0}))},
      {"b", Slot(pluss::make_series({3.0, 4.0}))},
  });
  std::cout << data.isabsent() << "\n";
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
a     | Series | 2      | [false, false]
b     | Series | 2      | [false, false]
========================================================================================================================
```
<!-- /example -->

### Example 3

A missing value is not absent.

<!-- example: scribble/reference/registry/isabsent_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"score", Slot(pluss::make_series({3.0, 1.0, 4.0, 2.0}), pluss::make_series({true, false, true, true}))},
      {"visits", Slot(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  std::cout << data.isabsent() << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=2
states=4
------------------------------------------------------------------------------------------------------------------------
track  | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
score  | Series | 4      | [false, false, false, false]
visits | Series | 4      | [false, false, false, false]
========================================================================================================================
```
<!-- /example -->

### Example 4

`Inner` keeps only the states every track has.

<!-- example: scribble/reference/registry/isabsent_4.cpp -->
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
  pluss::kindle::TabelizePolicy policy;
  policy.align = pluss::kindle::Align::Inner;
  std::cout << data.isabsent(policy) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=2
states=2
------------------------------------------------------------------------------------------------------------------------
track  | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
score  | Series | 2      | [false, false]
visits | Series | 2      | [false, false]
========================================================================================================================
```
<!-- /example -->

### Example 5

An error: a registry declared without a value cannot be used.

<!-- example: scribble/reference/registry/isabsent_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;

int main() {
  const Registry data;
  try {
    std::cout << data.isabsent() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "isabsent: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
isabsent: Registry::isabsent: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`isnull`](isnull.md): missing values
- [`fillabsent`](fillabsent.md): fill the absent states

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="invalid.html">
    <span class="label">Previous</span>
    <span class="title">invalid</span>
  </a>
  <a class="next-link" href="isinf.html">
    <span class="label">Next</span>
    <span class="title">isinf</span>
  </a>
</div>
