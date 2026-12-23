<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 0216f0ad2827 -->

# Registry::observe

[Back to Registry API Reference](../../registry_api_reference)

## Signature

```cpp
pluss::scribble::Registry pluss::scribble::Registry::observe(std::int64_t row) const
```

## What It Does

Shows one state of every track as a small registry with a `dtype` and a `value` track.

## Parameters

| Parameter | Meaning |
|---|---|
| `state` | The state position, counted from 0; negative counts from the end. |

## Returns

A new `Registry` with one state for every track.

## Errors

Raises `pluss::Error` when the registry was declared without a value.

## Practical Examples

### Example 1

The state at a position, as one value per track.

<!-- example: scribble/reference/registry/observe_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"v", Slot(pluss::make_series({1.0, 5.0, 9.0, 12.0}))},
      {"w", Slot(pluss::make_series({2.0, 4.0, 6.0, 8.0}))},
  });
  std::cout << data.observe(1) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=2
states=2
------------------------------------------------------------------------------------------------------------------------
track | ptype | states | preview
------------------------------------------------------------------------------------------------------------------------
dtype | Note  | 2      | [Series<float64>, Series<float64>]
value | Note  | 2      | [5, 4]
========================================================================================================================
```
<!-- /example -->

### Example 2

A negative position counts from the end.

<!-- example: scribble/reference/registry/observe_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"v", Slot(pluss::make_series({1.0, 5.0, 9.0, 12.0}))},
      {"w", Slot(pluss::make_series({2.0, 4.0, 6.0, 8.0}))},
  });
  std::cout << data.observe(-1) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=2
states=2
------------------------------------------------------------------------------------------------------------------------
track | ptype | states | preview
------------------------------------------------------------------------------------------------------------------------
dtype | Note  | 2      | [Series<float64>, Series<float64>]
value | Note  | 2      | [12, 8]
========================================================================================================================
```
<!-- /example -->

### Example 3

On tracks of different types the values are shown as text.

<!-- example: scribble/reference/registry/observe_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({{"t", Slot(pluss::make_note({"a", "b"}))},
      {"v", Slot(pluss::make_series({1.0, 2.0}))},
  });
  std::cout << data.observe(0) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=2
states=2
------------------------------------------------------------------------------------------------------------------------
track | ptype | states | preview
------------------------------------------------------------------------------------------------------------------------
dtype | Note  | 2      | [Note<utf8>, Series<float64>]
value | Note  | 2      | [a, 1]
========================================================================================================================
```
<!-- /example -->

### Example 4

An error: the position must be inside the registry.

<!-- example: scribble/reference/registry/observe_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"v", Slot(pluss::make_series({1.0, 5.0, 9.0, 12.0}))},
      {"w", Slot(pluss::make_series({2.0, 4.0, 6.0, 8.0}))},
  });
  try {
    std::cout << data.observe(9) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "observe: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
observe: Registry::observe: state 9 is outside 0..3 (a negative state counts from the end)
```
<!-- /example -->

### Example 5

An error: a registry declared without a value cannot be used.

<!-- example: scribble/reference/registry/observe_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;

int main() {
  Registry none;
  try {
    std::cout << none.observe(0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "observe: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
observe: Registry::observe describes a state across tracks of one kind each; this registry has a track of mixed kinds (select the other tracks)
```
<!-- /example -->

## See Also

- [`zoom`](zoom.md): show a range of states
- [`take`](take.md): keep states by position

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="nt.html">
    <span class="label">Previous</span>
    <span class="title">nt</span>
  </a>
  <a class="next-link" href="payloads.html">
    <span class="label">Next</span>
    <span class="title">payloads</span>
  </a>
</div>
