<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: ce440b2614b3 -->

# Registry::cumprod

[Back to Registry API Reference](../../registry_api_reference)

## Signature

```cpp
pluss::scribble::Registry pluss::scribble::Registry::cumprod(bool skip_nulls = true) const
pluss::scribble::Registry pluss::scribble::Registry::cumprod(bool skip_nulls, const pluss::scribble::Policy::Kinds& kinds) const
```

## What It Does

Gives the running product down each track, so that each state holds the result for itself and every state before it.

## Parameters

| Parameter | Meaning |
|---|---|
| `skip_nulls` | True (default) leaves missing values out of the running value, and their own place stays missing; false makes every state from the first missing one onward missing. |

## Returns

A new `Registry`. The original is unchanged.

## Errors

Raises `pluss::Error` when the registry was declared without a value.

## Practical Examples

### Example 1

The running product down each track.

<!-- example: scribble/reference/registry/cumprod_1.cpp -->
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
  std::cout << data.cumprod() << "\n";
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
score  | Series | 4      | [3, 3, 12, 24]
visits | Series | 4      | [10, 200, 6000, 240000]
========================================================================================================================
```
<!-- /example -->

### Example 2

A missing value is skipped, and its place stays missing.

<!-- example: scribble/reference/registry/cumprod_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"x", Slot(pluss::make_series({3.0, 1.0, 4.0, 2.0}), pluss::make_series({true, false, true, true}))},
  });
  std::cout << data.cumprod() << "\n";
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
x     | Series | 4      | [3, NULL, 12, 24]
========================================================================================================================
```
<!-- /example -->

### Example 3

With `skip_nulls` false, a missing value makes everything after it missing.

<!-- example: scribble/reference/registry/cumprod_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"x", Slot(pluss::make_series({3.0, 1.0, 4.0, 2.0}), pluss::make_series({true, false, true, true}))},
  });
  std::cout << data.cumprod(false) << "\n";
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
x     | Series | 4      | [3, NULL, NULL, NULL]
========================================================================================================================
```
<!-- /example -->

### Example 4

A ragged registry keeps each track's length.

<!-- example: scribble/reference/registry/cumprod_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"a", Slot(pluss::make_series({3.0, 1.0, 4.0, 1.0}))},
      {"b", Slot(pluss::make_series({2.0, 2.0}))},
  });
  std::cout << data.cumprod() << "\n";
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
a     | Series | 4      | [3, 3, 12, 12]
b     | Series | 2      | [2, 4]
========================================================================================================================
```
<!-- /example -->

### Example 5

An error: a registry declared without a value cannot be used.

<!-- example: scribble/reference/registry/cumprod_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;

int main() {
  const Registry data;
  try {
    std::cout << data.cumprod() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "cumprod: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
cumprod: Registry::cumprod: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`cumsum`](cumsum.md): a different running value
- [`cummax`](cummax.md): a different running value
- [`scan`](scan.md): any running statistic

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="cummin.html">
    <span class="label">Previous</span>
    <span class="title">cummin</span>
  </a>
  <a class="next-link" href="cumsum.html">
    <span class="label">Next</span>
    <span class="title">cumsum</span>
  </a>
</div>
