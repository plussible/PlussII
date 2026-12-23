<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 6b67652cc3b4 -->

# Registry::update

[Back to Registry API Reference](../../registry_api_reference)

## Signature

```cpp
pluss::scribble::Registry pluss::scribble::Registry::update(const pluss::scribble::Registry& other, bool overwrite = true) const
```

## What It Does

Replaces values of this registry with values from another where the track and the state match.

## Parameters

| Parameter | Meaning |
|---|---|
| `other` | The registry the values come from. |
| `overwrite` | True (default) replaces every matching value; false only fills missing values. |

## Returns

A new `Registry`. The original is unchanged.

## Errors

Raises `pluss::Error` when the registry was declared without a value.

## Practical Examples

### Example 1

Values from the other registry replace this one's at matching tracks and positions.

<!-- example: scribble/reference/registry/update_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto people = Registry({
      {"id", Slot(pluss::make_series({1.0, 2.0, 3.0, 4.0}))},
      {"city", Slot(pluss::make_note({"Accra", "Tema", "Ho", "Wa"}))},
  });
  const auto more = Registry({
      {"id", Slot(pluss::make_series({9.0, 9.0, 9.0, 9.0}))},
  });
  std::cout << people.update(more) << "\n";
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
id    | Series | 4      | [9, 9, 9, 9]
city  | Note   | 4      | [Accra, Tema, Ho, Wa]
========================================================================================================================
```
<!-- /example -->

### Example 2

With `overwrite` false only missing values are filled.

<!-- example: scribble/reference/registry/update_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto people = Registry({
      {"id", Slot(pluss::make_series({1.0, 2.0, 3.0, 4.0}), pluss::make_series({true, false, true, true}))},
  });
  const auto more = Registry({
      {"id", Slot(pluss::make_series({9.0, 9.0, 9.0, 9.0}))},
  });
  std::cout << people.update(more, false) << "\n";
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
id    | Series | 4      | [1, 9, 3, 4]
========================================================================================================================
```
<!-- /example -->

### Example 3

Tracks the other registry lacks are unchanged.

<!-- example: scribble/reference/registry/update_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto people = Registry({
      {"id", Slot(pluss::make_series({1.0, 2.0, 3.0, 4.0}))},
      {"city", Slot(pluss::make_note({"Accra", "Tema", "Ho", "Wa"}))},
  });
  const auto more = Registry({
      {"id", Slot(pluss::make_series({9.0, 9.0}))},
  });
  std::cout << people.update(more) << "\n";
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
id    | Series | 4      | [9, 9, 3, 4]
city  | Note   | 4      | [Accra, Tema, Ho, Wa]
========================================================================================================================
```
<!-- /example -->

### Example 4

Tracks only the other registry has are ignored.

<!-- example: scribble/reference/registry/update_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto people = Registry({
      {"id", Slot(pluss::make_series({1.0, 2.0, 3.0, 4.0}))},
      {"city", Slot(pluss::make_note({"Accra", "Tema", "Ho", "Wa"}))},
  });
  const auto more = Registry({
      {"score", Slot(pluss::make_series({1.0, 2.0, 3.0, 4.0}))},
  });
  std::cout << people.update(more) << "\n";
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
id    | Series | 4      | [1, 2, 3, 4]
city  | Note   | 4      | [Accra, Tema, Ho, Wa]
========================================================================================================================
```
<!-- /example -->

### Example 5

An error: a registry declared without a value cannot be used.

<!-- example: scribble/reference/registry/update_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto people = Registry({
      {"id", Slot(pluss::make_series({1.0, 2.0, 3.0, 4.0}))},
      {"city", Slot(pluss::make_note({"Accra", "Tema", "Ho", "Wa"}))},
  });
  const auto scores = Registry({
      {"id", Slot(pluss::make_series({2.0, 3.0, 5.0}))},
      {"score", Slot(pluss::make_series({20.0, 30.0, 50.0}))},
  });
  Registry none;
  try {
    std::cout << none.update(none) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "update: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
update: Registry::update: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`combine`](combine.md): add tracks
- [`put`](put.md): write where a flag is true

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="unstack.html">
    <span class="label">Previous</span>
    <span class="title">unstack</span>
  </a>
  <a class="next-link" href="var.html">
    <span class="label">Next</span>
    <span class="title">var</span>
  </a>
</div>
