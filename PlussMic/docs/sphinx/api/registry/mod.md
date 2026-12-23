<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 99e05af264ed -->

# Registry::mod

[Back to Registry API Reference](../../registry_api_reference)

## Signature

```cpp
pluss::scribble::Registry pluss::scribble::Registry::mod(const pluss::scribble::Registry& other) const
pluss::scribble::Registry pluss::scribble::Registry::mod(const pluss::scribble::Registry& other, const pluss::mic::Policy::Ragged& policy) const
pluss::scribble::Registry pluss::scribble::Registry::mod(const pluss::scribble::Registry& other, const pluss::mic::Policy::Ragged& policy, const pluss::scribble::Policy::Kinds& kinds) const
pluss::scribble::Registry pluss::scribble::Registry::mod(double other) const
pluss::scribble::Registry pluss::scribble::Registry::mod(double other, const pluss::scribble::Policy::Kinds& kinds) const
```

## What It Does

The remainder of every track and a number, or of every track and the matching track of another registry. Each track is worked on its own; a track that is not numbers is an error.

## Parameters

| Parameter | Meaning |
|---|---|
| `other` | A number, used with every value; or a registry with the same tracks, used state by state. |
| `policy` | How a ragged registry is lined up with the other. Without one, states line up from the head and a state the other side lacks is left out. Its tracks are listed on [`Registry::add`](add.md). |

## Returns

A new `Registry`. The original is unchanged.

## Errors

Raises `pluss::Error` when the policy cannot be applied to the lengths given (`Exact` or `absent = Error` with unequal lengths, `Label` without labels, `Anchor`, `ForwardFill`, `BackwardFill` or `Interpolate` for a pair), and when either registry was declared without a value. Tracks that are not numbers, and tracks only one side has, are kept as they are.

## Practical Examples

### Example 1

With a number, every value of every track is taken modulo it.

<!-- example: scribble/reference/registry/mod_1.cpp -->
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
  std::cout << data.mod(2.0) << "\n";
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
score  | Series | 4      | [1, 1, 0, 0]
visits | Series | 4      | [0, 0, 0, 0]
========================================================================================================================
```
<!-- /example -->

### Example 2

Another registry with the same tracks works on matching states.

<!-- example: scribble/reference/registry/mod_2.cpp -->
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
  const auto other = Registry({
      {"score", Slot(pluss::make_series({1.0, 1.0, 1.0, 1.0}))},
      {"visits", Slot(pluss::make_series({1.0, 2.0, 3.0, 4.0}))},
  });
  std::cout << data.mod(other) << "\n";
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
score  | Series | 4      | [0, 0, 0, 0]
visits | Series | 4      | [0, 0, 0, 0]
========================================================================================================================
```
<!-- /example -->

### Example 3

A shorter registry: states that the other side lacks are left out of the result by default.

<!-- example: scribble/reference/registry/mod_3.cpp -->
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
  const auto other = Registry({
      {"score", Slot(pluss::make_series({1.0, 1.0, 1.0}))},
      {"visits", Slot(pluss::make_series({1.0, 2.0, 3.0}))},
  });
  std::cout << data.mod(other) << "\n";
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
score  | Series | 3      | [0, 0, 0]
visits | Series | 3      | [0, 0, 0]
========================================================================================================================
```
<!-- /example -->

### Example 4

A policy pads the states the other side lacks with missing values, so the result keeps its length.

<!-- example: scribble/reference/registry/mod_4.cpp -->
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
  const auto other = Registry({
      {"score", Slot(pluss::make_series({1.0, 1.0, 1.0}))},
      {"visits", Slot(pluss::make_series({1.0, 2.0, 3.0}))},
  });
  pluss::mic::Policy::Ragged policy;
  policy.absent = pluss::mic::Policy::Absent::Null;
  std::cout << data.mod(other, policy) << "\n";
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
score  | Series | 4      | [0, 0, 0, NULL]
visits | Series | 4      | [0, 0, 0, NULL]
========================================================================================================================
```
<!-- /example -->

### Example 5

Or keeps only the states both sides have.

<!-- example: scribble/reference/registry/mod_5.cpp -->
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
  const auto other = Registry({
      {"score", Slot(pluss::make_series({1.0, 1.0, 1.0}))},
      {"visits", Slot(pluss::make_series({1.0, 2.0, 3.0}))},
  });
  pluss::mic::Policy::Ragged policy;
  policy.domain = pluss::mic::Policy::Domain::Shortest;
  std::cout << data.mod(other, policy) << "\n";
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
score  | Series | 3      | [0, 0, 0]
visits | Series | 3      | [0, 0, 0]
========================================================================================================================
```
<!-- /example -->

### Example 6

A track only one side has is kept as it is.

<!-- example: scribble/reference/registry/mod_6.cpp -->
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
  const auto other = Registry({
      {"height", Slot(pluss::make_series({1.0, 2.0, 3.0, 4.0}))},
  });
  std::cout << data.mod(other) << "\n";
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
score  | Series | 4      | [3, 1, 4, 2]
visits | Series | 4      | [10, 20, 30, 40]
height | Series | 4      | [1, 2, 3, 4]
========================================================================================================================
```
<!-- /example -->

### Example 7

A track that is not numbers passes through unchanged.

<!-- example: scribble/reference/registry/mod_7.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"city", Slot(pluss::make_note({"Accra", "Tema", "Ho"}))},
      {"rank", Slot(pluss::make_series({1.0, 2.0, 3.0}))},
  });
  std::cout << data.mod(2.0) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=2
states=3
------------------------------------------------------------------------------------------------------------------------
track | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
city  | Note   | 3      | [Accra, Tema, Ho]
rank  | Series | 3      | [1, 0, 1]
========================================================================================================================
```
<!-- /example -->

### Example 8

An error: with `Exact`, registries of different lengths are refused.

<!-- example: scribble/reference/registry/mod_8.cpp -->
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
  const auto other = Registry({
      {"score", Slot(pluss::make_series({1.0, 1.0, 1.0}))},
      {"visits", Slot(pluss::make_series({1.0, 2.0, 3.0}))},
  });
  pluss::mic::Policy::Ragged policy;
  policy.domain = pluss::mic::Policy::Domain::Exact;
  try {
    std::cout << data.mod(other, policy) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "mod: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
mod: Registry::mod: the slots have different lengths (4 and 3)
```
<!-- /example -->

### Example 9

An error: a registry declared without a value cannot be used.

<!-- example: scribble/reference/registry/mod_9.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;

int main() {
  const Registry data;
  try {
    std::cout << data.mod(2.0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "mod: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
mod: Registry::mod: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`rmod`](rmod.md): the number on the left

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="minstate.html">
    <span class="label">Previous</span>
    <span class="title">minstate</span>
  </a>
  <a class="next-link" href="mode.html">
    <span class="label">Next</span>
    <span class="title">mode</span>
  </a>
</div>
