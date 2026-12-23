<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: f59eeefb7dc5 -->

# Registry::sort

[Back to Registry API Reference](../../registry_api_reference)

## Signature

```cpp
pluss::scribble::RegistrySortBuilder pluss::scribble::Registry::sort(bool ascending = true, bool nulls_last = true) const
pluss::scribble::RegistrySortBuilder pluss::scribble::Registry::sort(const pluss::mic::Policy::Ragged& policy, bool ascending = true, bool nulls_last = true) const
pluss::scribble::RegistrySortBuilder pluss::scribble::Registry::sort(const pluss::mic::Policy::Ragged& policy, const Policy::Kinds& kinds, bool ascending = true, bool nulls_last = true) const
pluss::scribble::Registry pluss::scribble::Registry::sort(std::string_view field, bool ascending = true) const
pluss::scribble::Registry pluss::scribble::Registry::sort(const char* field, bool ascending = true) const
pluss::scribble::Registry pluss::scribble::Registry::sort(std::initializer_list<std::string_view> fields, std::initializer_list<bool> ascending) const
```

## What It Does

Orders the states of every track together by the values of one or more tracks. Rows stay whole. Use the builder from `sort()` for steps; `arrange` takes the same choices in one call.

## Parameters

| Parameter | Meaning |
|---|---|
| `by_field, fields` | The track, or tracks, to sort by, most important first. |
| `ascending` | True (default) sorts smallest first; false largest first. With several tracks, one flag for each. |
| `nulls_last` | In the builder forms: true (default) puts missing values after the others, false before. |
| `policy` | A ragged policy for tracks of different lengths. |

## Returns

A new `Registry` for the direct forms; a builder for `sort()` and the policy forms, whose `yield` gives the `Registry`, `order` the positions, and `head` and `tail` the first or last states.

## Errors

Raises `pluss::Error` when the registry was declared without a value.

## Practical Examples

Every overload and option below appears in at least one example:

- Direct sort, both directions
- Several tracks with flags
- Builder steps: by, then, asc, desc, order, yield, head, nulls
- An unknown track and an undefined registry

### Example 1

Sort every track by one track, smallest first. Ties keep their order.

<!-- example: scribble/reference/registry/sort_1.cpp -->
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
  std::cout << data.sort("score") << "\n";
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
score  | Series | 4      | [1, 1, 3, 4]
visits | Series | 4      | [20, 40, 10, 30]
========================================================================================================================
```
<!-- /example -->

### Example 2

Largest first.

<!-- example: scribble/reference/registry/sort_2.cpp -->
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
  std::cout << data.sort("score", false) << "\n";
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
score  | Series | 4      | [4, 3, 1, 1]
visits | Series | 4      | [30, 10, 20, 40]
========================================================================================================================
```
<!-- /example -->

### Example 3

Several tracks, each with its own direction.

<!-- example: scribble/reference/registry/sort_3.cpp -->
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
  std::cout << data.sort({"score", "visits"}, {true, false}) << "\n";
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
score  | Series | 4      | [1, 1, 3, 4]
visits | Series | 4      | [40, 20, 10, 30]
========================================================================================================================
```
<!-- /example -->

### Example 4

The builder: choose the tracks and direction step by step, then take the result.

<!-- example: scribble/reference/registry/sort_4.cpp -->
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
  std::cout << data.sort().by("score").desc().yield() << "\n";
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
score  | Series | 4      | [4, 3, 1, 1]
visits | Series | 4      | [30, 10, 20, 40]
========================================================================================================================
```
<!-- /example -->

### Example 5

A second track breaks ties.

<!-- example: scribble/reference/registry/sort_5.cpp -->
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
  std::cout << data.sort().by("score").then("visits").desc().yield() << "\n";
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
score  | Series | 4      | [1, 1, 3, 4]
visits | Series | 4      | [40, 20, 10, 30]
========================================================================================================================
```
<!-- /example -->

### Example 6

The positions of the sorted order, instead of the data.

<!-- example: scribble/reference/registry/sort_6.cpp -->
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
  std::cout << data.sort().by("score").order() << "\n";
  return 0;
}
```

Output

```text
0  1
1  3
2  0
3  2
ptype: Series
```
<!-- /example -->

### Example 7

Only the first few states of the order.

<!-- example: scribble/reference/registry/sort_7.cpp -->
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
  std::cout << data.sort().by("score").head(2) << "\n";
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
score  | Series | 2      | [1, 1]
visits | Series | 2      | [20, 40]
========================================================================================================================
```
<!-- /example -->

### Example 8

With `nulls_last` false, missing values go first (the default is last).

<!-- example: scribble/reference/registry/sort_8.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"x", Slot(pluss::make_series({3.0, 9.0, 1.0, 2.0}), pluss::make_series({true, false, true, true}))},
      {"y", Slot(pluss::make_series({1.0, 2.0, 3.0, 4.0}))},
  });
  std::cout << data.sort(true, false).by("x").yield() << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=2
states=4
------------------------------------------------------------------------------------------------------------------------
track | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
x     | Series | 4      | [NULL, 1, 2, 3]
y     | Series | 4      | [2, 3, 4, 1]
========================================================================================================================
```
<!-- /example -->

### Example 9

An error: the track must exist.

<!-- example: scribble/reference/registry/sort_9.cpp -->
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
    std::cout << data.sort("height") << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "sort: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
sort: Registry::sort().yield: unknown track 'height'
```
<!-- /example -->

### Example 10

An error: a registry declared without a value cannot be used.

<!-- example: scribble/reference/registry/sort_10.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;

int main() {
  const Registry data;
  try {
    std::cout << data.sort("score") << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "sort: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
sort: Registry: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`arrange`](arrange.md): sort in one call
- [`rank`](rank.md): positions as numbers
- [`top`](top.md): the largest states

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="slice.html">
    <span class="label">Previous</span>
    <span class="title">slice</span>
  </a>
  <a class="next-link" href="split.html">
    <span class="label">Next</span>
    <span class="title">split</span>
  </a>
</div>
