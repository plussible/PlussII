<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: d9f3836c65a9 -->

# Registry::reshuffle

[Back to Registry API Reference](../../registry_api_reference)

## Signature

```cpp
pluss::scribble::Registry pluss::scribble::Registry::reshuffle(pluss::kindle::Axis axis = pluss::kindle::Axis::State, std::optional<std::uint64_t> random_state = std::nullopt) const
```

## What It Does

Puts the states, or the tracks, in random order. Use it to randomise either side of the registry with one call.

## Parameters

| Parameter | Meaning |
|---|---|
| `axis` | `State` (default) shuffles the states; `Field` shuffles the order of the tracks. |
| `random_state` | A seed; the same seed gives the same order. |

## Returns

A new `Registry`. The original is unchanged.

## Errors

Raises `pluss::Error` when the registry was declared without a value.

## Practical Examples

### Example 1

By default the states are shuffled, as `shuffle` does.

<!-- example: scribble/reference/registry/reshuffle_1.cpp -->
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
  std::cout << data.reshuffle(pluss::scribble::Axis::State, 7) << "\n";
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
score  | Series | 5      | [4, 1, 5, ..., 1]
visits | Series | 5      | [30, 40, 50, ..., 20]
========================================================================================================================
```
<!-- /example -->

### Example 2

With `Field` the tracks are put in random order and the states stay as they are.

<!-- example: scribble/reference/registry/reshuffle_2.cpp -->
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
  const auto result = data.reshuffle(pluss::scribble::Axis::Field, 3);
  for (const auto& field : result.tracks()) std::cout << field << " ";
  std::cout << "\n";
  return 0;
}
```

Output

```text
score visits city 
```
<!-- /example -->

### Example 3

Without arguments the states are shuffled with a seed of the library's choosing.

<!-- example: scribble/reference/registry/reshuffle_3.cpp -->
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
  std::cout << data.reshuffle().nstate() << "\n";
  return 0;
}
```

Output

```text
5
```
<!-- /example -->

### Example 4

An error: a registry declared without a value cannot be used.

<!-- example: scribble/reference/registry/reshuffle_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;

int main() {
  const Registry data;
  try {
    std::cout << data.reshuffle() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "reshuffle: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
reshuffle: Registry::reshuffle: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`shuffle`](shuffle.md): the states only
- [`reorder`](reorder.md): choose the order of the tracks

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="replace.html">
    <span class="label">Previous</span>
    <span class="title">replace</span>
  </a>
  <a class="next-link" href="rfloordiv.html">
    <span class="label">Next</span>
    <span class="title">rfloordiv</span>
  </a>
</div>
