<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: edb6db98b8d8 -->

# Registry::assign

[Back to Registry API Reference](../../registry_api_reference)

## Signature

```cpp
pluss::scribble::Registry pluss::scribble::Registry::assign(std::string_view key, const pluss::scribble::Slot& value) const
pluss::scribble::Registry pluss::scribble::Registry::assign(std::string_view key, const std::function<pluss::scribble::Slot(const pluss::scribble::Registry&)>& expr) const
pluss::scribble::Registry pluss::scribble::Registry::assign(pluss::msharp::RangeView::Of<std::pair<std::string, pluss::scribble::Slot>> assignments) const
```

## What It Does

Gives a registry with tracks added or replaced. The original is unchanged; for in-place writing use `set`.

## Parameters

| Parameter | Meaning |
|---|---|
| `field` | The track to add or replace. |
| `value` | The slot to store under it. |
| `expr` | A function from the registry to the slot, so the new track can be computed from the others. |
| `assignments` | Several tracks at once: name and slot pairs. |

## Returns

A new `Registry`. The original is unchanged.

## Errors

Raises `pluss::Error` when the registry was declared without a value.

## Practical Examples

### Example 1

Add a track from a slot.

<!-- example: scribble/reference/registry/assign_1.cpp -->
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
  std::cout << data.assign("double", data.tracks("score").mul(2.0)) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=3
states=4
------------------------------------------------------------------------------------------------------------------------
track  | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
score  | Series | 4      | [3, 1, 4, 1]
visits | Series | 4      | [10, 20, 30, 40]
double | Series | 4      | [6, 2, 8, 2]
========================================================================================================================
```
<!-- /example -->

### Example 2

Add a track computed from the whole registry.

<!-- example: scribble/reference/registry/assign_2.cpp -->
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
  std::cout << data.assign("both", [](const Registry& c) { return c.tracks("score").add(c.tracks("visits")); }) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=3
states=4
------------------------------------------------------------------------------------------------------------------------
track  | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
score  | Series | 4      | [3, 1, 4, 1]
visits | Series | 4      | [10, 20, 30, 40]
both   | Series | 4      | [13, 21, 34, 41]
========================================================================================================================
```
<!-- /example -->

### Example 3

Several tracks at once.

<!-- example: scribble/reference/registry/assign_3.cpp -->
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
  std::cout << data.assign({{"a", data.tracks("score")}, {"b", data.tracks("visits")}}) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=4
states=4
------------------------------------------------------------------------------------------------------------------------
track  | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
score  | Series | 4      | [3, 1, 4, 1]
visits | Series | 4      | [10, 20, 30, 40]
a      | Series | 4      | [3, 1, 4, 1]
b      | Series | 4      | [10, 20, 30, 40]
========================================================================================================================
```
<!-- /example -->

### Example 4

An existing track is replaced, where it is.

<!-- example: scribble/reference/registry/assign_4.cpp -->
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
  std::cout << data.assign("score", data.tracks("visits")) << "\n";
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
score  | Series | 4      | [10, 20, 30, 40]
visits | Series | 4      | [10, 20, 30, 40]
========================================================================================================================
```
<!-- /example -->

### Example 5

Tracks keep their own lengths; nothing is padded.

<!-- example: scribble/reference/registry/assign_5.cpp -->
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
  std::cout << data.assign("short", Slot(pluss::make_series({1.0, 2.0}))) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=3
states=2 to 4
------------------------------------------------------------------------------------------------------------------------
track  | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
score  | Series | 4      | [3, 1, 4, 1]
visits | Series | 4      | [10, 20, 30, 40]
short  | Series | 2      | [1, 2]
========================================================================================================================
```
<!-- /example -->

### Example 6

An error: a registry declared without a value cannot be used.

<!-- example: scribble/reference/registry/assign_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const Registry data;
  try {
    std::cout << data.assign("x", Slot(pluss::make_series({1.0}))) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "assign: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
assign: Registry: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`set`](set.md): write in place
- [`insert`](insert.md): add at a position
- [`place`](place.md): add next to a track

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="arrange.html">
    <span class="label">Previous</span>
    <span class="title">arrange</span>
  </a>
  <a class="next-link" href="astype.html">
    <span class="label">Next</span>
    <span class="title">astype</span>
  </a>
</div>
