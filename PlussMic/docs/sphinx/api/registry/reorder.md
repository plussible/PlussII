<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: ffa6d611e1d5 -->

# Registry::reorder

[Back to Registry API Reference](../../registry_api_reference)

## Signature

```cpp
pluss::scribble::Registry pluss::scribble::Registry::reorder(pluss::msharp::RangeView::Of<std::string_view> fields) const
```

## What It Does

Puts the tracks in the order you name. The states and values are not touched.

## Parameters

| Parameter | Meaning |
|---|---|
| `fields` | The tracks, in the order wanted. |

## Returns

A new `Registry`. The original is unchanged.

## Errors

Raises `pluss::Error` when the registry was declared without a value.

## Practical Examples

### Example 1

Put the tracks in the order you name.

<!-- example: scribble/reference/registry/reorder_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"city", Slot(pluss::make_note({"Accra", "Tema", "Kumasi", "Ho", "Wa"}))},
      {"score", Slot(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}))},
      {"visits", Slot(pluss::make_series({10.0, 20.0, 30.0, 40.0, 50.0}))},
  });
  const auto result = data.reorder({"visits", "city", "score"});
  for (const auto& field : result.tracks()) std::cout << field << " ";
  std::cout << "\n";
  return 0;
}
```

Output

```text
visits city score 
```
<!-- /example -->

### Example 2

Name only some: the rest follow.

<!-- example: scribble/reference/registry/reorder_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"city", Slot(pluss::make_note({"Accra", "Tema", "Kumasi", "Ho", "Wa"}))},
      {"score", Slot(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}))},
      {"visits", Slot(pluss::make_series({10.0, 20.0, 30.0, 40.0, 50.0}))},
  });
  const auto result = data.reorder({"visits"});
  for (const auto& field : result.tracks()) std::cout << field << " ";
  std::cout << "\n";
  return 0;
}
```

Output

```text
visits city score 
```
<!-- /example -->

### Example 3

The values do not change, only the order of the tracks.

<!-- example: scribble/reference/registry/reorder_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"score", Slot(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}))},
      {"visits", Slot(pluss::make_series({10.0, 20.0, 30.0, 40.0, 50.0}))},
  });
  std::cout << data.reorder({"visits", "score"}) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=2
states=5
------------------------------------------------------------------------------------------------------------------------
track  | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
visits | Series | 5      | [10, 20, 30, ..., 50]
score  | Series | 5      | [3, 1, 4, ..., 5]
========================================================================================================================
```
<!-- /example -->

### Example 4

An error: the track must exist.

<!-- example: scribble/reference/registry/reorder_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"city", Slot(pluss::make_note({"Accra", "Tema", "Kumasi", "Ho", "Wa"}))},
      {"score", Slot(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}))},
      {"visits", Slot(pluss::make_series({10.0, 20.0, 30.0, 40.0, 50.0}))},
  });
  try {
    std::cout << data.reorder({"height"}) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "reorder: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
reorder: Registry::reorder unknown track 'height'
```
<!-- /example -->

### Example 5

An error: a registry declared without a value cannot be used.

<!-- example: scribble/reference/registry/reorder_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;

int main() {
  const Registry data;
  try {
    std::cout << data.reorder({"score"}) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "reorder: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
reorder: Registry::reorder: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`reshuffle`](reshuffle.md): random track order
- [`select`](select.md): choose tracks

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="rename_.html">
    <span class="label">Previous</span>
    <span class="title">rename_</span>
  </a>
  <a class="next-link" href="repeated.html">
    <span class="label">Next</span>
    <span class="title">repeated</span>
  </a>
</div>
