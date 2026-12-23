<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: c13dd7f3bc7f -->

# Registry::put_

[Back to Registry API Reference](../../registry_api_reference)

## Signature

```cpp
pluss::scribble::Registry& pluss::scribble::Registry::put_(std::string_view field, const pluss::scribble::Slot& flags, const pluss::scribble::Slot& value)
pluss::scribble::Registry& pluss::scribble::Registry::put_(std::string_view field, const pluss::scribble::Slot& flags, double value)
```

## What It Does

Writes a value into one track of this registry, in the states where a condition holds. The other tracks are left alone.

## Parameters

| Parameter | Meaning |
|---|---|
| `field` | The track to write into. |
| `bool_mask` | One true or false for each state. |
| `value` | A number, or a slot with one value for each state. |

## Returns

A reference to this registry.

## Errors

Raises `pluss::Error` when the track does not exist, or the flags or value have the wrong length.

## Practical Examples

### Example 1

Write into one track, in place.

<!-- example: scribble/reference/registry/put__1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  auto data = Registry({
      {"score", Slot(pluss::make_series({3.0, 1.0, 4.0}))},
      {"visits", Slot(pluss::make_series({10.0, 20.0, 30.0}))},
  });
  const auto low = data.tracks("score").lt(2.0);
  data.put_("visits", low, 0.0);
  std::cout << data << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=2
states=3
------------------------------------------------------------------------------------------------------------------------
track  | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
score  | Series | 3      | [3, 1, 4]
visits | Series | 3      | [10, 0, 30]
========================================================================================================================
```
<!-- /example -->

### Example 2

Write values from a slot.

<!-- example: scribble/reference/registry/put__2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  auto data = Registry({
      {"score", Slot(pluss::make_series({3.0, 1.0, 4.0}))},
  });
  const auto low = data.tracks("score").lt(2.0);
  data.put_("score", low, Slot(pluss::make_series({7.0, 7.0, 7.0})));
  std::cout << data << "\n";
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
score | Series | 3      | [3, 7, 4]
========================================================================================================================
```
<!-- /example -->

### Example 3

The reference returned allows chaining.

<!-- example: scribble/reference/registry/put__3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  auto data = Registry({
      {"score", Slot(pluss::make_series({3.0, 1.0, 4.0}))},
  });
  const auto low = data.tracks("score").lt(2.0);
  std::cout << data.put_("score", low, 0.0).put_("score", data.tracks("score").ge(2.0), 9.0) << "\n";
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
score | Series | 3      | [9, 0, 9]
========================================================================================================================
```
<!-- /example -->

### Example 4

An error: the track must exist.

<!-- example: scribble/reference/registry/put__4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  auto data = Registry({
      {"score", Slot(pluss::make_series({3.0, 1.0}))},
  });
  try {
    data.put_("height", Slot(pluss::make_series({true, false})), 0.0);
  } catch (const pluss::Error& e) {
    std::cout << "put_: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
put_: Registry::put_: unknown track 'height'
```
<!-- /example -->

## See Also

- [`put`](put.md): every track, on a copy

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="put.html">
    <span class="label">Previous</span>
    <span class="title">put</span>
  </a>
  <a class="next-link" href="query.html">
    <span class="label">Next</span>
    <span class="title">query</span>
  </a>
</div>
