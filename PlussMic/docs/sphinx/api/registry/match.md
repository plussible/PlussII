<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: f43865ed452f -->

# Registry::match

[Back to Registry API Reference](../../registry_api_reference)

## Signature

```cpp
FrameMatch pluss::scribble::Registry::match(const pluss::scribble::Registry& other, const pluss::table::FrameMatchOptions& options = {}) const
```

## What It Does

Brings two registries onto one set of tracks, so they can be compared or combined track by track. Neither registry is changed.

## Parameters

| Parameter | Meaning |
|---|---|
| `other` | The registry to match with. |
| `options` | Which tracks and states are kept. |

### Match options tracks

| Track | Type | Default | Effect and when to change it |
|---|---|---|---|
| `cases` | ``pluss::table::FrameMatchRule`` | `Unite` | Which states are kept: `Unite` all, `Common` those both have, `KeepLeft`, `KeepRight`. |
| `features` | ``pluss::table::FrameMatchRule`` | `Unite` | Which tracks are kept, by the same rules. |
| `repeated_cases` | ``pluss::table::RepeatedCaseRule`` | `PairInOrder` | What to do with a state label that repeats: `PairInOrder` pairs repeats in order, `Reject` raises an error. |

## Returns

A `RegistryFrameMatch`: the matched `left` and `right` registries.

## Errors

Raises `pluss::Error` when the registry was declared without a value.

## Practical Examples

### Example 1

Both registries brought onto the same tracks, in the same order.

<!-- example: scribble/reference/registry/match_1.cpp -->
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
  const auto other = Registry({
      {"city", Slot(pluss::make_note({"Ho", "Accra"}))},
      {"id", Slot(pluss::make_series({3.0, 1.0}))},
  });
  const auto matched = people.match(other);
  std::cout << matched.left << "\n" << matched.right << "\n";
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
id    | Series | 4      | [1, 2, 3, 4]
city  | Note   | 4      | [Accra, Tema, Ho, Wa]
========================================================================================================================

========================================================================================================================
scribble::Registry  tracks=2
states=2
------------------------------------------------------------------------------------------------------------------------
track | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
id    | Series | 2      | [3, 1]
city  | Note   | 2      | [Ho, Accra]
========================================================================================================================
```
<!-- /example -->

### Example 2

`Common` keeps only tracks both have.

<!-- example: scribble/reference/registry/match_2.cpp -->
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
  pluss::table::FrameMatchOptions options;
  options.features = pluss::table::FrameMatchRule::Common;
  const auto matched = people.match(scores, options);
  std::cout << matched.left << "\n" << matched.right << "\n";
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
id    | Series | 4      | [1, 2, 3, 4]
========================================================================================================================

========================================================================================================================
scribble::Registry  tracks=1
states=3
------------------------------------------------------------------------------------------------------------------------
track | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
id    | Series | 3      | [2, 3, 5]
========================================================================================================================
```
<!-- /example -->

### Example 3

`Unite` keeps every track; a track one side lacks is absent there.

<!-- example: scribble/reference/registry/match_3.cpp -->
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
  const auto matched = people.match(scores);
  std::cout << matched.left << "\n" << matched.right << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=3
states=0 to 4
------------------------------------------------------------------------------------------------------------------------
track | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
id    | Series | 4      | [1, 2, 3, 4]
city  | Note   | 4      | [Accra, Tema, Ho, Wa]
score | Empty  | 0      | []
========================================================================================================================

========================================================================================================================
scribble::Registry  tracks=3
states=0 to 3
------------------------------------------------------------------------------------------------------------------------
track | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
id    | Series | 3      | [2, 3, 5]
city  | Empty  | 0      | []
score | Series | 3      | [20, 30, 50]
========================================================================================================================
```
<!-- /example -->

### Example 4

`KeepLeft` keeps the left tracks only.

<!-- example: scribble/reference/registry/match_4.cpp -->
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
  pluss::table::FrameMatchOptions options;
  options.features = pluss::table::FrameMatchRule::KeepLeft;
  const auto matched = people.match(scores, options);
  std::cout << matched.left << "\n" << matched.right << "\n";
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
id    | Series | 4      | [1, 2, 3, 4]
city  | Note   | 4      | [Accra, Tema, Ho, Wa]
========================================================================================================================

========================================================================================================================
scribble::Registry  tracks=2
states=0 to 3
------------------------------------------------------------------------------------------------------------------------
track | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
id    | Series | 3      | [2, 3, 5]
city  | Empty  | 0      | []
========================================================================================================================
```
<!-- /example -->

### Example 5

`KeepRight` keeps the right tracks only.

<!-- example: scribble/reference/registry/match_5.cpp -->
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
  pluss::table::FrameMatchOptions options;
  options.features = pluss::table::FrameMatchRule::KeepRight;
  const auto matched = people.match(scores, options);
  std::cout << matched.left << "\n" << matched.right << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=2
states=0 to 4
------------------------------------------------------------------------------------------------------------------------
track | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
id    | Series | 4      | [1, 2, 3, 4]
score | Empty  | 0      | []
========================================================================================================================

========================================================================================================================
scribble::Registry  tracks=2
states=3
------------------------------------------------------------------------------------------------------------------------
track | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
id    | Series | 3      | [2, 3, 5]
score | Series | 3      | [20, 30, 50]
========================================================================================================================
```
<!-- /example -->

### Example 6

An error: a registry declared without a value cannot be used.

<!-- example: scribble/reference/registry/match_6.cpp -->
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
    const auto matched = none.match(none);
    std::cout << matched.left << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "match: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
match: Registry::match: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`conform`](conform.md): order the tracks like another registry
- [`compare`](compare.md): show the differences

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="mask.html">
    <span class="label">Previous</span>
    <span class="title">mask</span>
  </a>
  <a class="next-link" href="match_keys.html">
    <span class="label">Next</span>
    <span class="title">match_keys</span>
  </a>
</div>
