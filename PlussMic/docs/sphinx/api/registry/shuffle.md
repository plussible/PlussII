<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: ba23f03d2427 -->

# Registry::shuffle

[Back to Registry API Reference](../../registry_api_reference)

## Signature

```cpp
pluss::scribble::Registry pluss::scribble::Registry::shuffle(std::optional<std::uint64_t> random_state = std::nullopt) const
```

## What It Does

Puts the states in random order. All tracks move together, so each state stays whole.

## Parameters

| Parameter | Meaning |
|---|---|
| `random_state` | A seed. The same seed gives the same order; without one the order is different each time. |

## Returns

A new `Registry`. The original is unchanged.

## Errors

Raises `pluss::Error` when the registry was declared without a value.

## Practical Examples

### Example 1

The same states in a random order, the same order for every track.

<!-- example: scribble/reference/registry/shuffle_1.cpp -->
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
  std::cout << data.shuffle(7) << "\n";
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

The same seed always gives the same order.

<!-- example: scribble/reference/registry/shuffle_2.cpp -->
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
  std::cout << std::boolalpha << data.shuffle(7).equals(data.shuffle(7)) << "\n";
  return 0;
}
```

Output

```text
true
```
<!-- /example -->

### Example 3

A different seed, a different order.

<!-- example: scribble/reference/registry/shuffle_3.cpp -->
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
  std::cout << data.shuffle(8) << "\n";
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
score  | Series | 5      | [1, 1, 4, ..., 5]
visits | Series | 5      | [20, 40, 30, ..., 50]
========================================================================================================================
```
<!-- /example -->

### Example 4

Without a seed the order differs from run to run.

<!-- example: scribble/reference/registry/shuffle_4.cpp -->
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
  std::cout << data.shuffle().nstate() << "\n";
  return 0;
}
```

Output

```text
5
```
<!-- /example -->

### Example 5

An error: a registry declared without a value cannot be used.

<!-- example: scribble/reference/registry/shuffle_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;

int main() {
  const Registry data;
  try {
    std::cout << data.shuffle(7) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "shuffle: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
shuffle: Registry::shuffle: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`reshuffle`](reshuffle.md): shuffle the tracks instead
- [`sample`](sample.md): pick states at random

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="shownull.html">
    <span class="label">Previous</span>
    <span class="title">shownull</span>
  </a>
  <a class="next-link" href="similarity.html">
    <span class="label">Next</span>
    <span class="title">similarity</span>
  </a>
</div>
