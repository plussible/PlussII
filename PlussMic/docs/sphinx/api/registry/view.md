<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: c71d4fd66854 -->

# Registry::view

[Back to Registry API Reference](../../registry_api_reference)

## Signature

```cpp
pluss::scribble::Registry pluss::scribble::Registry::view(std::int64_t start, std::int64_t stop) const
```

## What It Does

Selects the states from `start` up to but not including `stop`. A range that runs past the end stops at the end, and one that ends before it starts is empty. Use `slice` for an independent copy.

## Parameters

| Parameter | Meaning |
|---|---|
| `start` | The first state to keep. |
| `stop` | One past the last state to keep. |

## Returns

A new `Registry`. The original is unchanged.

## Errors

Raises `pluss::Error` only when the registry was declared without a value. A range that is empty, or that runs past the end, is not an error.

## Practical Examples

### Example 1

The first states of every track, a quick look at all of them.

<!-- example: scribble/reference/registry/view_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"score", Slot(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}))},
      {"visits", Slot(pluss::make_series({10.0, 20.0, 30.0, 40.0, 50.0}))},
  });
  std::cout << data.view(1, 3) << "\n";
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
score  | Series | 2      | [1, 4]
visits | Series | 2      | [20, 30]
========================================================================================================================
```
<!-- /example -->

### Example 2

From the start.

<!-- example: scribble/reference/registry/view_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"score", Slot(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}))},
      {"visits", Slot(pluss::make_series({10.0, 20.0, 30.0, 40.0, 50.0}))},
  });
  std::cout << data.view(0, 2) << "\n";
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

A range that runs past the end stops at the end.

<!-- example: scribble/reference/registry/view_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"score", Slot(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}))},
      {"visits", Slot(pluss::make_series({10.0, 20.0, 30.0, 40.0, 50.0}))},
  });
  std::cout << data.view(3, 99) << "\n";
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
score  | Series | 2      | [1, 5]
visits | Series | 2      | [40, 50]
========================================================================================================================
```
<!-- /example -->

### Example 4

A ragged registry: each track gives what it has in the range.

<!-- example: scribble/reference/registry/view_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"score", Slot(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}))},
      {"visits", Slot(pluss::make_series({10.0, 20.0, 30.0}))},
  });
  std::cout << data.view(2, 5) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=2
states=1 to 3
------------------------------------------------------------------------------------------------------------------------
track  | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
score  | Series | 3      | [4, 1, 5]
visits | Series | 1      | [30]
========================================================================================================================
```
<!-- /example -->

### Example 5

A range that ends before it starts is empty, not an error.

<!-- example: scribble/reference/registry/view_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"score", Slot(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}))},
      {"visits", Slot(pluss::make_series({10.0, 20.0, 30.0, 40.0, 50.0}))},
  });
  std::cout << data.view(3, 1) << "\n";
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

### Example 6

An error: a registry declared without a value cannot be used.

<!-- example: scribble/reference/registry/view_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;

int main() {
  const Registry data;
  try {
    std::cout << data.view(0, 2) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "view: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
view: Registry::view: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`slice`](slice.md): an independent copy
- [`head`](head.md): the first states

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="var.html">
    <span class="label">Previous</span>
    <span class="title">var</span>
  </a>
  <a class="next-link" href="where.html">
    <span class="label">Next</span>
    <span class="title">where</span>
  </a>
</div>
