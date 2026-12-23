<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 21815157b626 -->

# Registry::sample

[Back to Registry API Reference](../../registry_api_reference)

## Signature

```cpp
pluss::scribble::Registry pluss::scribble::Registry::sample(std::int64_t n, std::optional<std::uint64_t> random_state = std::nullopt) const
```

## What It Does

Picks `n` states at random without repeating one, keeping the states whole across tracks.

## Parameters

| Parameter | Meaning |
|---|---|
| `n` | How many states to pick; more than there are gives all of them. |
| `random_state` | A seed. The same seed gives the same choice; without it the choice differs from run to run. |

## Returns

A new `Registry`. The original is unchanged.

## Errors

Raises `pluss::Error` when the registry was declared without a value.

## Practical Examples

### Example 1

Two states chosen at random; the same seed gives the same choice.

<!-- example: scribble/reference/registry/sample_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"score", Slot(pluss::make_series({3.0, 1.0, 4.0, 2.0}))},
      {"visits", Slot(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  std::cout << data.sample(2, 7) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=2
states=2
------------------------------------------------------------------------------------------------------------------------
track  | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
score  | Series | 2      | [2, 3]
visits | Series | 2      | [40, 10]
========================================================================================================================
```
<!-- /example -->

### Example 2

The same seed again gives the same states.

<!-- example: scribble/reference/registry/sample_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"score", Slot(pluss::make_series({3.0, 1.0, 4.0, 2.0}))},
      {"visits", Slot(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  std::cout << data.sample(2, 7) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=2
states=2
------------------------------------------------------------------------------------------------------------------------
track  | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
score  | Series | 2      | [2, 3]
visits | Series | 2      | [40, 10]
========================================================================================================================
```
<!-- /example -->

### Example 3

A different seed may choose differently.

<!-- example: scribble/reference/registry/sample_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"score", Slot(pluss::make_series({3.0, 1.0, 4.0, 2.0}))},
      {"visits", Slot(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  std::cout << data.sample(2, 8) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=2
states=2
------------------------------------------------------------------------------------------------------------------------
track  | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
score  | Series | 2      | [1, 2]
visits | Series | 2      | [20, 40]
========================================================================================================================
```
<!-- /example -->

### Example 4

Asking for more than there are gives all of them, in random order; the states kept are counted.

<!-- example: scribble/reference/registry/sample_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"score", Slot(pluss::make_series({3.0, 1.0, 4.0, 2.0}))},
      {"visits", Slot(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  std::cout << data.sample(10, 1).tracks("score").size() << "\n";
  return 0;
}
```

Output

```text
4
```
<!-- /example -->

### Example 5

An error: a negative count is refused.

<!-- example: scribble/reference/registry/sample_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"score", Slot(pluss::make_series({3.0, 1.0, 4.0, 2.0}))},
      {"visits", Slot(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  try {
    std::cout << data.sample(-1, 1) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "sample: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
sample: Registry::sample: n must be >= 0
```
<!-- /example -->

### Example 6

An error: a registry declared without a value cannot be used.

<!-- example: scribble/reference/registry/sample_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;

int main() {
  const Registry data;
  try {
    std::cout << data.sample(1, 1) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "sample: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
sample: Registry::sample: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`take`](take.md): chosen positions
- [`shuffle`](shuffle.md): reorder every state

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="rxor.html">
    <span class="label">Previous</span>
    <span class="title">rxor</span>
  </a>
  <a class="next-link" href="save_as.html">
    <span class="label">Next</span>
    <span class="title">save_as</span>
  </a>
</div>
