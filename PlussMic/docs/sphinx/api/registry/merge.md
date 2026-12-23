<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: d562f61aefcd -->

# Registry::merge

[Back to Registry API Reference](../../registry_api_reference)

## Signature

```cpp
pluss::scribble::Registry pluss::scribble::Registry::merge(const pluss::scribble::Registry& other, std::string_view on, std::string_view how = "inner") const
```

## What It Does

Joins two registries on one track that has the same name in both. A short form of `join`.

## Parameters

| Parameter | Meaning |
|---|---|
| `other` | The right-hand registry. |
| `on` | The track, present in both registries. |
| `how` | `inner` (default), `left`, `right` or `outer`. |

## Returns

A new `Registry`.

## Errors

Raises `pluss::Error` when the registry was declared without a value.

## Practical Examples

### Example 1

Inner by default: the states both have.

<!-- example: scribble/reference/registry/merge_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto people = Registry({
      {"id", Slot(pluss::make_series({1.0, 2.0, 3.0, 4.0}))},
      {"city", Slot(pluss::make_note({"Accra", "Tema", "Ho", "Wa"}))},
  });
  const auto scores = Registry({
      {"id", Slot(pluss::make_series({2.0, 3.0, 5.0}))},
      {"score", Slot(pluss::make_series({20.0, 30.0, 50.0}))},
  });
  std::cout << people.merge(scores, "id") << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=3
states=2
------------------------------------------------------------------------------------------------------------------------
track | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
id    | Series | 2      | [2, 3]
city  | Note   | 2      | [Tema, Ho]
score | Series | 2      | [20, 30]
========================================================================================================================
```
<!-- /example -->

### Example 2

`left` keeps every left state.

<!-- example: scribble/reference/registry/merge_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto people = Registry({
      {"id", Slot(pluss::make_series({1.0, 2.0, 3.0, 4.0}))},
      {"city", Slot(pluss::make_note({"Accra", "Tema", "Ho", "Wa"}))},
  });
  const auto scores = Registry({
      {"id", Slot(pluss::make_series({2.0, 3.0, 5.0}))},
      {"score", Slot(pluss::make_series({20.0, 30.0, 50.0}))},
  });
  std::cout << people.merge(scores, "id", "left") << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=3
states=4
------------------------------------------------------------------------------------------------------------------------
track | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
id    | Series | 4      | [1, 2, 3, 4]
city  | Note   | 4      | [Accra, Tema, Ho, Wa]
score | Series | 4      | [NULL, 20, 30, NULL]
========================================================================================================================
```
<!-- /example -->

### Example 3

`right` keeps every right state.

<!-- example: scribble/reference/registry/merge_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto people = Registry({
      {"id", Slot(pluss::make_series({1.0, 2.0, 3.0, 4.0}))},
      {"city", Slot(pluss::make_note({"Accra", "Tema", "Ho", "Wa"}))},
  });
  const auto scores = Registry({
      {"id", Slot(pluss::make_series({2.0, 3.0, 5.0}))},
      {"score", Slot(pluss::make_series({20.0, 30.0, 50.0}))},
  });
  std::cout << people.merge(scores, "id", "right") << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=4
states=3
------------------------------------------------------------------------------------------------------------------------
track    | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
id       | Series | 3      | [2, 3, NULL]
city     | Note   | 3      | [Tema, Ho, NULL]
id_right | Series | 3      | [2, 3, 5]
score    | Series | 3      | [20, 30, 50]
========================================================================================================================
```
<!-- /example -->

### Example 4

`outer` keeps every state of both.

<!-- example: scribble/reference/registry/merge_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto people = Registry({
      {"id", Slot(pluss::make_series({1.0, 2.0, 3.0, 4.0}))},
      {"city", Slot(pluss::make_note({"Accra", "Tema", "Ho", "Wa"}))},
  });
  const auto scores = Registry({
      {"id", Slot(pluss::make_series({2.0, 3.0, 5.0}))},
      {"score", Slot(pluss::make_series({20.0, 30.0, 50.0}))},
  });
  std::cout << people.merge(scores, "id", "outer") << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=4
states=5
------------------------------------------------------------------------------------------------------------------------
track    | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
id       | Series | 5      | [1, 2, 3, ..., NULL]
city     | Note   | 5      | [Accra, Tema, Ho, ..., NULL]
id_right | Series | 5      | [NULL, 2, 3, ..., 5]
score    | Series | 5      | [NULL, 20, 30, ..., 50]
========================================================================================================================
```
<!-- /example -->

### Example 5

An error: the track must exist in both registries.

<!-- example: scribble/reference/registry/merge_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto people = Registry({
      {"id", Slot(pluss::make_series({1.0, 2.0, 3.0, 4.0}))},
      {"city", Slot(pluss::make_note({"Accra", "Tema", "Ho", "Wa"}))},
  });
  const auto scores = Registry({
      {"id", Slot(pluss::make_series({2.0, 3.0, 5.0}))},
      {"score", Slot(pluss::make_series({20.0, 30.0, 50.0}))},
  });
  try {
    std::cout << people.merge(scores, "height") << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "merge: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
merge: Registry::merge: left registry has no track 'height'
```
<!-- /example -->

### Example 6

An error: the way must be one that is known.

<!-- example: scribble/reference/registry/merge_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto people = Registry({
      {"id", Slot(pluss::make_series({1.0, 2.0, 3.0, 4.0}))},
      {"city", Slot(pluss::make_note({"Accra", "Tema", "Ho", "Wa"}))},
  });
  const auto scores = Registry({
      {"id", Slot(pluss::make_series({2.0, 3.0, 5.0}))},
      {"score", Slot(pluss::make_series({20.0, 30.0, 50.0}))},
  });
  try {
    std::cout << people.merge(scores, "id", "sideways") << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "merge: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
merge: Registry::merge: how must be inner, left, right or outer, got 'sideways'
```
<!-- /example -->

### Example 7

An error: a registry declared without a value cannot be used.

<!-- example: scribble/reference/registry/merge_7.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto people = Registry({
      {"id", Slot(pluss::make_series({1.0, 2.0, 3.0, 4.0}))},
      {"city", Slot(pluss::make_note({"Accra", "Tema", "Ho", "Wa"}))},
  });
  const auto scores = Registry({
      {"id", Slot(pluss::make_series({2.0, 3.0, 5.0}))},
      {"score", Slot(pluss::make_series({20.0, 30.0, 50.0}))},
  });
  Registry none;
  try {
    std::cout << none.merge(none, "id") << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "merge: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
merge: Registry::merge: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`join`](join.md): several tracks and a contract
- [`unify`](unify.md): tracks with different names

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="median.html">
    <span class="label">Previous</span>
    <span class="title">median</span>
  </a>
  <a class="next-link" href="min.html">
    <span class="label">Next</span>
    <span class="title">min</span>
  </a>
</div>
