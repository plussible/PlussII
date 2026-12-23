<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: fbfe51758dc1 -->

# Registry::abs

[Back to Registry API Reference](../../registry_api_reference)

## Signature

```cpp
pluss::scribble::Registry pluss::scribble::Registry::abs() const
pluss::scribble::Registry pluss::scribble::Registry::abs(const pluss::scribble::Policy::Kinds& kinds) const
```

## What It Does

The absolute value of every number. Tracks that are not numbers are kept as they are.

## Parameters

None.

## Returns

A new `Registry`. The original is unchanged.

## Errors

Raises `pluss::Error` when the registry was declared without a value.

## Practical Examples

### Example 1

The absolute value of every number.

<!-- example: scribble/reference/registry/abs_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"x", Slot(pluss::make_series({-3.0, 1.5, -0.0, 4.0}))},
  });
  std::cout << data.abs() << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=1
states=4
------------------------------------------------------------------------------------------------------------------------
track | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
x     | Series | 4      | [3, 1.5, 0, 4]
========================================================================================================================
```
<!-- /example -->

### Example 2

A missing value stays missing.

<!-- example: scribble/reference/registry/abs_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"x", Slot(pluss::make_series({-3.0, 1.5, -0.0}), pluss::make_series({true, false, true}))},
  });
  std::cout << data.abs() << "\n";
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
x     | Series | 3      | [3, NULL, 0]
========================================================================================================================
```
<!-- /example -->

### Example 3

Every track is worked on.

<!-- example: scribble/reference/registry/abs_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"a", Slot(pluss::make_series({-3.0, 1.5, -0.0, 4.0}))},
      {"b", Slot(pluss::make_series({4.0, -0.0, 1.5, -3.0}))},
  });
  std::cout << data.abs() << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=2
states=4
------------------------------------------------------------------------------------------------------------------------
track | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
a     | Series | 4      | [3, 1.5, 0, 4]
b     | Series | 4      | [4, 0, 1.5, 3]
========================================================================================================================
```
<!-- /example -->

### Example 4

A ragged registry keeps each track's length.

<!-- example: scribble/reference/registry/abs_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"a", Slot(pluss::make_series({-3.0, 1.5, -0.0, 4.0}))},
      {"b", Slot(pluss::make_series({-3.0, 1.5}))},
  });
  std::cout << data.abs() << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=2
states=2 to 4
------------------------------------------------------------------------------------------------------------------------
track | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
a     | Series | 4      | [3, 1.5, 0, 4]
b     | Series | 2      | [3, 1.5]
========================================================================================================================
```
<!-- /example -->

### Example 5

An error: a registry declared without a value cannot be used.

<!-- example: scribble/reference/registry/abs_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;

int main() {
  const Registry data;
  try {
    std::cout << data.abs() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "abs: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
abs: Registry::abs: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`round`](round.md): round to decimals
- [`clip`](clip.md): limit the range

<div class="pluss-inline-prev-next">
  <a class="next-link" href="add.html">
    <span class="label">Next</span>
    <span class="title">add</span>
  </a>
</div>
