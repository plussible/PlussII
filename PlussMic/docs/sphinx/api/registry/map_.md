<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 966880a19458 -->

# Registry::map_

[Back to Registry API Reference](../../registry_api_reference)

## Signature

```cpp
pluss::scribble::Registry& pluss::scribble::Registry::map_(const std::function<pluss::scribble::Slot(const pluss::scribble::Slot&)>& fn)
```

## What It Does

Applies a function to every track in place, like `map` but changing this registry and returning it.

## Parameters

| Parameter | Meaning |
|---|---|
| `fn` | A function from a `Slot` to a `Slot`, called once for each track. |

## Returns

A reference to this registry.

## Errors

Raises `pluss::Error` when the registry was declared without a value.

## Practical Examples

### Example 1

Change the registry in place.

<!-- example: scribble/reference/registry/map__1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  auto data = Registry({
      {"score", Slot(pluss::make_series({3.0, 1.0, 4.0, 1.0}))},
      {"visits", Slot(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  data.map_([](const Slot& s) { return s.mul(2.0); });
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
score  | Series | 4      | [6, 2, 8, 2]
visits | Series | 4      | [20, 40, 60, 80]
========================================================================================================================
```
<!-- /example -->

### Example 2

The call returns the registry, so it chains.

<!-- example: scribble/reference/registry/map__2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  auto data = Registry({
      {"score", Slot(pluss::make_series({3.0, 1.0, 4.0, 1.0}))},
      {"visits", Slot(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  data.map_([](const Slot& s) { return s.add(1.0); }).map_([](const Slot& s) { return s.mul(2.0); });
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
score  | Series | 4      | [8, 4, 10, 4]
visits | Series | 4      | [22, 42, 62, 82]
========================================================================================================================
```
<!-- /example -->

### Example 3

An error: a registry declared without a value cannot be used.

<!-- example: scribble/reference/registry/map__3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  Registry data;
  try {
    data.map_([](const Slot& s) { return s; });
  } catch (const pluss::Error& e) {
    std::cout << "map_: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
map_: Registry: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`map`](map.md): a new registry instead

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="map.html">
    <span class="label">Previous</span>
    <span class="title">map</span>
  </a>
  <a class="next-link" href="mask.html">
    <span class="label">Next</span>
    <span class="title">mask</span>
  </a>
</div>
