<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 440625158356 -->

# Registry::where

[Back to Registry API Reference](../../registry_api_reference)

## Signature

```cpp
pluss::scribble::Registry pluss::scribble::Registry::where(const pluss::scribble::Slot& condition) const
pluss::scribble::Registry pluss::scribble::Registry::where(const pluss::Series& condition) const
```

## What It Does

Keeps the states where the condition is true, from every track at once. Same result as `filter`.

## Parameters

| Parameter | Meaning |
|---|---|
| `condition` | A Bool `Series` with one flag per state. |

## Returns

A new `Registry`. The original is unchanged.

## Errors

Raises `pluss::Error` when the registry was declared without a value.

## Practical Examples

### Example 1

Entries where the flag is true.

<!-- example: scribble/reference/registry/where_1.cpp -->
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
  const auto flags = pluss::make_series({true, false, true, false});
  std::cout << data.where(flags) << "\n";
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
score  | Series | 2      | [3, 4]
visits | Series | 2      | [10, 30]
========================================================================================================================
```
<!-- /example -->

### Example 2

A condition built from the data itself.

<!-- example: scribble/reference/registry/where_2.cpp -->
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
  const auto flags = data.tracks("score").gt(1.5);
  std::cout << data.where(flags) << "\n";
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
score  | Series | 3      | [3, 4, 2]
visits | Series | 3      | [10, 30, 40]
========================================================================================================================
```
<!-- /example -->

### Example 3

All false gives empty tracks.

<!-- example: scribble/reference/registry/where_3.cpp -->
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
  const auto flags = pluss::make_series({false, false, false, false});
  std::cout << data.where(flags) << "\n";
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

### Example 4

An error: the condition must have as many states as the registry.

<!-- example: scribble/reference/registry/where_4.cpp -->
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
  const auto flags = pluss::make_series({true, false});
  try {
    std::cout << data.where(flags) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "where: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
where: Registry::filter: the condition needs one flag per state
```
<!-- /example -->

### Example 5

An error: a registry declared without a value cannot be used.

<!-- example: scribble/reference/registry/where_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;

int main() {
  const Registry data;
  try {
    const auto flags = pluss::make_series({true});
    std::cout << data.where(flags) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "where: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
where: Registry::filter: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`filter`](filter.md): the same
- [`mask`](mask.md): keep the shape, blank the rest

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="view.html">
    <span class="label">Previous</span>
    <span class="title">view</span>
  </a>
  <a class="next-link" href="zoom.html">
    <span class="label">Next</span>
    <span class="title">zoom</span>
  </a>
</div>
