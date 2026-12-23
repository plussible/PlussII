<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 5bae8ea08809 -->

# Registry::unify

[Back to Registry API Reference](../../registry_api_reference)

## Signature

```cpp
pluss::scribble::Registry pluss::scribble::Registry::unify(std::string_view left_on, const pluss::scribble::Registry& right, std::string_view right_on = "", std::string_view how = "common", std::string right_suffix = "_right", std::string_view validate = "many_to_many") const
pluss::scribble::Registry pluss::scribble::Registry::unify(pluss::msharp::RangeView::Of<std::string_view> left_on, const pluss::scribble::Registry& right, pluss::msharp::RangeView::Of<std::string_view> right_on = {}, std::string_view how = "common", std::string right_suffix = "_right", std::string_view validate = "many_to_many") const
```

## What It Does

Joins two registries on tracks, with the way of joining named by text. The right tracks may have other names than the left ones.

## Parameters

| Parameter | Meaning |
|---|---|
| `left_on` | The track, or tracks, of this registry. |
| `right` | The right-hand registry. |
| `right_on` | The matching tracks of the right registry; without them, the same names. |
| `how` | `common` (default, the states both have), `keep_left`, `keep_right`, `unite` (every state), `cross`, `left_only` or `right_only`. |
| `right_suffix` | Added to a clashing right track; default `_right`. |
| `validate` | A contract on the tracks: `one_to_one`, `one_to_many`, `many_to_one` or `many_to_many` (default, no check). |

## Returns

A new `Registry`.

## Errors

Raises `pluss::Error` when the registry was declared without a value.

## Practical Examples

### Example 1

Match one track to one track.

<!-- example: scribble/reference/registry/unify_1.cpp -->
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
  std::cout << people.unify("id", scores) << "\n";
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

Tracks with different names.

<!-- example: scribble/reference/registry/unify_2.cpp -->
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
      {"person", Slot(pluss::make_series({2.0, 3.0, 5.0}))},
      {"score", Slot(pluss::make_series({20.0, 30.0, 50.0}))},
  });
  std::cout << people.unify("id", scores, "person") << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=4
states=2
------------------------------------------------------------------------------------------------------------------------
track  | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
id     | Series | 2      | [2, 3]
city   | Note   | 2      | [Tema, Ho]
person | Series | 2      | [2, 3]
score  | Series | 2      | [20, 30]
========================================================================================================================
```
<!-- /example -->

### Example 3

Several tracks at once.

<!-- example: scribble/reference/registry/unify_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto people = Registry({
      {"a", Slot(pluss::make_series({1.0, 2.0, 3.0}))},
      {"b", Slot(pluss::make_series({1.0, 1.0, 2.0}))},
      {"x", Slot(pluss::make_series({10.0, 20.0, 30.0}))},
  });
  const auto scores = Registry({
      {"a", Slot(pluss::make_series({1.0, 3.0}))},
      {"b", Slot(pluss::make_series({1.0, 2.0}))},
      {"y", Slot(pluss::make_series({5.0, 6.0}))},
  });
  const std::vector<std::string_view> on = {"a", "b"};
  std::cout << people.unify(on, scores, on) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=4
states=2
------------------------------------------------------------------------------------------------------------------------
track | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
a     | Series | 2      | [1, 3]
b     | Series | 2      | [1, 2]
x     | Series | 2      | [10, 30]
y     | Series | 2      | [5, 6]
========================================================================================================================
```
<!-- /example -->

### Example 4

`keep_left` keeps every left state.

<!-- example: scribble/reference/registry/unify_4.cpp -->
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
  std::cout << people.unify("id", scores, "id", "keep_left") << "\n";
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

`unite` keeps every state of both.

<!-- example: scribble/reference/registry/unify_5.cpp -->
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
  std::cout << people.unify("id", scores, "id", "unite") << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=3
states=5
------------------------------------------------------------------------------------------------------------------------
track | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
id    | Series | 5      | [1, 2, 3, ..., 5]
city  | Note   | 5      | [Accra, Tema, Ho, ..., NULL]
score | Series | 5      | [NULL, 20, 30, ..., 50]
========================================================================================================================
```
<!-- /example -->

### Example 6

`left_only` keeps the left states with no partner.

<!-- example: scribble/reference/registry/unify_6.cpp -->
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
  std::cout << people.unify("id", scores, "id", "left_only") << "\n";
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

### Example 7

A suffix for a clashing name.

<!-- example: scribble/reference/registry/unify_7.cpp -->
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
      {"id", Slot(pluss::make_series({2.0, 3.0}))},
      {"city", Slot(pluss::make_note({"T", "H"}))},
  });
  std::cout << people.unify("id", scores, "id", "common", "_other") << "\n";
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
city_other | Note   | 2      | [T, H]
========================================================================================================================
```
<!-- /example -->

### Example 8

A contract on the tracks: met here.

<!-- example: scribble/reference/registry/unify_8.cpp -->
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
  std::cout << people.unify("id", scores, "id", "common", "_right", "one_to_one") << "\n";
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

### Example 9

An error: the way must be one that is known.

<!-- example: scribble/reference/registry/unify_9.cpp -->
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
    std::cout << people.unify("id", scores, "id", "all") << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "unify: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
unify: Registry::unify: supported modes are 'common', 'keep_left', 'keep_right', 'unite', 'cross', 'left_only', and 'right_only'
```
<!-- /example -->

### Example 10

An error: a registry declared without a value cannot be used.

<!-- example: scribble/reference/registry/unify_10.cpp -->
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
    std::cout << none.unify("id", none) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "unify: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
unify: Registry::unify: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`join`](join.md): the same with a typed spec
- [`merge`](merge.md): one track of the same name

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="ts.html">
    <span class="label">Previous</span>
    <span class="title">ts</span>
  </a>
  <a class="next-link" href="unique.html">
    <span class="label">Next</span>
    <span class="title">unique</span>
  </a>
</div>
