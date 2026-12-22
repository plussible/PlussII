<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 58f03f51f754 -->

# Registry::fillnull

[Back to Registry API Reference](../../registry_api_reference)

## Signature

```cpp
pluss::scribble::Registry pluss::scribble::Registry::fillnull(double value) const
pluss::scribble::Registry pluss::scribble::Registry::fillnull(T value) const
pluss::scribble::Registry pluss::scribble::Registry::fillnull(const pluss::mic::FillValue& value) const  value.dispatch([&](const auto& v)  fillnull(v); }); } pluss::scribble::Registry fillnull(std::string_view value) const
pluss::scribble::Registry pluss::scribble::Registry::fillnull(const char* value) const  fillnull(std::string_view{value != nullptr ? value : ""})
} pluss::scribble::Registry pluss::scribble::Registry::fillnull(const pluss::Timeline& value) const
pluss::scribble::Registry pluss::scribble::Registry::fillnull(const pluss::Duration& value) const
```

## What It Does

Replaces every missing value with a number, a text, a duration or a timeline value; the type that fits each track is the one used.

## Parameters

| Parameter | Meaning |
|---|---|
| `value` | What goes into a missing slot: a number (any numeric type), text, `pluss::Duration`, `pluss::Timeline` or `pluss::mic::FillValue`. A track of another type is left as it is. |

## Returns

A new `Registry` with the missing values filled. The original is unchanged.

## Errors

Raises `pluss::Error` when the registry was declared without a value.

## Practical Examples

### Example 1

Fill missing numbers with a number.

<!-- example: scribble/reference/registry/fillnull_1.cpp -->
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
  std::cout << data.fillnull(0.0) << "\n";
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
score  | Series | 4      | [3, 0, 4, 2]
visits | Series | 4      | [10, 20, 30, 40]
========================================================================================================================
```
<!-- /example -->

### Example 2

A whole number fills the same way.

<!-- example: scribble/reference/registry/fillnull_2.cpp -->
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
  std::cout << data.fillnull(7) << "\n";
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
score  | Series | 4      | [3, 7, 4, 2]
visits | Series | 4      | [10, 20, 30, 40]
========================================================================================================================
```
<!-- /example -->

### Example 3

A text fill leaves number tracks, and text tracks with nothing missing, as they are.

<!-- example: scribble/reference/registry/fillnull_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto base = Registry({
      {"city", Slot(pluss::make_note({"Accra", "Tema", "Ho", "Wa"}))},
  });
  const auto data = base.fillnull("none");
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
track | ptype | states | preview
------------------------------------------------------------------------------------------------------------------------
city  | Note  | 4      | [Accra, Tema, Ho, Wa]
========================================================================================================================
```
<!-- /example -->

### Example 4

A fill value built from a number, as other calls take it.

<!-- example: scribble/reference/registry/fillnull_4.cpp -->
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
  std::cout << data.fillnull(pluss::mic::FillValue(-1)) << "\n";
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
score  | Series | 4      | [3, -1, 4, 2]
visits | Series | 4      | [10, 20, 30, 40]
========================================================================================================================
```
<!-- /example -->

### Example 5

An error: a registry declared without a value cannot be used.

<!-- example: scribble/reference/registry/fillnull_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;

int main() {
  const Registry data;
  try {
    std::cout << data.fillnull(0.0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "fillnull: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
fillnull: Registry::fillnull: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`fillnull_`](fillnull_.md): fill in place
- [`dropnull`](dropnull.md): drop instead
- [`ffill`](ffill.md): carry the last value forward

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="fillneginf.html">
    <span class="label">Previous</span>
    <span class="title">fillneginf</span>
  </a>
  <a class="next-link" href="fillnull_.html">
    <span class="label">Next</span>
    <span class="title">fillnull_</span>
  </a>
</div>
