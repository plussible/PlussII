<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: b722d6b4bcb8 -->

# Axel::registry

[Back to Axel API Reference](../../axel_api_reference)

## Signature

```cpp
pluss::scribble::Registry pluss::scribble::Axel::registry(std::int64_t i) const
```

## What It Does

Returns one registry of the stack by its position (its depth index). A negative index counts from the end, so `-1` is the last registry.

## Parameters

| Parameter | Meaning |
|---|---|
| `i` | The depth index. Negative values count from the end; the valid range is `-depth()` to `depth() - 1`. |

## Returns

A `Registry`: the registry at that depth.

## Errors

Raises `pluss::Error` when the index is outside the stack, and when the axel was declared without a value.

## Practical Examples

### Example 1

The first registry.

<!-- example: scribble/reference/axel/registry_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;
using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Axel({
      Registry({{"score", Slot(pluss::make_series({3.0, 1.0, 4.0}))}, {"visits", Slot(pluss::make_series({10.0, 20.0, 30.0}))}}),
      Registry({{"score", Slot(pluss::make_series({2.0, 7.0, 1.0}))}, {"visits", Slot(pluss::make_series({40.0, 50.0, 60.0}))}}),
  });
  std::cout << data.registry(0) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=2
states=3
------------------------------------------------------------------------------------------------------------------------
track  | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
score  | Series | 3      | [3, 1, 4]
visits | Series | 3      | [10, 20, 30]
========================================================================================================================
```
<!-- /example -->

### Example 2

A negative index counts from the end.

<!-- example: scribble/reference/axel/registry_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;
using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Axel({
      Registry({{"score", Slot(pluss::make_series({3.0, 1.0, 4.0}))}, {"visits", Slot(pluss::make_series({10.0, 20.0, 30.0}))}}),
      Registry({{"score", Slot(pluss::make_series({2.0, 7.0, 1.0}))}, {"visits", Slot(pluss::make_series({40.0, 50.0, 60.0}))}}),
  });
  std::cout << data.registry(-1) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=2
states=3
------------------------------------------------------------------------------------------------------------------------
track  | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
score  | Series | 3      | [2, 7, 1]
visits | Series | 3      | [40, 50, 60]
========================================================================================================================
```
<!-- /example -->

### Example 3

The registry is an ordinary `Registry`, so its own methods apply.

<!-- example: scribble/reference/axel/registry_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;
using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Axel({
      Registry({{"score", Slot(pluss::make_series({3.0, 1.0, 4.0}))}, {"visits", Slot(pluss::make_series({10.0, 20.0, 30.0}))}}),
      Registry({{"score", Slot(pluss::make_series({2.0, 7.0, 1.0}))}, {"visits", Slot(pluss::make_series({40.0, 50.0, 60.0}))}}),
  });
  std::cout << data.registry(1).nfields() << "\n";
  return 0;
}
```

Output

```text
2
```
<!-- /example -->

### Example 4

An error: the index is outside the stack.

<!-- example: scribble/reference/axel/registry_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;
using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Axel({
      Registry({{"score", Slot(pluss::make_series({3.0, 1.0, 4.0}))}, {"visits", Slot(pluss::make_series({10.0, 20.0, 30.0}))}}),
      Registry({{"score", Slot(pluss::make_series({2.0, 7.0, 1.0}))}, {"visits", Slot(pluss::make_series({40.0, 50.0, 60.0}))}}),
  });
  try {
    std::cout << data.registry(5) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "registry: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
registry: Axel::registry: index out of bounds. A position counts from 0 up to the length minus 1; size() gives the length.
```
<!-- /example -->

### Example 5

An error: an axel declared without a value cannot be used.

<!-- example: scribble/reference/axel/registry_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;

int main() {
  const Axel data;
  try {
    std::cout << data.registry(0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "registry: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
registry: Axel: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`dloc`](dloc.md): the same call under the name used with `loc`
- [`loc`](loc.md): read a registry by its label
- [`registries`](registries.md): every registry at once
- [`squeeze`](squeeze.md): the only registry of a depth-1 axel

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="registries.html">
    <span class="label">Previous</span>
    <span class="title">registries</span>
  </a>
  <a class="next-link" href="relabel_depth.html">
    <span class="label">Next</span>
    <span class="title">relabel_depth</span>
  </a>
</div>
