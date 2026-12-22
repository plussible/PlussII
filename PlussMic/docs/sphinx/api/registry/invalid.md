<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 9a16e1eb6278 -->

# Registry::invalid

[Back to Registry API Reference](../../registry_api_reference)

## Signature

```cpp
pluss::scribble::Registry pluss::scribble::Registry::invalid() const
```

## What It Does

Gives true where a value cannot be used as a number: missing, NaN or infinite.

## Parameters

None.

## Returns

A new `Registry` of true and false.

## Errors

Raises `pluss::Error` when the registry was declared without a value.

## Practical Examples

### Example 1

True where a value is missing, NaN or infinite.

<!-- example: scribble/reference/registry/invalid_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"score", Slot(pluss::make_series({3.0, std::numeric_limits<double>::quiet_NaN(), -std::numeric_limits<double>::infinity(), 4.0}))},
      {"visits", Slot(pluss::make_series({10.0, 20.0, 30.0, 40.0}), pluss::make_series({true, true, true, false}))},
  });
  std::cout << data.invalid() << "\n";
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
score  | Series | 4      | [false, true, true, false]
visits | Series | 4      | [false, false, false, true]
========================================================================================================================
```
<!-- /example -->

### Example 2

An error: a registry declared without a value cannot be used.

<!-- example: scribble/reference/registry/invalid_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;

int main() {
  const Registry data;
  try {
    std::cout << data.invalid() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "invalid: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
invalid: Registry: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`dropinvalid`](dropinvalid.md): drop those states
- [`fillinvalid`](fillinvalid.md): fill them

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="interp.html">
    <span class="label">Previous</span>
    <span class="title">interp</span>
  </a>
  <a class="next-link" href="isabsent.html">
    <span class="label">Next</span>
    <span class="title">isabsent</span>
  </a>
</div>
