<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 80289a4ec4b5 -->

# Registry::lengthen

[Back to Registry API Reference](../../registry_api_reference)

## Signature

```cpp
pluss::scribble::Registry pluss::scribble::Registry::lengthen(pluss::msharp::RangeView::Of<std::string_view> id_fields = {}, pluss::msharp::RangeView::Of<std::string_view> value_fields = {}, std::string field_name = "feature", std::string value_name = "value", bool fresh_labels = true) const
```

## What It Does

Turns tracks into states: the tracks you name as values become one `feature` track (their names) and one `value` track (their states), repeated for every state. The opposite of `pivot`.

## Parameters

| Parameter | Meaning |
|---|---|
| `id_fields` | Tracks that stay as they are, repeated for every melted track; default none. |
| `value_fields` | Tracks to melt; default every track that is not an id track. |
| `field_name` | Name of the track that holds the melted names; default `feature`. |
| `value_name` | Name of the track that holds the melted values; default `value`. |
| `fresh_labels` | True (default) numbers the result; false keeps no labels. |

## Returns

A new `Registry`.

## Errors

Raises `pluss::Error` when the registry was declared without a value.

## Practical Examples

### Example 1

Id tracks stay; every other track becomes states of a `feature` and a `value` track.

<!-- example: scribble/reference/registry/lengthen_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"id", Slot(pluss::make_note({"a", "b"}))},
      {"x", Slot(pluss::make_series({1.0, 2.0}))},
      {"y", Slot(pluss::make_series({3.0, 4.0}))},
  });
  std::cout << data.lengthen({"id"}) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=3
states=4
------------------------------------------------------------------------------------------------------------------------
track   | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
id      | Note   | 4      | [a, b, a, b]
feature | Note   | 4      | [x, x, y, y]
value   | Series | 4      | [1, 2, 3, 4]
========================================================================================================================
```
<!-- /example -->

### Example 2

Choose the tracks to melt and the names of the two new tracks.

<!-- example: scribble/reference/registry/lengthen_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"id", Slot(pluss::make_note({"a", "b"}))},
      {"x", Slot(pluss::make_series({1.0, 2.0}))},
      {"y", Slot(pluss::make_series({3.0, 4.0}))},
  });
  std::cout << data.lengthen({"id"}, {"x"}, "var", "val") << "\n";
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
id    | Note   | 2      | [a, b]
var   | Note   | 2      | [x, x]
val   | Series | 2      | [1, 2]
========================================================================================================================
```
<!-- /example -->

### Example 3

With no id tracks every track is melted.

<!-- example: scribble/reference/registry/lengthen_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"v", Slot(pluss::make_series({1.0, 5.0, 9.0, 12.0}))},
      {"w", Slot(pluss::make_series({2.0, 4.0, 6.0, 8.0}))},
  });
  std::cout << data.lengthen() << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=2
states=8
------------------------------------------------------------------------------------------------------------------------
track   | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
feature | Note   | 8      | [v, v, v, ..., w]
value   | Series | 8      | [1, 5, 9, ..., 8]
========================================================================================================================
```
<!-- /example -->

### Example 4

With `fresh_labels` the result is numbered; without it, it has no labels.

<!-- example: scribble/reference/registry/lengthen_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"v", Slot(pluss::make_series({1.0, 5.0, 9.0, 12.0}))},
      {"w", Slot(pluss::make_series({2.0, 4.0, 6.0, 8.0}))},
  });
  const auto numbered = data.lengthen({}, {}, "feature", "value", true);
  const auto plain = data.lengthen({}, {}, "feature", "value", false);
  std::cout << numbered.labels().has() << " " << plain.labels().has() << "\n";
  return 0;
}
```

Output

```text
0 1
```
<!-- /example -->

### Example 5

An error: a named track must exist.

<!-- example: scribble/reference/registry/lengthen_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"id", Slot(pluss::make_note({"a", "b"}))},
      {"x", Slot(pluss::make_series({1.0, 2.0}))},
      {"y", Slot(pluss::make_series({3.0, 4.0}))},
  });
  try {
    std::cout << data.lengthen({"height"}) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "lengthen: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
lengthen: Registry::lengthen: unknown id track 'height'
```
<!-- /example -->

### Example 6

An error: a registry declared without a value cannot be used.

<!-- example: scribble/reference/registry/lengthen_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;

int main() {
  Registry none;
  try {
    std::cout << none.lengthen() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "lengthen: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
lengthen: Registry::lengthen: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`stack`](stack.md): melt every track at once
- [`pivot`](pivot.md): the opposite

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="le.html">
    <span class="label">Previous</span>
    <span class="title">le</span>
  </a>
  <a class="next-link" href="load.html">
    <span class="label">Next</span>
    <span class="title">load</span>
  </a>
</div>
