<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 883e5b940658 -->

# Registry::mask

[Back to Registry API Reference](../../registry_api_reference)

## Signature

```cpp
pluss::scribble::Registry pluss::scribble::Registry::mask(const pluss::scribble::Slot& flags, pluss::msharp::RangeView::Of<std::string_view> fields = {}) const
```

## What It Does

Makes the states missing where a flag is true; the others stay. The registry keeps its shape.

## Parameters

| Parameter | Meaning |
|---|---|
| `bool_mask` | A Bool slot with one flag per state; true blanks the state. |
| `fields` | The tracks to blank; without them every track. |

## Returns

A new `Registry`. The original is unchanged.

## Errors

Raises `pluss::Error` when the registry was declared without a value.

## Practical Examples

### Example 1

Blank the states where the flag is true.

<!-- example: scribble/reference/registry/mask_1.cpp -->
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
  std::cout << data.mask(Slot(pluss::make_series({true, false, true, false}))) << "\n";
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
score  | Series | 4      | [NULL, 1, NULL, 1]
visits | Series | 4      | [NULL, 20, NULL, 40]
========================================================================================================================
```
<!-- /example -->

### Example 2

Only some tracks.

<!-- example: scribble/reference/registry/mask_2.cpp -->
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
  const std::vector<std::string_view> chosen = {"score"};
  std::cout << data.mask(Slot(pluss::make_series({true, false, true, false})), chosen) << "\n";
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
score  | Series | 4      | [NULL, 1, NULL, 1]
visits | Series | 4      | [10, 20, 30, 40]
========================================================================================================================
```
<!-- /example -->

### Example 3

A flag that is all false changes nothing.

<!-- example: scribble/reference/registry/mask_3.cpp -->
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
  std::cout << data.mask(Slot(pluss::make_series({false, false, false, false}))) << "\n";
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
score  | Series | 4      | [3, 1, 4, 1]
visits | Series | 4      | [10, 20, 30, 40]
========================================================================================================================
```
<!-- /example -->

### Example 4

An error: the flag needs one state per state.

<!-- example: scribble/reference/registry/mask_4.cpp -->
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
    std::cout << data.mask(Slot(pluss::make_series({true, false}))) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "mask: " << e.message() << "\n";
  }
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
score  | Series | 4      | [NULL, 1, 4, 1]
visits | Series | 4      | [NULL, 20, 30, 40]
========================================================================================================================
```
<!-- /example -->

### Example 5

An error: a registry declared without a value cannot be used.

<!-- example: scribble/reference/registry/mask_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const Registry data;
  try {
    std::cout << data.mask(Slot(pluss::make_series({true}))) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "mask: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
mask: Registry::mask: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`where`](where.md): keep only the flagged states
- [`replace`](replace.md): replace values
- [`put`](put.md): write values where a flag is true

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="map_.html">
    <span class="label">Previous</span>
    <span class="title">map_</span>
  </a>
  <a class="next-link" href="match.html">
    <span class="label">Next</span>
    <span class="title">match</span>
  </a>
</div>
