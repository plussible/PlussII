<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: f06c7f14bd31 -->

# Registry::put

[Back to Registry API Reference](../../registry_api_reference)

## Signature

```cpp
pluss::scribble::Registry pluss::scribble::Registry::put(const pluss::scribble::Slot& flags, const pluss::scribble::Slot& value) const
pluss::scribble::Registry pluss::scribble::Registry::put(const pluss::scribble::Slot& flags, double value) const
```

## What It Does

Writes a value into every track, in the states where a condition holds. Use `put_` to write into one track only.

## Parameters

| Parameter | Meaning |
|---|---|
| `bool_mask` | One true or false for each state; true states are written. |
| `value` | A number, or a slot with one value for each state or a single value. |

## Returns

A new `Registry`. The original is unchanged.

## Errors

Raises `pluss::Error` when the flags do not have one value for each state, when the value has another length, or when the registry was declared without a value.

## Practical Examples

### Example 1

Write a number where the condition holds.

<!-- example: scribble/reference/registry/put_1.cpp -->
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
  const auto low = data.tracks("score").lt(2.0);
  std::cout << data.put(low, 0.0) << "\n";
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
score  | Series | 5      | [3, 0, 4, ..., 5]
visits | Series | 5      | [10, 0, 30, ..., 50]
========================================================================================================================
```
<!-- /example -->

### Example 2

Write values from a slot, one for each state.

<!-- example: scribble/reference/registry/put_2.cpp -->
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
  const auto low = data.tracks("score").lt(2.0);
  const auto fresh = Slot(pluss::make_series({-1.0, -2.0, -3.0, -4.0, -5.0}));
  std::cout << data.put(low, fresh) << "\n";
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
score  | Series | 5      | [3, -2, 4, ..., 5]
visits | Series | 5      | [10, -2, 30, ..., 50]
========================================================================================================================
```
<!-- /example -->

### Example 3

A single value in a slot goes to every flagged state.

<!-- example: scribble/reference/registry/put_3.cpp -->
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
  const auto low = data.tracks("score").lt(2.0);
  std::cout << data.put(low, Slot(pluss::make_series({99.0}))) << "\n";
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
score  | Series | 5      | [3, 99, 4, ..., 5]
visits | Series | 5      | [10, 99, 30, ..., 50]
========================================================================================================================
```
<!-- /example -->

### Example 4

On a ragged registry an absent state is never written.

<!-- example: scribble/reference/registry/put_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"score", Slot(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}))},
      {"visits", Slot(pluss::make_series({10.0, 20.0, 30.0}))},
  });
  const auto flags = Slot(pluss::make_series({true, false, true, false, true}));
  std::cout << data.put(flags, 0.0) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=2
states=3 to 5
------------------------------------------------------------------------------------------------------------------------
track  | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
score  | Series | 5      | [0, 1, 0, ..., 0]
visits | Series | 3      | [0, 20, 0]
========================================================================================================================
```
<!-- /example -->

### Example 5

An error: one flag for each state.

<!-- example: scribble/reference/registry/put_5.cpp -->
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
  try {
    std::cout << data.put(Slot(pluss::make_series({true})), 0.0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "put: " << e.message() << "\n";
  }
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
score  | Series | 5      | [0, 1, 4, ..., 5]
visits | Series | 5      | [0, 20, 30, ..., 50]
========================================================================================================================
```
<!-- /example -->

### Example 6

An error: a registry declared without a value cannot be used.

<!-- example: scribble/reference/registry/put_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const Registry data;
  try {
    std::cout << data.put(Slot(pluss::make_series({true})), 0.0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "put: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
put: Registry::put writes values into tracks of one kind each; this registry has a track of mixed kinds (put into the other tracks by selecting them first)
```
<!-- /example -->

## See Also

- [`put_`](put_.md): one track only, in place
- [`filter`](filter.md): keep states instead
- [`mask`](mask.md): blank out values

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="ptypes.html">
    <span class="label">Previous</span>
    <span class="title">ptypes</span>
  </a>
  <a class="next-link" href="put_.html">
    <span class="label">Next</span>
    <span class="title">put_</span>
  </a>
</div>
