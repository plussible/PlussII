<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 166e75c9d37d -->

# Registry::zoom

[Back to Registry API Reference](../../registry_api_reference)

## Signature

```cpp
pluss::scribble::Registry pluss::scribble::Registry::zoom(std::int64_t state_start, std::int64_t state_stop, std::int64_t field_start, std::int64_t field_stop) const
```

## What It Does

Cuts a block: some states of some tracks, the tracks chosen by position.

## Parameters

| Parameter | Meaning |
|---|---|
| `state_start, state_stop` | The states kept: from `state_start` up to but not including `state_stop`. |
| `field_start, field_stop` | The tracks kept, by position, in the same way. |

## Returns

A new `Registry`. The original is unchanged.

## Errors

Raises `pluss::Error` when the registry was declared without a value.

## Practical Examples

### Example 1

A block of states and tracks: states 1 up to 3, tracks 0 up to 1.

<!-- example: scribble/reference/registry/zoom_1.cpp -->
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
  std::cout << data.zoom(1, 3, 0, 1) << "\n";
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
score | Series | 2      | [1, 4]
========================================================================================================================
```
<!-- /example -->

### Example 2

Every track, some states.

<!-- example: scribble/reference/registry/zoom_2.cpp -->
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
  std::cout << data.zoom(0, 2, 0, 2) << "\n";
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

### Example 3

A stop past the end is cut to the end.

<!-- example: scribble/reference/registry/zoom_3.cpp -->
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
  std::cout << data.zoom(2, 10, 1, 5) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=1
states=2
------------------------------------------------------------------------------------------------------------------------
track  | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
visits | Series | 2      | [30, 40]
========================================================================================================================
```
<!-- /example -->

### Example 4

An empty range gives an empty registry.

<!-- example: scribble/reference/registry/zoom_4.cpp -->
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
  std::cout << data.zoom(2, 2, 0, 2) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=2
states=0
------------------------------------------------------------------------------------------------------------------------
track  | ptype | states | preview
------------------------------------------------------------------------------------------------------------------------
score  | Empty | 0      | []
visits | Empty | 0      | []
========================================================================================================================
```
<!-- /example -->

### Example 5

An error: a registry declared without a value cannot be used.

<!-- example: scribble/reference/registry/zoom_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;

int main() {
  const Registry data;
  try {
    std::cout << data.zoom(0, 1, 0, 1) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "zoom: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
zoom: Registry::zoom: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`slice`](slice.md): states of every track

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="where.html">
    <span class="label">Previous</span>
    <span class="title">where</span>
  </a>
</div>
