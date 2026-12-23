<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: cd824acd5d38 -->

# Registry::round

[Back to Registry API Reference](../../registry_api_reference)

## Signature

```cpp
pluss::scribble::Registry pluss::scribble::Registry::round(std::int64_t decimals = 0) const
pluss::scribble::Registry pluss::scribble::Registry::round(std::int64_t decimals, const pluss::scribble::Policy::Kinds& kinds) const
```

## What It Does

Rounds every number to a number of decimals. Halves go to the nearest even value.

## Parameters

| Parameter | Meaning |
|---|---|
| `decimals` | How many places after the point to keep; default 0; negative rounds to the left of the point. |

## Returns

A new `Registry`. The original is unchanged.

## Errors

Raises `pluss::Error` when the registry was declared without a value.

## Practical Examples

### Example 1

Round to whole numbers.

<!-- example: scribble/reference/registry/round_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"x", Slot(pluss::make_series({1.234, 2.5, 3.5, -1.5}))},
  });
  std::cout << data.round() << "\n";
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
x     | Series | 4      | [1, 2, 4, -2]
========================================================================================================================
```
<!-- /example -->

### Example 2

Keep two decimals.

<!-- example: scribble/reference/registry/round_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"x", Slot(pluss::make_series({1.2345, 2.5555, -3.14159}))},
  });
  std::cout << data.round(2) << "\n";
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
x     | Series | 3      | [1.23, 2.56, -3.14]
========================================================================================================================
```
<!-- /example -->

### Example 3

A negative count rounds to tens, hundreds, and so on.

<!-- example: scribble/reference/registry/round_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"x", Slot(pluss::make_series({1234.0, 1250.0, 99.0}))},
  });
  std::cout << data.round(-2) << "\n";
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
x     | Series | 3      | [1200, 1200, 100]
========================================================================================================================
```
<!-- /example -->

### Example 4

A missing value stays missing.

<!-- example: scribble/reference/registry/round_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"x", Slot(pluss::make_series({1.26, 2.0, 3.14}), pluss::make_series({true, false, true}))},
  });
  std::cout << data.round(1) << "\n";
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
x     | Series | 3      | [1.3, NULL, 3.1]
========================================================================================================================
```
<!-- /example -->

### Example 5

An error: a registry declared without a value cannot be used.

<!-- example: scribble/reference/registry/round_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;

int main() {
  const Registry data;
  try {
    std::cout << data.round() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "round: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
round: Registry::round: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`floordiv`](floordiv.md): round down
- [`clip`](clip.md): limit the range

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="ror.html">
    <span class="label">Previous</span>
    <span class="title">ror</span>
  </a>
  <a class="next-link" href="rpow.html">
    <span class="label">Next</span>
    <span class="title">rpow</span>
  </a>
</div>
