<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 74a49a69c0ce -->

# Registry::tail

[Back to Registry API Reference](../../registry_api_reference)

## Signature

```cpp
pluss::scribble::Registry pluss::scribble::Registry::tail(std::int64_t n = 5) const
```

## What It Does

Keeps the last states of every track.

## Parameters

| Parameter | Meaning |
|---|---|
| `n` | How many states to keep from the back; default 5. Zero keeps none. |

## Returns

A new `Registry`. The original is unchanged.

## Errors

Raises `pluss::Error` when the registry was declared without a value.

## Practical Examples

### Example 1

The default is five states; a short registry is returned whole.

<!-- example: scribble/reference/registry/tail_1.cpp -->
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
  std::cout << data.tail() << "\n";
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
score  | Series | 4      | [3, 1, 4, 2]
visits | Series | 4      | [10, 20, 30, 40]
========================================================================================================================
```
<!-- /example -->

### Example 2

The last two states.

<!-- example: scribble/reference/registry/tail_2.cpp -->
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
  std::cout << data.tail(2) << "\n";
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
score  | Series | 2      | [4, 2]
visits | Series | 2      | [30, 40]
========================================================================================================================
```
<!-- /example -->

### Example 3

Asking for more than there are gives them all.

<!-- example: scribble/reference/registry/tail_3.cpp -->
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
  std::cout << data.tail(10) << "\n";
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
score  | Series | 4      | [3, 1, 4, 2]
visits | Series | 4      | [10, 20, 30, 40]
========================================================================================================================
```
<!-- /example -->

### Example 4

Zero states gives empty tracks.

<!-- example: scribble/reference/registry/tail_4.cpp -->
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
  std::cout << data.tail(0) << "\n";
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

Tracks of different lengths each give what they have within the window.

<!-- example: scribble/reference/registry/tail_5.cpp -->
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
  std::cout << data.tail(3) << "\n";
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
score  | Series | 3      | [1, 4, 2]
visits | Series | 1      | [20]
========================================================================================================================
```
<!-- /example -->

### Example 6

An error: a registry declared without a value cannot be used.

<!-- example: scribble/reference/registry/tail_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;

int main() {
  const Registry data;
  try {
    std::cout << data.tail() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "tail: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
tail: Registry::tail: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`head`](head.md): the other end
- [`slice`](slice.md): a range
- [`take`](take.md): chosen positions

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="tabelize.html">
    <span class="label">Previous</span>
    <span class="title">tabelize</span>
  </a>
  <a class="next-link" href="take.html">
    <span class="label">Next</span>
    <span class="title">take</span>
  </a>
</div>
