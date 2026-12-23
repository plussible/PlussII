<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: a92b471c9549 -->

# Registry::insert

[Back to Registry API Reference](../../registry_api_reference)

## Signature

```cpp
pluss::scribble::Registry pluss::scribble::Registry::insert(std::int64_t index, std::string field, const pluss::scribble::Slot& value) const
```

## What It Does

Adds a new track at a chosen position among the tracks.

## Parameters

| Parameter | Meaning |
|---|---|
| `field_index` | Where the track goes, counted from 0; the number of tracks, or more, puts it last. |
| `field` | The new name; it must not already be a track. |
| `value` | The slot to store. |

## Returns

A new `Registry`. The original is unchanged.

## Errors

Raises `pluss::Error` when the registry was declared without a value.

## Practical Examples

### Example 1

Add a track at position 1.

<!-- example: scribble/reference/registry/insert_1.cpp -->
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
  std::cout << data.insert(1, "mid", Slot(pluss::make_series({0.0, 0.0, 0.0, 0.0}))) << "\n";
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
mid    | Series | 4      | [0, 0, 0, 0]
visits | Series | 4      | [10, 20, 30, 40]
========================================================================================================================
```
<!-- /example -->

### Example 2

Position 0 puts it first.

<!-- example: scribble/reference/registry/insert_2.cpp -->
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
  std::cout << data.insert(0, "first", Slot(pluss::make_series({0.0, 0.0, 0.0, 0.0}))) << "\n";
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
first  | Series | 4      | [0, 0, 0, 0]
score  | Series | 4      | [3, 1, 4, 1]
visits | Series | 4      | [10, 20, 30, 40]
========================================================================================================================
```
<!-- /example -->

### Example 3

A position equal to the number of tracks, or past it, puts the track last.

<!-- example: scribble/reference/registry/insert_3.cpp -->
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
  std::cout << data.insert(9, "last", Slot(pluss::make_series({0.0, 0.0, 0.0, 0.0}))) << "\n";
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
visits | Series | 4      | [10, 20, 30, 40]
last   | Series | 4      | [0, 0, 0, 0]
========================================================================================================================
```
<!-- /example -->

### Example 4

An error: the name must be new.

<!-- example: scribble/reference/registry/insert_4.cpp -->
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
    std::cout << data.insert(0, "score", Slot(pluss::make_series({0.0, 0.0, 0.0, 0.0}))) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "insert: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
insert: Registry::insert: duplicate track 'score'
```
<!-- /example -->

### Example 5

An error: a registry declared without a value cannot be used.

<!-- example: scribble/reference/registry/insert_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const Registry data;
  try {
    std::cout << data.insert(0, "x", Slot(pluss::make_series({0.0}))) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "insert: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
insert: Registry::insert: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`place`](place.md): add next to a named track
- [`assign`](assign.md): add at the end

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="info_string.html">
    <span class="label">Previous</span>
    <span class="title">info_string</span>
  </a>
  <a class="next-link" href="interp.html">
    <span class="label">Next</span>
    <span class="title">interp</span>
  </a>
</div>
