<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: f4cb0f5ae6b1 -->

# Registry::set

[Back to Registry API Reference](../../registry_api_reference)

## Signature

```cpp
pluss::scribble::LetSlot pluss::scribble::Registry::set(std::string_view key)
pluss::scribble::LetSlots pluss::scribble::Registry::set(pluss::msharp::RangeView::Of<std::string_view> keys)
pluss::scribble::LetSlots pluss::scribble::Registry::set(std::initializer_list<std::string_view> keys)
```

## What It Does

Stores streams under tracks in place, with assignment: `registry.set("x") = stream`. An existing track is replaced and a new one is added at the end. Use `assign` for the form that gives a new registry.

## Parameters

| Parameter | Meaning |
|---|---|
| `key` | The track to write. |
| `keys` | Several tracks, assigned from a list of slots in the same order. |

## Returns

An assignment target; assign a `Slot`, a one-track `Registry`, or for several tracks a list of streams.

## Errors

Raises `pluss::Error` when the registry was declared without a value.

## Practical Examples

### Example 1

Store a slot under a new track; the registry changes in place.

<!-- example: scribble/reference/registry/set_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  auto data = Registry({
      {"score", Slot(pluss::make_series({3.0, 1.0, 4.0, 2.0}))},
      {"visits", Slot(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  data.set("double") = data.tracks("score").mul(2.0);
  std::cout << data << "\n";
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
score  | Series | 4      | [3, 1, 4, 2]
visits | Series | 4      | [10, 20, 30, 40]
double | Series | 4      | [6, 2, 8, 4]
========================================================================================================================
```
<!-- /example -->

### Example 2

An existing track is replaced.

<!-- example: scribble/reference/registry/set_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  auto data = Registry({
      {"score", Slot(pluss::make_series({3.0, 1.0, 4.0, 2.0}))},
      {"visits", Slot(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  data.set("score") = Slot(pluss::make_series({0.0, 0.0, 0.0, 0.0}));
  std::cout << data << "\n";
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
score  | Series | 4      | [0, 0, 0, 0]
visits | Series | 4      | [10, 20, 30, 40]
========================================================================================================================
```
<!-- /example -->

### Example 3

Tracks keep their own lengths; nothing is padded.

<!-- example: scribble/reference/registry/set_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  auto data = Registry({
      {"score", Slot(pluss::make_series({3.0, 1.0, 4.0, 2.0}))},
      {"visits", Slot(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  data.set("short") = Slot(pluss::make_series({1.0, 2.0}));
  std::cout << data << "\n";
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
score  | Series | 4      | [3, 1, 4, 2]
visits | Series | 4      | [10, 20, 30, 40]
short  | Series | 2      | [1, 2]
========================================================================================================================
```
<!-- /example -->

### Example 4

Several tracks at once from a list of streams.

<!-- example: scribble/reference/registry/set_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  auto data = Registry({
      {"score", Slot(pluss::make_series({3.0, 1.0, 4.0, 2.0}))},
      {"visits", Slot(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  data.set({"a", "b"}) = {Slot(pluss::make_series({1.0, 2.0})), Slot(pluss::make_series({3.0, 4.0}))};
  std::cout << data << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=4
states=2 to 4
------------------------------------------------------------------------------------------------------------------------
track  | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
score  | Series | 4      | [3, 1, 4, 2]
visits | Series | 4      | [10, 20, 30, 40]
a      | Series | 2      | [1, 2]
b      | Series | 2      | [3, 4]
========================================================================================================================
```
<!-- /example -->

### Example 5

A registry with one track can be stored the same way.

<!-- example: scribble/reference/registry/set_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  auto data = Registry({
      {"score", Slot(pluss::make_series({3.0, 1.0, 4.0, 2.0}))},
      {"visits", Slot(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  data.set("score") = data.tracks({"visits"});
  std::cout << data << "\n";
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

### Example 6

An error: a registry declared without a value cannot be used.

<!-- example: scribble/reference/registry/set_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  Registry data;
  try {
    data.set("x") = Slot(pluss::make_series({1.0}));
  } catch (const pluss::Error& e) {
    std::cout << "set: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
set: Registry: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`assign`](assign.md): the same on a copy
- [`put`](put.md): write where a mask is true

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="select.html">
    <span class="label">Previous</span>
    <span class="title">select</span>
  </a>
  <a class="next-link" href="shape.html">
    <span class="label">Next</span>
    <span class="title">shape</span>
  </a>
</div>
