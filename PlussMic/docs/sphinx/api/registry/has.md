<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 63e705043173 -->

# Registry::has

[Back to Registry API Reference](../../registry_api_reference)

## Signature

```cpp
pluss::scribble::Registry pluss::scribble::Registry::has(double value) const
pluss::scribble::Registry pluss::scribble::Registry::has(std::string_view value) const
pluss::scribble::Registry pluss::scribble::Registry::has(const char* value) const  has(std::string_view{value != nullptr ? value : ""}); } pluss::scribble::Registry has(const pluss::scribble::Slot& values) const
```

## What It Does

Tests every value against one value or against a set of values and gives true or false, track by track. To test whether a track exists, use `contains`.

## Parameters

| Parameter | Meaning |
|---|---|
| `value` | A number or text to match. |
| `values` | A slot of values; a cell is true when it equals any of them. |

## Returns

A new `Registry` of true and false with the same tracks.

## Errors

Raises `pluss::Error` when the registry was declared without a value.

## Practical Examples

### Example 1

True where a value equals a number, in every track.

<!-- example: scribble/reference/registry/has_1.cpp -->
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
  std::cout << data.has(3.0) << "\n";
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
score  | Series | 4      | [true, false, false, false]
visits | Series | 4      | [false, false, false, false]
========================================================================================================================
```
<!-- /example -->

### Example 2

True where a text value matches.

<!-- example: scribble/reference/registry/has_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"city", Slot(pluss::make_note({"Accra", "Tema", "Ho", "Wa"}))},
      {"score", Slot(pluss::make_series({3.0, 1.0, 4.0, 2.0}))},
  });
  std::cout << data.has("Tema") << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  fields=2
states=4
------------------------------------------------------------------------------------------------------------------------
field | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
city  | Series | 4      | [false, true, false, false]
score | Series | 4      | [false, false, false, false]
========================================================================================================================
```
<!-- /example -->

### Example 3

True where a value is one of several, given as a slot.

<!-- example: scribble/reference/registry/has_3.cpp -->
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
  std::cout << data.has(Slot(pluss::make_series({3.0, 20.0}))) << "\n";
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
score  | Series | 4      | [true, false, false, false]
visits | Series | 4      | [false, true, false, false]
========================================================================================================================
```
<!-- /example -->

### Example 4

A number matches nothing in a text track.

<!-- example: scribble/reference/registry/has_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"city", Slot(pluss::make_note({"Accra", "Tema", "Ho", "Wa"}))},
      {"score", Slot(pluss::make_series({3.0, 1.0, 4.0, 2.0}))},
  });
  std::cout << data.has(3.0) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  fields=2
states=4
------------------------------------------------------------------------------------------------------------------------
field | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
city  | Series | 4      | [false, false, false, false]
score | Series | 4      | [true, false, false, false]
========================================================================================================================
```
<!-- /example -->

### Example 5

An error: a registry declared without a value cannot be used.

<!-- example: scribble/reference/registry/has_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;

int main() {
  const Registry data;
  try {
    std::cout << data.has(3.0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "has: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
has: Registry::eq: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`contains`](contains.md): whether a track exists
- [`eq`](eq.md): the same test for one value

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="gt.html">
    <span class="label">Previous</span>
    <span class="title">gt</span>
  </a>
  <a class="next-link" href="head.html">
    <span class="label">Next</span>
    <span class="title">head</span>
  </a>
</div>
