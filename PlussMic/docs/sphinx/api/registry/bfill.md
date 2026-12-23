<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 3945da6591b1 -->

# Registry::bfill

[Back to Registry API Reference](../../registry_api_reference)

## Signature

```cpp
pluss::scribble::Registry pluss::scribble::Registry::bfill() const
```

## What It Does

Fills each missing value with the next present value after it, track by track.

## Parameters

None.

## Returns

A new `Registry`. The original is unchanged.

## Errors

Raises `pluss::Error` when the registry was declared without a value.

## Practical Examples

### Example 1

Carry the next present value backward.

<!-- example: scribble/reference/registry/bfill_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"score", Slot(pluss::make_series({3.0, 1.0, 4.0, 2.0}), pluss::make_series({true, false, true, true}))},
      {"visits", Slot(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  std::cout << data.bfill() << "\n";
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
score  | Series | 4      | [3, 4, 4, 2]
visits | Series | 4      | [10, 20, 30, 40]
========================================================================================================================
```
<!-- /example -->

### Example 2

A trailing gap stays missing: there is nothing after it.

<!-- example: scribble/reference/registry/bfill_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"x", Slot(pluss::make_series({1.0, 2.0, 3.0, 4.0}), pluss::make_series({true, false, true, false}))},
  });
  std::cout << data.bfill() << "\n";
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
x     | Series | 4      | [1, 3, 3, NULL]
========================================================================================================================
```
<!-- /example -->

### Example 3

Each track is filled on its own.

<!-- example: scribble/reference/registry/bfill_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"x", Slot(pluss::make_series({1.0, 2.0, 3.0, 4.0}), pluss::make_series({true, false, true, true}))},
      {"y", Slot(pluss::make_series({5.0, 6.0, 7.0, 8.0}), pluss::make_series({true, true, false, true}))},
  });
  std::cout << data.bfill() << "\n";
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
x     | Series | 4      | [1, 3, 3, 4]
y     | Series | 4      | [5, 6, 8, 8]
========================================================================================================================
```
<!-- /example -->

### Example 4

An error: a registry declared without a value cannot be used.

<!-- example: scribble/reference/registry/bfill_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;

int main() {
  const Registry data;
  try {
    std::cout << data.bfill() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "bfill: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
bfill: Registry::bfill: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`ffill`](ffill.md): fill from before
- [`fillnull`](fillnull.md): fill with a fixed value
- [`interp`](interp.md): fill by interpolation

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="begin.html">
    <span class="label">Previous</span>
    <span class="title">begin</span>
  </a>
  <a class="next-link" href="bottom.html">
    <span class="label">Next</span>
    <span class="title">bottom</span>
  </a>
</div>
