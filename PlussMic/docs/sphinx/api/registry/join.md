<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 9b8b316f1979 -->

# Registry::join

[Back to Registry API Reference](../../registry_api_reference)

## Signature

```cpp
pluss::scribble::Registry pluss::scribble::Registry::join(const pluss::scribble::Registry& other, std::string collision_suffix = "_right") const
pluss::scribble::Registry pluss::scribble::Registry::join(const pluss::scribble::Registry& other, const pluss::kindle::CatalogJoinSpec& spec, const pluss::kindle::CatalogJoinOptions& options = {}) const
```

## What It Does

Puts two registries together. With no tracks they sit side by side; with tracks, states are matched on the track values and the `how` of the spec decides which states are kept. Every record is kept and counted: a state with no partner gets missing values rather than disappearing.

## Parameters

| Parameter | Meaning |
|---|---|
| `other` | The right-hand registry. |
| `collision_suffix` | For the no-track form: added to a right track whose name the left registry has; default `_right`. |
| `spec` | Which tracks, which states to keep, the contract and the suffix. |
| `options` | How tracks of different lengths are treated, and whether same-named track columns are merged. |

### Join spec and options tracks

| Track | Type | Default | Effect and when to change it |
|---|---|---|---|
| `how` | ``pluss::relational::JoinHow`` | `Inner` | Which states are kept. `Inner` only states with a partner; `Left` every left state; `Right` every right state; `Outer` every state of both; `Cross` every left state with every right state; `LeftOnly` the left states with no partner; `RightOnly` the right states with no partner. |
| `left_keys` | ``std::vector<std::string>`` | `{}` | The tracks of the left registry that are compared. Without tracks the registries are placed side by side. |
| `right_keys` | ``std::vector<std::string>`` | `{}` | The tracks of the right registry compared with the left tracks, in the same order. |
| `validate` | ``std::optional<pluss::relational::RelationshipCardinality>`` | `none` | A contract the tracks must meet: `OneToOne`, `OneToMany`, `ManyToOne` or `ManyToMany`. A join that contradicts it raises an error; without it nothing is checked. |
| `right_suffix` | ``std::string`` | `"_right"` | Added to a right track whose name the left registry already has, so no track is lost. |
| `ragged` | ``pluss::mic::Policy::Ragged`` | `the relational defaults` | How tracks of different lengths are treated: every record is kept and a state with no partner gets missing values. The domain, alignment and loss tracks are explained under `Registry::add`. |
| `coalesce_keys` | ``bool`` | `true` | A left track and its right partner with the same name become one track, but only when the result cannot hold right-only states, so no value is lost. False keeps both. |

## Returns

A new `Registry`. For counts of what the join kept and lost, use `join_detailed`.

## Errors

Raises `pluss::Error` when a named track does not exist, when the number of left and right tracks differs, when a contract in `validate` is broken, or when a registry was declared without a value.

## Practical Examples

### Example 1

Without tracks the two registries sit side by side; a clashing name gets the suffix.

<!-- example: scribble/reference/registry/join_1.cpp -->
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
  std::cout << people.join(scores) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=4
states=3 to 4
------------------------------------------------------------------------------------------------------------------------
track    | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
id       | Series | 4      | [1, 2, 3, 4]
city     | Note   | 4      | [Accra, Tema, Ho, Wa]
id_right | Series | 3      | [2, 3, 5]
score    | Series | 3      | [20, 30, 50]
========================================================================================================================
```
<!-- /example -->

### Example 2

Choose the suffix.

<!-- example: scribble/reference/registry/join_2.cpp -->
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
  std::cout << people.join(scores, "_scores") << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=4
states=3 to 4
------------------------------------------------------------------------------------------------------------------------
track     | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
id        | Series | 4      | [1, 2, 3, 4]
city      | Note   | 4      | [Accra, Tema, Ho, Wa]
id_scores | Series | 3      | [2, 3, 5]
score     | Series | 3      | [20, 30, 50]
========================================================================================================================
```
<!-- /example -->

### Example 3

Join on a track: only the states both have.

<!-- example: scribble/reference/registry/join_3.cpp -->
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
  pluss::kindle::CatalogJoinSpec spec;
  spec.left_keys = {"id"};
  spec.right_keys = {"id"};
  std::cout << people.join(scores, spec) << "\n";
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

### Example 4

`Left` keeps every left state; states with no partner get missing values.

<!-- example: scribble/reference/registry/join_4.cpp -->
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
  pluss::kindle::CatalogJoinSpec spec;
  spec.left_keys = {"id"};
  spec.right_keys = {"id"};
  spec.how = pluss::relational::JoinHow::Left;
  std::cout << people.join(scores, spec) << "\n";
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

### Example 5

`Right` keeps every right state.

<!-- example: scribble/reference/registry/join_5.cpp -->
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
  pluss::kindle::CatalogJoinSpec spec;
  spec.left_keys = {"id"};
  spec.right_keys = {"id"};
  spec.how = pluss::relational::JoinHow::Right;
  std::cout << people.join(scores, spec) << "\n";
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

### Example 6

`Outer` keeps every state of both.

<!-- example: scribble/reference/registry/join_6.cpp -->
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
  pluss::kindle::CatalogJoinSpec spec;
  spec.left_keys = {"id"};
  spec.right_keys = {"id"};
  spec.how = pluss::relational::JoinHow::Outer;
  std::cout << people.join(scores, spec) << "\n";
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

### Example 7

`Cross` pairs every left state with every right state.

<!-- example: scribble/reference/registry/join_7.cpp -->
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
      {"score", Slot(pluss::make_series({20.0, 30.0}))},
  });
  pluss::kindle::CatalogJoinSpec spec;
  spec.how = pluss::relational::JoinHow::Cross;
  std::cout << people.join(scores, spec) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=3
states=8
------------------------------------------------------------------------------------------------------------------------
track | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
id    | Series | 8      | [1, 1, 2, ..., 4]
city  | Note   | 8      | [Accra, Accra, Tema, ..., Wa]
score | Series | 8      | [20, 30, 20, ..., 30]
========================================================================================================================
```
<!-- /example -->

### Example 8

`LeftOnly` keeps the left states that have no partner.

<!-- example: scribble/reference/registry/join_8.cpp -->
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
  pluss::kindle::CatalogJoinSpec spec;
  spec.left_keys = {"id"};
  spec.right_keys = {"id"};
  spec.how = pluss::relational::JoinHow::LeftOnly;
  std::cout << people.join(scores, spec) << "\n";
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
id    | Series | 2      | [1, 4]
city  | Note   | 2      | [Accra, Wa]
score | Null   | 2      | [NULL, NULL]
========================================================================================================================
```
<!-- /example -->

### Example 9

`RightOnly` keeps the right states that have no partner.

<!-- example: scribble/reference/registry/join_9.cpp -->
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
  pluss::kindle::CatalogJoinSpec spec;
  spec.left_keys = {"id"};
  spec.right_keys = {"id"};
  spec.how = pluss::relational::JoinHow::RightOnly;
  std::cout << people.join(scores, spec) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=4
states=1
------------------------------------------------------------------------------------------------------------------------
track    | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
id       | Null   | 1      | [NULL]
city     | Null   | 1      | [NULL]
id_right | Series | 1      | [5]
score    | Series | 1      | [50]
========================================================================================================================
```
<!-- /example -->

### Example 10

A suffix for a clashing name that is not a track.

<!-- example: scribble/reference/registry/join_10.cpp -->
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
      {"city", Slot(pluss::make_note({"Tema", "Ho", "Kumasi"}))},
  });
  pluss::kindle::CatalogJoinSpec spec;
  spec.left_keys = {"id"};
  spec.right_keys = {"id"};
  std::cout << people.join(scores, spec) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=3
states=2
------------------------------------------------------------------------------------------------------------------------
track      | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
id         | Series | 2      | [2, 3]
city       | Note   | 2      | [Tema, Ho]
city_right | Note   | 2      | [Tema, Ho]
========================================================================================================================
```
<!-- /example -->

### Example 11

Keep both track columns instead of merging them.

<!-- example: scribble/reference/registry/join_11.cpp -->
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
  pluss::kindle::CatalogJoinSpec spec;
  spec.left_keys = {"id"};
  spec.right_keys = {"id"};
  pluss::kindle::CatalogJoinOptions options;
  options.coalesce_keys = false;
  std::cout << people.join(scores, spec, options) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=4
states=2
------------------------------------------------------------------------------------------------------------------------
track    | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
id       | Series | 2      | [2, 3]
city     | Note   | 2      | [Tema, Ho]
id_right | Series | 2      | [2, 3]
score    | Series | 2      | [20, 30]
========================================================================================================================
```
<!-- /example -->

### Example 12

A contract: one left state for each right state. Met here, so the join runs.

<!-- example: scribble/reference/registry/join_12.cpp -->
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
  pluss::kindle::CatalogJoinSpec spec;
  spec.left_keys = {"id"};
  spec.right_keys = {"id"};
  spec.validate = pluss::relational::RelationshipCardinality::OneToOne;
  std::cout << people.join(scores, spec) << "\n";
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

### Example 13

An error: a contract the tracks break is refused.

<!-- example: scribble/reference/registry/join_13.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto people = Registry({
      {"id", Slot(pluss::make_series({1.0, 1.0, 2.0}))},
      {"city", Slot(pluss::make_note({"a", "b", "c"}))},
  });
  const auto scores = Registry({
      {"id", Slot(pluss::make_series({2.0, 3.0, 5.0}))},
      {"score", Slot(pluss::make_series({20.0, 30.0, 50.0}))},
  });
  pluss::kindle::CatalogJoinSpec spec;
  spec.left_keys = {"id"};
  spec.right_keys = {"id"};
  spec.validate = pluss::relational::RelationshipCardinality::OneToOne;
  try {
    std::cout << people.join(scores, spec) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "join: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
join: Registry::join: left tracks repeat, contradicting the declared one-to-one contract
```
<!-- /example -->

### Example 14

An error: a track must exist.

<!-- example: scribble/reference/registry/join_14.cpp -->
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
  pluss::kindle::CatalogJoinSpec spec;
  spec.left_keys = {"height"};
  spec.right_keys = {"id"};
  try {
    std::cout << people.join(scores, spec) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "join: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
join: Registry::join: left registry has no track 'height'
```
<!-- /example -->

### Example 15

An error: a registry declared without a value cannot be used.

<!-- example: scribble/reference/registry/join_15.cpp -->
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
    std::cout << none.join(none) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "join: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
join: Registry::join: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`join_detailed`](join_detailed.md): the same with a report
- [`merge`](merge.md): a shorter form
- [`audit_keys`](audit_keys.md): check the tracks first

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="isposinf.html">
    <span class="label">Previous</span>
    <span class="title">isposinf</span>
  </a>
  <a class="next-link" href="join_detailed.html">
    <span class="label">Next</span>
    <span class="title">join_detailed</span>
  </a>
</div>
