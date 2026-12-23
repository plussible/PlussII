<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 41dd592e8105 -->

# Registry::fillnull_

[Back to Registry API Reference](../../registry_api_reference)

## Signature

```cpp
pluss::scribble::Registry& pluss::scribble::Registry::fillnull_(double value)
pluss::scribble::Registry& pluss::scribble::Registry::fillnull_(T value)
pluss::scribble::Registry& pluss::scribble::Registry::fillnull_(const pluss::mic::FillValue& value)
pluss::scribble::Registry& pluss::scribble::Registry::fillnull_(std::string_view value)
pluss::scribble::Registry& pluss::scribble::Registry::fillnull_(const char* value)
```

## What It Does

Replaces every missing value in place, like `fillnull` but changing this registry and returning it.

## Parameters

| Parameter | Meaning |
|---|---|
| `value` | What goes into a missing slot: a number, text, `pluss::Duration`, `pluss::Timeline` or `pluss::mic::FillValue`. |

## Returns

A reference to this registry.

## Errors

Raises `pluss::Error` when the registry was declared without a value.

## Practical Examples

### Example 1

Fill in place; the registry itself changes.

<!-- example: scribble/reference/registry/fillnull__1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  auto data = Registry({
      {"score", Slot(pluss::make_series({3.0, 1.0, 4.0, 2.0}), pluss::make_series({true, false, true, true}))},
  });
  data.fillnull_(0.0);
  std::cout << data << "\n";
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
score | Series | 4      | [3, 0, 4, 2]
========================================================================================================================
```
<!-- /example -->

### Example 2

The call returns the registry, so it chains.

<!-- example: scribble/reference/registry/fillnull__2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  auto data = Registry({
      {"score", Slot(pluss::make_series({3.0, 1.0, 4.0, 2.0}), pluss::make_series({true, false, true, true}))},
  });
  data.fillnull_(1).fillnull_(2);
  std::cout << data << "\n";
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
score | Series | 4      | [3, 1, 4, 2]
========================================================================================================================
```
<!-- /example -->

### Example 3

A text fill leaves a number track as it is.

<!-- example: scribble/reference/registry/fillnull__3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  auto data = Registry({{"city", Slot(pluss::make_note({"Accra", "Tema"}))}});
  data.fillnull_("none");
  std::cout << data << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=1
states=2
------------------------------------------------------------------------------------------------------------------------
track | ptype | states | preview
------------------------------------------------------------------------------------------------------------------------
city  | Note  | 2      | [Accra, Tema]
========================================================================================================================
```
<!-- /example -->

### Example 4

A fill value.

<!-- example: scribble/reference/registry/fillnull__4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  auto data = Registry({
      {"score", Slot(pluss::make_series({3.0, 1.0, 4.0, 2.0}), pluss::make_series({true, false, true, true}))},
  });
  data.fillnull_(pluss::mic::FillValue(9));
  std::cout << data << "\n";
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
score | Series | 4      | [3, 9, 4, 2]
========================================================================================================================
```
<!-- /example -->

### Example 5

An error: a registry declared without a value cannot be filled.

<!-- example: scribble/reference/registry/fillnull__5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;

int main() {
  Registry data;
  try {
    std::cout << data.fillnull_(0.0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "fillnull_: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
fillnull_: Registry::fillnull: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`fillnull`](fillnull.md): a new registry instead

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="fillnull.html">
    <span class="label">Previous</span>
    <span class="title">fillnull</span>
  </a>
  <a class="next-link" href="fillposinf.html">
    <span class="label">Next</span>
    <span class="title">fillposinf</span>
  </a>
</div>
