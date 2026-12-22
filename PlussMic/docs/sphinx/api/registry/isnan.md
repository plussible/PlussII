<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: d3c5c72a0b7f -->

# Registry::isnan

[Back to Registry API Reference](../../registry_api_reference)

## Signature

```cpp
pluss::scribble::Registry pluss::scribble::Registry::isnan() const
```

## What It Does

Gives true where a value is NaN, for every track.

## Parameters

None.

## Returns

A new `Registry` of true and false with the same tracks.

## Errors

Raises `pluss::Error` when the registry was declared without a value.

## Practical Examples

### Example 1

True where a value is NaN.

<!-- example: scribble/reference/registry/isnan_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"score", Slot(pluss::make_series({3.0, std::numeric_limits<double>::quiet_NaN(), -std::numeric_limits<double>::infinity(), std::numeric_limits<double>::infinity()}))},
      {"visits", Slot(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  std::cout << data.isnan() << "\n";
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
score  | Series | 4      | [false, true, false, false]
visits | Series | 4      | [false, false, false, false]
========================================================================================================================
```
<!-- /example -->

### Example 2

A track that is not numbers gives all false.

<!-- example: scribble/reference/registry/isnan_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"city", Slot(pluss::make_note({"a", "b"}))},
  });
  std::cout << data.isnan() << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=1
states=2
------------------------------------------------------------------------------------------------------------------------
track | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
city  | Series | 2      | [false, false]
========================================================================================================================
```
<!-- /example -->

### Example 3

An error: a registry declared without a value cannot be used.

<!-- example: scribble/reference/registry/isnan_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;

int main() {
  const Registry data;
  try {
    std::cout << data.isnan() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "isnan: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
isnan: Registry: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`notnan`](notnan.md): the opposite
- [`isnull`](isnull.md): missing values

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="isinf.html">
    <span class="label">Previous</span>
    <span class="title">isinf</span>
  </a>
  <a class="next-link" href="isneginf.html">
    <span class="label">Next</span>
    <span class="title">isneginf</span>
  </a>
</div>
