<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: e9dc487377c2 -->

# Registry::exp

[Back to Registry API Reference](../../registry_api_reference)

## Signature

```cpp
pluss::scribble::Registry pluss::scribble::Registry::exp() const
pluss::scribble::Registry pluss::scribble::Registry::exp(const pluss::scribble::Policy::Kinds& kinds) const
```

## What It Does

The exponential, e raised to every number. Tracks that are not numbers are kept as they are.

## Parameters

None.

## Returns

A new `Registry`. The original is unchanged.

## Errors

Raises `pluss::Error` when the registry was declared without a value.

## Practical Examples

### Example 1

The exponential, e raised to every number.

<!-- example: scribble/reference/registry/exp_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"x", Slot(pluss::make_series({0.0, 1.0, 2.0, -1.0}))},
  });
  std::cout << data.exp() << "\n";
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
x     | Series | 4      | [1, 2.718281828, 7.389056099, 0.3678794412]
========================================================================================================================
```
<!-- /example -->

### Example 2

A missing value stays missing.

<!-- example: scribble/reference/registry/exp_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"x", Slot(pluss::make_series({0.0, 1.0, 2.0}), pluss::make_series({true, false, true}))},
  });
  std::cout << data.exp() << "\n";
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
x     | Series | 3      | [1, NULL, 7.389056099]
========================================================================================================================
```
<!-- /example -->

### Example 3

Every track is worked on.

<!-- example: scribble/reference/registry/exp_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"a", Slot(pluss::make_series({0.0, 1.0, 2.0, -1.0}))},
      {"b", Slot(pluss::make_series({-1.0, 2.0, 1.0, 0.0}))},
  });
  std::cout << data.exp() << "\n";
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
a     | Series | 4      | [1, 2.718281828, 7.389056099, 0.3678794412]
b     | Series | 4      | [0.3678794412, 7.389056099, 2.718281828, 1]
========================================================================================================================
```
<!-- /example -->

### Example 4

A ragged registry keeps each track's length.

<!-- example: scribble/reference/registry/exp_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"a", Slot(pluss::make_series({0.0, 1.0, 2.0, -1.0}))},
      {"b", Slot(pluss::make_series({0.0, 1.0}))},
  });
  std::cout << data.exp() << "\n";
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
a     | Series | 4      | [1, 2.718281828, 7.389056099, 0.3678794412]
b     | Series | 2      | [1, 2.718281828]
========================================================================================================================
```
<!-- /example -->

### Example 5

An error: a registry declared without a value cannot be used.

<!-- example: scribble/reference/registry/exp_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;

int main() {
  const Registry data;
  try {
    std::cout << data.exp() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "exp: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
exp: Registry::exp: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`round`](round.md): round to decimals
- [`clip`](clip.md): limit the range

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="equals.html">
    <span class="label">Previous</span>
    <span class="title">equals</span>
  </a>
  <a class="next-link" href="extend.html">
    <span class="label">Next</span>
    <span class="title">extend</span>
  </a>
</div>
