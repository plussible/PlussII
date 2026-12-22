<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: d98f61b24e20 -->

# Registry::isneginf

[Back to Registry API Reference](../../registry_api_reference)

## Signature

```cpp
pluss::scribble::Registry pluss::scribble::Registry::isneginf() const
```

## What It Does

Gives true where a value is negative infinity, for every track.

## Parameters

None.

## Returns

A new `Registry` of true and false with the same tracks.

## Errors

Raises `pluss::Error` when the registry was declared without a value.

## Practical Examples

### Example 1

True where a value is negative infinity.

<!-- example: scribble/reference/registry/isneginf_1.cpp -->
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
  std::cout << data.isneginf() << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  fields=2
states=4
------------------------------------------------------------------------------------------------------------------------
field  | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
score  | Series | 4      | [false, false, true, false]
visits | Series | 4      | [false, false, false, false]
========================================================================================================================
```
<!-- /example -->

### Example 2

A track that is not numbers gives all false.

<!-- example: scribble/reference/registry/isneginf_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"city", Slot(pluss::make_note({"a", "b"}))},
  });
  std::cout << data.isneginf() << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  fields=1
states=2
------------------------------------------------------------------------------------------------------------------------
field | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
city  | Series | 2      | [false, false]
========================================================================================================================
```
<!-- /example -->

### Example 3

An error: a registry declared without a value cannot be used.

<!-- example: scribble/reference/registry/isneginf_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;

int main() {
  const Registry data;
  try {
    std::cout << data.isneginf() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "isneginf: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
isneginf: Registry: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`isposinf`](isposinf.md): the opposite
- [`isnull`](isnull.md): missing values

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="isnan.html">
    <span class="label">Previous</span>
    <span class="title">isnan</span>
  </a>
  <a class="next-link" href="isnull.html">
    <span class="label">Next</span>
    <span class="title">isnull</span>
  </a>
</div>
