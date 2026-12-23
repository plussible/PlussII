<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 9367ec4f5f32 -->

# Registry::extend

[Back to Registry API Reference](../../registry_api_reference)

## Signature

```cpp
pluss::scribble::Registry pluss::scribble::Registry::extend(const pluss::scribble::Registry& other, pluss::table::FrameMatchRule fields = pluss::table::FrameMatchRule::Unite, bool fresh_labels = false, bool reject_repeated_labels = false) const
```

## What It Does

Adds the states of another registry after the states of this one.

## Parameters

| Parameter | Meaning |
|---|---|
| `other` | The registry whose states are added. |
| `fields` | Which tracks the result has: `Unite` (default) every track, `Common` those both have, `KeepLeft`, `KeepRight`. |
| `fresh_labels` | True gives the result new labels in order; false (default) keeps the labels of both. |
| `reject_repeated_labels` | True raises an error when a label appears on both sides; default false. |

## Returns

A new `Registry`.

## Errors

Raises `pluss::Error` when the registry was declared without a value.

## Practical Examples

### Example 1

Put the states of one registry after the states of another.

<!-- example: scribble/reference/registry/extend_1.cpp -->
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
  const auto more = Registry({
      {"id", Slot(pluss::make_series({1.0, 2.0, 3.0, 4.0}))},
      {"city", Slot(pluss::make_note({"Accra", "Tema", "Ho", "Wa"}))},
  });
  std::cout << people.extend(more) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=2
states=8
------------------------------------------------------------------------------------------------------------------------
track | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
id    | Series | 8      | [1, 2, 3, ..., 4]
city  | Note   | 8      | [Accra, Tema, Ho, ..., Wa]
========================================================================================================================
```
<!-- /example -->

### Example 2

Tracks one side lacks are absent in that side's states, not missing.

<!-- example: scribble/reference/registry/extend_2.cpp -->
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
  std::cout << people.extend(scores) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=3
states=3 to 7
------------------------------------------------------------------------------------------------------------------------
track | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
id    | Series | 7      | [1, 2, 3, ..., 5]
city  | Note   | 4      | [Accra, Tema, Ho, Wa]
score | Series | 3      | [20, 30, 50]
========================================================================================================================
```
<!-- /example -->

### Example 3

`Common` keeps only the tracks both have.

<!-- example: scribble/reference/registry/extend_3.cpp -->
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
  std::cout << people.extend(scores, pluss::table::FrameMatchRule::Common) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=1
states=7
------------------------------------------------------------------------------------------------------------------------
track | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
id    | Series | 7      | [1, 2, 3, ..., 5]
========================================================================================================================
```
<!-- /example -->

### Example 4

`KeepLeft` keeps the left tracks.

<!-- example: scribble/reference/registry/extend_4.cpp -->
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
  std::cout << people.extend(scores, pluss::table::FrameMatchRule::KeepLeft) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=2
states=4 to 7
------------------------------------------------------------------------------------------------------------------------
track | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
id    | Series | 7      | [1, 2, 3, ..., 5]
city  | Note   | 4      | [Accra, Tema, Ho, Wa]
========================================================================================================================
```
<!-- /example -->

### Example 5

`KeepRight` keeps the right tracks.

<!-- example: scribble/reference/registry/extend_5.cpp -->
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
  std::cout << people.extend(scores, pluss::table::FrameMatchRule::KeepRight) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=2
states=3 to 7
------------------------------------------------------------------------------------------------------------------------
track | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
id    | Series | 7      | [1, 2, 3, ..., 5]
score | Series | 3      | [20, 30, 50]
========================================================================================================================
```
<!-- /example -->

### Example 6

`fresh_labels` renumbers the labels of the result.

<!-- example: scribble/reference/registry/extend_6.cpp -->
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
  const auto more = Registry({
      {"id", Slot(pluss::make_series({1.0, 2.0, 3.0, 4.0}))},
      {"city", Slot(pluss::make_note({"Accra", "Tema", "Ho", "Wa"}))},
  });
  std::cout << people.extend(more, pluss::table::FrameMatchRule::Unite, true) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=2
states=8
------------------------------------------------------------------------------------------------------------------------
track | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
id    | Series | 8      | [1, 2, 3, ..., 4]
city  | Note   | 8      | [Accra, Tema, Ho, ..., Wa]
========================================================================================================================
```
<!-- /example -->

### Example 7

Labelled registries: a label on both sides is kept by default.

<!-- example: scribble/reference/registry/extend_7.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto left = Registry({{"v", Slot(pluss::make_series({1.0, 2.0}))}}).labels().set(pluss::make_note({"a", "b"}));
  const auto right = Registry({{"v", Slot(pluss::make_series({3.0, 4.0}))}}).labels().set(pluss::make_note({"b", "c"}));
  std::cout << left.extend(right) << "\n";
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
v     | Series | 4      | [1, 2, 3, 4]
========================================================================================================================
```
<!-- /example -->

### Example 8

An error: with `reject_repeated_labels`, a label on both sides is refused.

<!-- example: scribble/reference/registry/extend_8.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto left = Registry({{"v", Slot(pluss::make_series({1.0, 2.0}))}}).labels().set(pluss::make_note({"a", "b"}));
  const auto right = Registry({{"v", Slot(pluss::make_series({3.0, 4.0}))}}).labels().set(pluss::make_note({"b", "c"}));
  try {
    std::cout << left.extend(right, pluss::table::FrameMatchRule::Unite, false, true) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "extend: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
extend: Registry::extend: a label appears in both registries, and reject_repeated_labels is true
```
<!-- /example -->

### Example 9

An error: a registry declared without a value cannot be used.

<!-- example: scribble/reference/registry/extend_9.cpp -->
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
    std::cout << none.extend(none) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "extend: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
extend: Registry::extend: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`join`](join.md): match states on tracks
- [`combine`](combine.md): combine by track

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="exp.html">
    <span class="label">Previous</span>
    <span class="title">exp</span>
  </a>
  <a class="next-link" href="factor.html">
    <span class="label">Next</span>
    <span class="title">factor</span>
  </a>
</div>
