<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 0c23c85fe402 -->

# Registry::shownull

[Back to Registry API Reference](../../registry_api_reference)

## Signature

```cpp
pluss::scribble::Registry pluss::scribble::Registry::shownull(pluss::kindle::Axis axis = pluss::kindle::Axis::State, bool all = false) const
```

## What It Does

Shows the states that hold a missing value, or with `Axis::Field` the tracks that hold one. A state a ragged track does not have is absent, not missing, and does not count.

## Parameters

| Parameter | Meaning |
|---|---|
| `axis` | `State` (default) selects states; `Field` selects tracks. |
| `all` | False (default) finds states or tracks with any missing value; true finds only those whose existing values are all missing. |

## Returns

A new `Registry` of the states (or tracks) that were found; empty when there are none.

## Errors

Raises `pluss::Error` when the registry was declared without a value.

## Practical Examples

### Example 1

The states that hold a missing value, with every track.

<!-- example: scribble/reference/registry/shownull_1.cpp -->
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
  std::cout << data.shownull() << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=2
states=1
------------------------------------------------------------------------------------------------------------------------
track  | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
score  | Null   | 1      | [NULL]
visits | Series | 1      | [20]
========================================================================================================================
```
<!-- /example -->

### Example 2

A registry without missing values gives no states.

<!-- example: scribble/reference/registry/shownull_2.cpp -->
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
  std::cout << data.shownull() << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=2
states=0
------------------------------------------------------------------------------------------------------------------------
track  | ptype | states | preview
------------------------------------------------------------------------------------------------------------------------
score  | Empty | 0      | []
visits | Empty | 0      | []
========================================================================================================================
```
<!-- /example -->

### Example 3

`all` true keeps only states where every track is missing.

<!-- example: scribble/reference/registry/shownull_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"a", Slot(pluss::make_series({1.0, 2.0, 3.0}), pluss::make_series({false, true, false}))},
      {"b", Slot(pluss::make_series({1.0, 2.0, 3.0}), pluss::make_series({false, false, true}))},
  });
  std::cout << data.shownull(pluss::scribble::Axis::State, true) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=2
states=1
------------------------------------------------------------------------------------------------------------------------
track | ptype | states | preview
------------------------------------------------------------------------------------------------------------------------
a     | Null  | 1      | [NULL]
b     | Null  | 1      | [NULL]
========================================================================================================================
```
<!-- /example -->

### Example 4

With `Field`, the tracks that hold a missing value.

<!-- example: scribble/reference/registry/shownull_4.cpp -->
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
  std::cout << data.shownull(pluss::scribble::Axis::Field) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=1
states=4
------------------------------------------------------------------------------------------------------------------------
track | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
score | Series | 4      | [3, NULL, 4, 2]
========================================================================================================================
```
<!-- /example -->

### Example 5

With `Field` and `all`, the tracks whose values are all missing.

<!-- example: scribble/reference/registry/shownull_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"a", Slot(pluss::make_series({1.0, 2.0, 3.0}), pluss::make_series({false, false, false}))},
      {"b", Slot(pluss::make_series({1.0, 2.0, 3.0}), pluss::make_series({true, false, true}))},
  });
  std::cout << data.shownull(pluss::scribble::Axis::Field, true) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=1
states=3
------------------------------------------------------------------------------------------------------------------------
track | ptype | states | preview
------------------------------------------------------------------------------------------------------------------------
a     | Null  | 3      | [NULL, NULL, NULL]
========================================================================================================================
```
<!-- /example -->

### Example 6

A ragged registry: a state a track does not have is absent, not missing, and is not shown.

<!-- example: scribble/reference/registry/shownull_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"score", Slot(pluss::make_series({3.0, 1.0, 4.0, 2.0}), pluss::make_series({true, false, true, true}))},
      {"visits", Slot(pluss::make_series({10.0, 20.0}))},
  });
  std::cout << data.shownull() << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=2
states=1
------------------------------------------------------------------------------------------------------------------------
track  | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
score  | Null   | 1      | [NULL]
visits | Series | 1      | [20]
========================================================================================================================
```
<!-- /example -->

### Example 7

An error: a registry declared without a value cannot be used.

<!-- example: scribble/reference/registry/shownull_7.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;

int main() {
  const Registry data;
  try {
    std::cout << data.shownull() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "shownull: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
shownull: Registry::shownull finds the states with a null across tracks of one kind each; this registry has a track of mixed kinds (use shownull(Axis::Field), or select the other tracks)
```
<!-- /example -->

## See Also

- [`dropnull`](dropnull.md): remove missing values
- [`count_kinds`](count_kinds.md): count the kinds of values

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="show.html">
    <span class="label">Previous</span>
    <span class="title">show</span>
  </a>
  <a class="next-link" href="shuffle.html">
    <span class="label">Next</span>
    <span class="title">shuffle</span>
  </a>
</div>
