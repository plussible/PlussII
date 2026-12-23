<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: d322817750d3 -->

# Registry::log

[Back to Registry API Reference](../../registry_api_reference)

## Signature

```cpp
pluss::scribble::Registry pluss::scribble::Registry::log() const
pluss::scribble::Registry pluss::scribble::Registry::log(const pluss::scribble::Policy::Kinds& kinds) const
```

## What It Does

The natural logarithm of every number. Tracks that are not numbers are kept as they are.

## Parameters

None.

## Returns

A new `Registry`. The original is unchanged.

## Errors

Raises `pluss::Error` when the registry was declared without a value.

## Practical Examples

### Example 1

The natural logarithm of every number.

<!-- example: scribble/reference/registry/log_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"x", Slot(pluss::make_series({1.0, 2.718281828459045, 10.0, 100.0}))},
  });
  std::cout << data.log() << "\n";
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
x     | Series | 4      | [0, 1, 2.302585093, 4.605170186]
========================================================================================================================
```
<!-- /example -->

### Example 2

A missing value stays missing.

<!-- example: scribble/reference/registry/log_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"x", Slot(pluss::make_series({1.0, 2.718281828459045, 10.0}), pluss::make_series({true, false, true}))},
  });
  std::cout << data.log() << "\n";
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
x     | Series | 3      | [0, NULL, 2.302585093]
========================================================================================================================
```
<!-- /example -->

### Example 3

Every track is worked on.

<!-- example: scribble/reference/registry/log_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"a", Slot(pluss::make_series({1.0, 2.718281828459045, 10.0, 100.0}))},
      {"b", Slot(pluss::make_series({100.0, 10.0, 2.718281828459045, 1.0}))},
  });
  std::cout << data.log() << "\n";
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
a     | Series | 4      | [0, 1, 2.302585093, 4.605170186]
b     | Series | 4      | [4.605170186, 2.302585093, 1, 0]
========================================================================================================================
```
<!-- /example -->

### Example 4

A ragged registry keeps each track's length.

<!-- example: scribble/reference/registry/log_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"a", Slot(pluss::make_series({1.0, 2.718281828459045, 10.0, 100.0}))},
      {"b", Slot(pluss::make_series({1.0, 2.718281828459045}))},
  });
  std::cout << data.log() << "\n";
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
a     | Series | 4      | [0, 1, 2.302585093, 4.605170186]
b     | Series | 2      | [0, 1]
========================================================================================================================
```
<!-- /example -->

### Example 5

An error: a registry declared without a value cannot be used.

<!-- example: scribble/reference/registry/log_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;

int main() {
  const Registry data;
  try {
    std::cout << data.log() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "log: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
log: Registry::log: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`round`](round.md): round to decimals
- [`clip`](clip.md): limit the range

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="load_txt.html">
    <span class="label">Previous</span>
    <span class="title">load_txt</span>
  </a>
  <a class="next-link" href="lor.html">
    <span class="label">Next</span>
    <span class="title">lor</span>
  </a>
</div>
