<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: ad3e951ad85a -->

# Registry::rpow

[Back to Registry API Reference](../../registry_api_reference)

## Signature

```cpp
pluss::scribble::Registry pluss::scribble::Registry::rpow(double other) const
pluss::scribble::Registry pluss::scribble::Registry::rpow(double other, const pluss::scribble::Policy::Kinds& kinds) const
```

## What It Does

The number raised to each value, for every track. The reflected form of `pow`: use it when the number comes first.

## Parameters

| Parameter | Meaning |
|---|---|
| `other` | The number that stands on the left of the operation. |

## Returns

A new `Registry`. The original is unchanged.

## Errors

Raises `pluss::Error` when the registry was declared without a value.

## Practical Examples

### Example 1

The number goes on the left of the operation.

<!-- example: scribble/reference/registry/rpow_1.cpp -->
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
  std::cout << data.rpow(10.0) << "\n";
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
score  | Series | 4      | [1000, 10, 10000, 100]
visits | Series | 4      | [1e+10, 1e+20, 1e+30, 1e+40]
========================================================================================================================
```
<!-- /example -->

### Example 2

Compare with the method of the same name without the `r`, which puts the number on the right.

<!-- example: scribble/reference/registry/rpow_2.cpp -->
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
  std::cout << data.pow(10.0) << "\n";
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
score  | Series | 4      | [59049, 1, 1048576, 1024]
visits | Series | 4      | [1e+10, 1.024e+13, 5.9049e+14, 1.048576e+16]
========================================================================================================================
```
<!-- /example -->

### Example 3

A missing value stays missing.

<!-- example: scribble/reference/registry/rpow_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"score", Slot(pluss::make_series({3.0, 1.0, 4.0}), pluss::make_series({true, false, true}))},
  });
  std::cout << data.rpow(10.0) << "\n";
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
score | Series | 3      | [1000, NULL, 10000]
========================================================================================================================
```
<!-- /example -->

### Example 4

A ragged registry keeps each track's own length.

<!-- example: scribble/reference/registry/rpow_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"score", Slot(pluss::make_series({3.0, 1.0, 4.0, 2.0}))},
      {"visits", Slot(pluss::make_series({10.0, 20.0, 30.0}))},
  });
  std::cout << data.rpow(10.0) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=2
states=3 to 4
------------------------------------------------------------------------------------------------------------------------
track  | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
score  | Series | 4      | [1000, 10, 10000, 100]
visits | Series | 3      | [1e+10, 1e+20, 1e+30]
========================================================================================================================
```
<!-- /example -->

### Example 5

An error: a registry declared without a value cannot be used.

<!-- example: scribble/reference/registry/rpow_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;

int main() {
  const Registry data;
  try {
    std::cout << data.rpow(10.0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "rpow: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
rpow: Registry::rpow: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`pow`](pow.md): the number on the right

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="round.html">
    <span class="label">Previous</span>
    <span class="title">round</span>
  </a>
  <a class="next-link" href="rsub.html">
    <span class="label">Next</span>
    <span class="title">rsub</span>
  </a>
</div>
