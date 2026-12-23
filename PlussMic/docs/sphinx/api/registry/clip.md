<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: f2d29d4cc89f -->

# Registry::clip

[Back to Registry API Reference](../../registry_api_reference)

## Signature

```cpp
pluss::scribble::Registry pluss::scribble::Registry::clip(double min_value, double max_value) const
pluss::scribble::Registry pluss::scribble::Registry::clip(double min_value, double max_value, const pluss::scribble::Policy::Kinds& kinds) const
```

## What It Does

Limits every number to the range from `min_value` to `max_value`: smaller values become the minimum and larger ones the maximum.

## Parameters

| Parameter | Meaning |
|---|---|
| `min_value` | The lowest value kept. |
| `max_value` | The highest value kept. |

## Returns

A new `Registry`. The original is unchanged.

## Errors

Raises `pluss::Error` when `min_value` is above `max_value`, and when the registry was declared without a value. Tracks that are not numbers are kept as they are.

## Practical Examples

### Example 1

Values outside the range are moved to its edge.

<!-- example: scribble/reference/registry/clip_1.cpp -->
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
  std::cout << data.clip(2.0, 30.0) << "\n";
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
score  | Series | 4      | [3, 2, 4, 2]
visits | Series | 4      | [10, 20, 30, 30]
========================================================================================================================
```
<!-- /example -->

### Example 2

A range wide enough changes nothing.

<!-- example: scribble/reference/registry/clip_2.cpp -->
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
  std::cout << data.clip(0.0, 100.0) << "\n";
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

### Example 3

A missing value stays missing.

<!-- example: scribble/reference/registry/clip_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"x", Slot(pluss::make_series({1.0, 50.0, 9.0}), pluss::make_series({true, false, true}))},
  });
  std::cout << data.clip(2.0, 8.0) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=1
states=3
------------------------------------------------------------------------------------------------------------------------
track | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
x     | Series | 3      | [2, NULL, 8]
========================================================================================================================
```
<!-- /example -->

### Example 4

An error: the lower limit must not be above the upper.

<!-- example: scribble/reference/registry/clip_4.cpp -->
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
  try {
    std::cout << data.clip(5.0, 1.0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "clip: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
clip: Registry::clip: min_value must not be above max_value
```
<!-- /example -->

### Example 5

An error: a registry declared without a value cannot be used.

<!-- example: scribble/reference/registry/clip_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;

int main() {
  const Registry data;
  try {
    std::cout << data.clip(0.0, 1.0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "clip: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
clip: Registry::clip: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`round`](round.md): round to decimals
- [`abs`](abs.md): absolute value

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="clear_cache.html">
    <span class="label">Previous</span>
    <span class="title">clear_cache</span>
  </a>
  <a class="next-link" href="combine.html">
    <span class="label">Next</span>
    <span class="title">combine</span>
  </a>
</div>
