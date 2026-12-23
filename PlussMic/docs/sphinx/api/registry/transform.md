<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: bd70554a0b0a -->

# Registry::transform

[Back to Registry API Reference](../../registry_api_reference)

## Signature

```cpp
pluss::scribble::Registry pluss::scribble::Registry::transform(const std::function<pluss::scribble::Slot(const pluss::scribble::Slot&)>& fn) const
```

## What It Does

Applies a function to every track and gives a new registry of the results; the same as `map`.

## Parameters

| Parameter | Meaning |
|---|---|
| `fn` | A function from a `Slot` to a `Slot`, called once for each track. |

## Returns

A new `Registry` with the same tracks. The original is unchanged.

## Errors

Raises `pluss::Error` when the registry was declared without a value.

## Practical Examples

### Example 1

Double every track.

<!-- example: scribble/reference/registry/transform_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"score", Slot(pluss::make_series({3.0, 1.0, 4.0, 1.0}))},
      {"visits", Slot(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  std::cout << data.transform([](const Slot& s) { return s.mul(2.0); }) << "\n";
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
score  | Series | 4      | [6, 2, 8, 2]
visits | Series | 4      | [20, 40, 60, 80]
========================================================================================================================
```
<!-- /example -->

### Example 2

The function sees one whole track at a time, so it can use running values.

<!-- example: scribble/reference/registry/transform_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"score", Slot(pluss::make_series({3.0, 1.0, 4.0, 1.0}))},
      {"visits", Slot(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  std::cout << data.transform([](const Slot& s) { return s.cumsum(); }) << "\n";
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
score  | Series | 4      | [3, 4, 8, 9]
visits | Series | 4      | [10, 30, 60, 100]
========================================================================================================================
```
<!-- /example -->

### Example 3

An error: the results must keep the length of the track.

<!-- example: scribble/reference/registry/transform_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"score", Slot(pluss::make_series({3.0, 1.0, 4.0, 1.0}))},
      {"visits", Slot(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  try {
    std::cout << data.transform([](const Slot& s) { return s.head(2); }) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "transform: " << e.message() << "\n";
  }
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
score  | Series | 2      | [3, 1]
visits | Series | 2      | [10, 20]
========================================================================================================================
```
<!-- /example -->

### Example 4

An error: a registry declared without a value cannot be used.

<!-- example: scribble/reference/registry/transform_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const Registry data;
  try {
    std::cout << data.transform([](const Slot& s) { return s; }) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "transform: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
transform: Registry: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`map`](map.md): the same
- [`assign`](assign.md): add one computed track

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="tracks.html">
    <span class="label">Previous</span>
    <span class="title">tracks</span>
  </a>
  <a class="next-link" href="transpose.html">
    <span class="label">Next</span>
    <span class="title">transpose</span>
  </a>
</div>
