<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 8c2d11a66ed5 -->

# Registry::conform

[Back to Registry API Reference](../../registry_api_reference)

## Signature

```cpp
pluss::scribble::Registry pluss::scribble::Registry::conform(const pluss::scribble::Registry& other) const
```

## What It Does

Gives this registry with its tracks in the order of another registry. The two must have the same tracks.

## Parameters

| Parameter | Meaning |
|---|---|
| `other` | The registry whose track order is used. |

## Returns

A new `Registry`.

## Errors

Raises `pluss::Error` when the registry was declared without a value.

## Practical Examples

### Example 1

Put the tracks in the order of another registry.

<!-- example: scribble/reference/registry/conform_1.cpp -->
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
  const auto other = Registry({
      {"city", Slot(pluss::make_note({"Ho", "Accra"}))},
      {"id", Slot(pluss::make_series({3.0, 1.0}))},
  });
  std::cout << people.conform(other) << "\n";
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
city  | Note   | 4      | [Accra, Tema, Ho, Wa]
id    | Series | 4      | [1, 2, 3, 4]
========================================================================================================================
```
<!-- /example -->

### Example 2

The order is the other registry's, whatever it was.

<!-- example: scribble/reference/registry/conform_2.cpp -->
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
  const auto other = Registry({
      {"city", Slot(pluss::make_note({"a", "b", "c", "d"}))},
      {"id", Slot(pluss::make_series({1.0, 2.0, 3.0, 4.0}))},
  });
  std::cout << people.conform(other) << "\n";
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
city  | Note   | 4      | [Accra, Tema, Ho, Wa]
id    | Series | 4      | [1, 2, 3, 4]
========================================================================================================================
```
<!-- /example -->

### Example 3

An error: the two registries must have the same tracks.

<!-- example: scribble/reference/registry/conform_3.cpp -->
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
  try {
    std::cout << people.conform(scores) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "conform: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
conform: Registry::conform: missing track 'score'
```
<!-- /example -->

### Example 4

An error: a registry declared without a value cannot be used.

<!-- example: scribble/reference/registry/conform_4.cpp -->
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
    std::cout << none.conform(none) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "conform: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
conform: Registry::conform: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`match`](match.md): bring two registries onto one set of tracks
- [`reorder`](reorder.md): choose the order by name

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="compare.html">
    <span class="label">Previous</span>
    <span class="title">compare</span>
  </a>
  <a class="next-link" href="contains.html">
    <span class="label">Next</span>
    <span class="title">contains</span>
  </a>
</div>
