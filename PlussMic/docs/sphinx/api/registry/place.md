<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: b1d1057e9523 -->

# Registry::place

[Back to Registry API Reference](../../registry_api_reference)

## Signature

```cpp
pluss::scribble::Registry pluss::scribble::Registry::place(std::string field, const pluss::scribble::Slot& value, std::string_view anchor, bool after = false) const
pluss::scribble::Registry pluss::scribble::Registry::place(std::string_view field, std::string_view anchor, bool after = false) const
```

## What It Does

Puts a track next to another track: a new one given with a slot, or an existing one moved.

## Parameters

| Parameter | Meaning |
|---|---|
| `field` | The track to add or move. |
| `value` | The slot to store when adding a new track. |
| `anchor_field` | The existing track to sit next to. |
| `after` | False (default) puts the track before the anchor; true after it. |

## Returns

A new `Registry`. The original is unchanged.

## Errors

Raises `pluss::Error` when the registry was declared without a value.

## Practical Examples

### Example 1

A new track placed after a named track.

<!-- example: scribble/reference/registry/place_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"score", Slot(pluss::make_series({3.0, 1.0, 4.0, 1.0}))},
      {"visits", Slot(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  std::cout << data.place("new", Slot(pluss::make_series({1.0, 1.0, 1.0, 1.0})), "score", true) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=3
states=4
------------------------------------------------------------------------------------------------------------------------
track  | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
score  | Series | 4      | [3, 1, 4, 1]
new    | Series | 4      | [1, 1, 1, 1]
visits | Series | 4      | [10, 20, 30, 40]
========================================================================================================================
```
<!-- /example -->

### Example 2

Before it, the default.

<!-- example: scribble/reference/registry/place_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"score", Slot(pluss::make_series({3.0, 1.0, 4.0, 1.0}))},
      {"visits", Slot(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  std::cout << data.place("new", Slot(pluss::make_series({1.0, 1.0, 1.0, 1.0})), "score") << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=3
states=4
------------------------------------------------------------------------------------------------------------------------
track  | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
new    | Series | 4      | [1, 1, 1, 1]
score  | Series | 4      | [3, 1, 4, 1]
visits | Series | 4      | [10, 20, 30, 40]
========================================================================================================================
```
<!-- /example -->

### Example 3

Move an existing track.

<!-- example: scribble/reference/registry/place_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"score", Slot(pluss::make_series({3.0, 1.0, 4.0, 1.0}))},
      {"visits", Slot(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  std::cout << data.place("visits", "score") << "\n";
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
visits | Series | 4      | [10, 20, 30, 40]
score  | Series | 4      | [3, 1, 4, 1]
========================================================================================================================
```
<!-- /example -->

### Example 4

Move an existing track after another.

<!-- example: scribble/reference/registry/place_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"a", Slot(pluss::make_series({1.0, 2.0}))},
      {"b", Slot(pluss::make_series({3.0, 4.0}))},
      {"c", Slot(pluss::make_series({5.0, 6.0}))},
  });
  std::cout << data.place("a", "c", true) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=3
states=2
------------------------------------------------------------------------------------------------------------------------
track | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
b     | Series | 2      | [3, 4]
c     | Series | 2      | [5, 6]
a     | Series | 2      | [1, 2]
========================================================================================================================
```
<!-- /example -->

### Example 5

An error: the anchor must be a track.

<!-- example: scribble/reference/registry/place_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"score", Slot(pluss::make_series({3.0, 1.0, 4.0, 1.0}))},
      {"visits", Slot(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  try {
    std::cout << data.place("new", Slot(pluss::make_series({1.0, 1.0, 1.0, 1.0})), "height") << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "place: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
place: Registry::place: unknown anchor track 'height'
```
<!-- /example -->

### Example 6

An error: a registry declared without a value cannot be used.

<!-- example: scribble/reference/registry/place_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;

int main() {
  const Registry data;
  try {
    std::cout << data.place("a", "b") << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "place: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
place: Registry::place: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`insert`](insert.md): add at a position
- [`reorder`](reorder.md): set the whole order

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="pivot_table.html">
    <span class="label">Previous</span>
    <span class="title">pivot_table</span>
  </a>
  <a class="next-link" href="pow.html">
    <span class="label">Next</span>
    <span class="title">pow</span>
  </a>
</div>
