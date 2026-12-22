<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 43df1abdb374 -->

# Registry::slice

[Back to Registry API Reference](../../registry_api_reference)

## Signature

```cpp
pluss::scribble::Registry pluss::scribble::Registry::slice(std::int64_t start, std::int64_t stop) const
```

## What It Does

Keeps the states from `start` up to but not including `stop`, in every track.

## Parameters

| Parameter | Meaning |
|---|---|
| `start` | The first position kept, counted from 0. |
| `stop` | The position after the last one kept. |

## Returns

A new `Registry`. The original is unchanged.

## Errors

Raises `pluss::Error` when the registry was declared without a value.

## Practical Examples

### Example 1

Entries 1 up to but not including 3.

<!-- example: scribble/reference/registry/slice_1.cpp -->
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
  std::cout << data.slice(1, 3) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  fields=2
states=2
------------------------------------------------------------------------------------------------------------------------
field  | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
score  | Series | 2      | [1, 4]
visits | Series | 2      | [20, 30]
========================================================================================================================
```
<!-- /example -->

### Example 2

From the start.

<!-- example: scribble/reference/registry/slice_2.cpp -->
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
  std::cout << data.slice(0, 2) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  fields=2
states=2
------------------------------------------------------------------------------------------------------------------------
field  | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
score  | Series | 2      | [3, 1]
visits | Series | 2      | [10, 20]
========================================================================================================================
```
<!-- /example -->

### Example 3

A stop past the end is cut to the end.

<!-- example: scribble/reference/registry/slice_3.cpp -->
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
  std::cout << data.slice(2, 10) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  fields=2
states=2
------------------------------------------------------------------------------------------------------------------------
field  | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
score  | Series | 2      | [4, 2]
visits | Series | 2      | [30, 40]
========================================================================================================================
```
<!-- /example -->

### Example 4

An empty range gives empty tracks.

<!-- example: scribble/reference/registry/slice_4.cpp -->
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
  std::cout << data.slice(2, 2) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  fields=2
states=0
------------------------------------------------------------------------------------------------------------------------
field  | ptype | states | preview
------------------------------------------------------------------------------------------------------------------------
score  | Empty | 0      | []
visits | Empty | 0      | []
========================================================================================================================
```
<!-- /example -->

### Example 5

Tracks of different lengths each give what they have.

<!-- example: scribble/reference/registry/slice_5.cpp -->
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
  std::cout << data.slice(1, 3) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  fields=2
states=1 to 2
------------------------------------------------------------------------------------------------------------------------
field  | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
score  | Series | 2      | [1, 4]
visits | Series | 1      | [20]
========================================================================================================================
```
<!-- /example -->

### Example 6

An error: a registry declared without a value cannot be used.

<!-- example: scribble/reference/registry/slice_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;

int main() {
  const Registry data;
  try {
    std::cout << data.slice(0, 1) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "slice: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
slice: Registry::slice: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`head`](head.md): the first states
- [`tail`](tail.md): the last
- [`take`](take.md): chosen positions

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="skew.html">
    <span class="label">Previous</span>
    <span class="title">skew</span>
  </a>
  <a class="next-link" href="sort.html">
    <span class="label">Next</span>
    <span class="title">sort</span>
  </a>
</div>
