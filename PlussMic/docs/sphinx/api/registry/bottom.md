<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 04f70fb15647 -->

# Registry::bottom

[Back to Registry API Reference](../../registry_api_reference)

## Signature

```cpp
pluss::scribble::Registry pluss::scribble::Registry::bottom(std::string_view field, std::int64_t n) const
pluss::scribble::Registry pluss::scribble::Registry::bottom(std::string_view field, std::int64_t n, const pluss::scribble::Policy::Kinds& kinds) const
```

## What It Does

Keeps the `n` states with the smallest values of one track. Every other track follows, so each state stays together.

## Parameters

| Parameter | Meaning |
|---|---|
| `field` | The track whose values decide. It must hold numbers, times or durations. |
| `n` | How many states to keep; at most the number of states. It must not be negative. |

## Returns

A new `Registry`. The original is unchanged.

## Errors

Raises `pluss::Error` when the track does not exist, when `n` is negative, and when the registry was declared without a value.

## Practical Examples

### Example 1

The two states with the smallest score.

<!-- example: scribble/reference/registry/bottom_1.cpp -->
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
  std::cout << data.bottom("score", 2) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=3
states=2
------------------------------------------------------------------------------------------------------------------------
track  | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
city   | Note   | 2      | [Tema, Ho]
score  | Series | 2      | [1, 1]
visits | Series | 2      | [20, 40]
========================================================================================================================
```
<!-- /example -->

### Example 2

Asking for more states than there are keeps every state, in order of the track.

<!-- example: scribble/reference/registry/bottom_2.cpp -->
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
  std::cout << data.bottom("score", 50) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=3
states=5
------------------------------------------------------------------------------------------------------------------------
track  | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
city   | Note   | 5      | [Tema, Ho, Accra, ..., Wa]
score  | Series | 5      | [1, 1, 3, ..., 5]
visits | Series | 5      | [20, 40, 10, ..., 50]
========================================================================================================================
```
<!-- /example -->

### Example 3

A missing value is never among the winners.

<!-- example: scribble/reference/registry/bottom_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"score", Slot(pluss::make_series({3.0, 1.0, 4.0, 2.0}), pluss::make_series({true, false, true, true}))},
      {"visits", Slot(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  std::cout << data.bottom("score", 2) << "\n";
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

### Example 4

On a ragged registry each track keeps those of the chosen states that it has.

<!-- example: scribble/reference/registry/bottom_4.cpp -->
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
  std::cout << data.bottom("score", 2) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=2
states=1 to 2
------------------------------------------------------------------------------------------------------------------------
track  | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
score  | Series | 2      | [1, 1]
visits | Series | 1      | [20]
========================================================================================================================
```
<!-- /example -->

### Example 5

An error: the track must exist.

<!-- example: scribble/reference/registry/bottom_5.cpp -->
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
    std::cout << data.bottom("height", 2) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "bottom: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
bottom: Registry::bottom: unknown track 'height'
```
<!-- /example -->

### Example 6

An error: the count cannot be negative.

<!-- example: scribble/reference/registry/bottom_6.cpp -->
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
    std::cout << data.bottom("score", -1) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "bottom: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
bottom: Registry::bottom: n must be >= 0
```
<!-- /example -->

### Example 7

An error: a registry declared without a value cannot be used.

<!-- example: scribble/reference/registry/bottom_7.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;

int main() {
  const Registry data;
  try {
    std::cout << data.bottom("score", 2) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "bottom: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
bottom: Registry::bottom: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`top`](top.md): the other end
- [`sort`](sort.md): order the whole registry
- [`head`](head.md): the first states

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="bfill.html">
    <span class="label">Previous</span>
    <span class="title">bfill</span>
  </a>
  <a class="next-link" href="bucketize.html">
    <span class="label">Next</span>
    <span class="title">bucketize</span>
  </a>
</div>
