<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: f0fdaaab993c -->

# Registry::rename_

[Back to Registry API Reference](../../registry_api_reference)

## Signature

```cpp
pluss::scribble::Registry& pluss::scribble::Registry::rename_(std::string_view from, std::string_view to)
```

## What It Does

Gives a track a new name in place, like `rename` but changing this registry and returning it.

## Parameters

| Parameter | Meaning |
|---|---|
| `from, to` | The old name and the new one. |

## Returns

A reference to this registry.

## Errors

Raises `pluss::Error` when the registry was declared without a value.

## Practical Examples

### Example 1

Rename in place; the registry itself changes.

<!-- example: scribble/reference/registry/rename__1.cpp -->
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
  data.rename_("score", "points");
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
points | Series | 4      | [3, 1, 4, 2]
visits | Series | 4      | [10, 20, 30, 40]
========================================================================================================================
```
<!-- /example -->

### Example 2

The call returns the registry, so it chains.

<!-- example: scribble/reference/registry/rename__2.cpp -->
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
  data.rename_("score", "points").rename_("visits", "views");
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
points | Series | 4      | [3, 1, 4, 2]
views  | Series | 4      | [10, 20, 30, 40]
========================================================================================================================
```
<!-- /example -->

### Example 3

An error: the old name must exist.

<!-- example: scribble/reference/registry/rename__3.cpp -->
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
  try {
    data.rename_("height", "tall");
  } catch (const pluss::Error& e) {
    std::cout << "rename_: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
rename_: Registry::rename: unknown track 'height'
```
<!-- /example -->

### Example 4

An error: a registry declared without a value cannot be used.

<!-- example: scribble/reference/registry/rename__4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;

int main() {
  Registry data;
  try {
    data.rename_("a", "b");
  } catch (const pluss::Error& e) {
    std::cout << "rename_: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
rename_: Registry: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`rename`](rename.md): a new registry instead

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="rename.html">
    <span class="label">Previous</span>
    <span class="title">rename</span>
  </a>
  <a class="next-link" href="reorder.html">
    <span class="label">Next</span>
    <span class="title">reorder</span>
  </a>
</div>
