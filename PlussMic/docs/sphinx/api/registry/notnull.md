<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 6171a0f82b25 -->

# Registry::notnull

[Back to Registry API Reference](../../registry_api_reference)

## Signature

```cpp
pluss::scribble::Registry pluss::scribble::Registry::notnull() const
pluss::scribble::Registry pluss::scribble::Registry::notnull(const pluss::kindle::TabelizePolicy& policy) const
```

## What It Does

Gives true where a value is present and false where it is missing, for every track.

## Parameters

| Parameter | Meaning |
|---|---|
| `policy` | A `TabelizePolicy`: how tracks of different lengths line up before the test (`align`, `align_by`, `fill`, `fill_scalar`, `fills`); without it the tracks are tested as they are. |

## Returns

A new `Registry` of true and false with the same tracks.

## Errors

Raises `pluss::Error` when the registry was declared without a value.

## Practical Examples

### Example 1

True where a value is present.

<!-- example: scribble/reference/registry/notnull_1.cpp -->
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
  std::cout << data.notnull() << "\n";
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
score  | Series | 4      | [true, false, true, true]
visits | Series | 4      | [true, true, true, true]
========================================================================================================================
```
<!-- /example -->

### Example 2

A policy lines up ragged tracks first; padding is absent, so it is neither missing nor present, and gives false.

<!-- example: scribble/reference/registry/notnull_2.cpp -->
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
  policy.align = pluss::kindle::Align::Outer;
  std::cout << data.notnull(policy) << "\n";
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
score  | Series | 4      | [true, true, true, true]
visits | Series | 4      | [true, true, false, false]
========================================================================================================================
```
<!-- /example -->

### Example 3

An error: a registry declared without a value cannot be used.

<!-- example: scribble/reference/registry/notnull_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;

int main() {
  const Registry data;
  try {
    std::cout << data.notnull() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "notnull: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
notnull: Registry: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`isnull`](isnull.md): the opposite

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="notnan.html">
    <span class="label">Previous</span>
    <span class="title">notnan</span>
  </a>
  <a class="next-link" href="nstate.html">
    <span class="label">Next</span>
    <span class="title">nstate</span>
  </a>
</div>
