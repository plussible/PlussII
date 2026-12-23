<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: a5a294646baf -->

# Registry::unstack

[Back to Registry API Reference](../../registry_api_reference)

## Signature

```cpp
pluss::scribble::Registry pluss::scribble::Registry::unstack(const pluss::table::DataFrame::UnstackOptions& options) const
pluss::scribble::Registry pluss::scribble::Registry::unstack(std::string_view label) const
```

## What It Does

Spreads one level of the state labels into tracks: each distinct value of the level becomes a track, and the other levels stay as labels.

## Parameters

| Parameter | Meaning |
|---|---|
| `options` | Which level, whether to drop it, the order of the new tracks and the separator. |
| `label` | Shorthand for options with only the level set. |

### Unstack options tracks

| Track | Type | Default | Effect and when to change it |
|---|---|---|---|
| `label` | ``std::string`` | `""` | The level of the labels that becomes tracks. Empty means the last level. |
| `drop` | ``bool`` | `true` | True removes that level from the labels of the result. |
| `sort` | ``bool`` | `true` | True orders the new tracks by value; false keeps first-seen order. |
| `separator` | ``std::string`` | `"_"` | Joins a value track and the level value when several value tracks exist. |

## Returns

A new `Registry`.

## Errors

Raises `pluss::Error` when the registry was declared without a value.

## Practical Examples

### Example 1

The values of one level of the labels become tracks.

<!-- example: scribble/reference/registry/unstack_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data_flat = Registry({
      {"region", Slot(pluss::make_note({"n", "n", "s", "s"}))},
      {"city", Slot(pluss::make_note({"a", "b", "a", "b"}))},
      {"v", Slot(pluss::make_series({1.0, 2.0, 3.0, 4.0}))},
  });
  const auto data = data_flat.labels().set({"region", "city"});
  std::cout << data.unstack("city") << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=2
states=2
------------------------------------------------------------------------------------------------------------------------
track | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
a     | Series | 2      | [1, 3]
b     | Series | 2      | [2, 4]
========================================================================================================================
```
<!-- /example -->

### Example 2

Use the options to choose the separator.

<!-- example: scribble/reference/registry/unstack_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data_flat = Registry({
      {"region", Slot(pluss::make_note({"n", "n", "s", "s"}))},
      {"city", Slot(pluss::make_note({"a", "b", "a", "b"}))},
      {"v", Slot(pluss::make_series({1.0, 2.0, 3.0, 4.0}))},
  });
  const auto data = data_flat.labels().set({"region", "city"});
  pluss::table::DataFrame::UnstackOptions options;
  options.label = "region";
  options.separator = "|";
  std::cout << data.unstack(options) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=2
states=2
------------------------------------------------------------------------------------------------------------------------
track | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
n     | Series | 2      | [1, 2]
s     | Series | 2      | [3, 4]
========================================================================================================================
```
<!-- /example -->

### Example 3

With `drop` false the spread level stays in the labels.

<!-- example: scribble/reference/registry/unstack_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data_flat = Registry({
      {"region", Slot(pluss::make_note({"n", "n", "s", "s"}))},
      {"city", Slot(pluss::make_note({"a", "b", "a", "b"}))},
      {"v", Slot(pluss::make_series({1.0, 2.0, 3.0, 4.0}))},
  });
  const auto data = data_flat.labels().set({"region", "city"});
  pluss::table::DataFrame::UnstackOptions options;
  options.label = "city";
  options.drop = false;
  std::cout << data.unstack(options) << "\n";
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
region | Note   | 2      | [n, s]
a      | Series | 2      | [1, 3]
b      | Series | 2      | [2, 4]
========================================================================================================================
```
<!-- /example -->

### Example 4

With `sort` false the new tracks follow the order they first appear.

<!-- example: scribble/reference/registry/unstack_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data_flat = Registry({
      {"region", Slot(pluss::make_note({"n", "n", "s", "s"}))},
      {"city", Slot(pluss::make_note({"a", "b", "a", "b"}))},
      {"v", Slot(pluss::make_series({1.0, 2.0, 3.0, 4.0}))},
  });
  const auto data = data_flat.labels().set({"region", "city"});
  pluss::table::DataFrame::UnstackOptions options;
  options.label = "city";
  options.sort = false;
  std::cout << data.unstack(options) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=2
states=2
------------------------------------------------------------------------------------------------------------------------
track | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
a     | Series | 2      | [1, 3]
b     | Series | 2      | [2, 4]
========================================================================================================================
```
<!-- /example -->

### Example 5

An error: the level must exist.

<!-- example: scribble/reference/registry/unstack_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data_flat = Registry({
      {"region", Slot(pluss::make_note({"n", "n", "s", "s"}))},
      {"city", Slot(pluss::make_note({"a", "b", "a", "b"}))},
      {"v", Slot(pluss::make_series({1.0, 2.0, 3.0, 4.0}))},
  });
  const auto data = data_flat.labels().set({"region", "city"});
  try {
    std::cout << data.unstack("zzz") << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "unstack: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
unstack: Registry::unstack: unknown level 'zzz'
```
<!-- /example -->

### Example 6

An error: a registry with no labels has nothing to spread.

<!-- example: scribble/reference/registry/unstack_6.cpp -->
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
  try {
    std::cout << data.unstack("v") << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "unstack: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
unstack: Registry::unstack: current Registry has no state labels
```
<!-- /example -->

### Example 7

An error: a registry declared without a value cannot be used.

<!-- example: scribble/reference/registry/unstack_7.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;

int main() {
  Registry none;
  try {
    std::cout << none.unstack("city") << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "unstack: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
unstack: Registry::unstack: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`labels`](labels.md): set the labels
- [`pivot`](pivot.md): spread without labels

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="unsqueeze.html">
    <span class="label">Previous</span>
    <span class="title">unsqueeze</span>
  </a>
  <a class="next-link" href="update.html">
    <span class="label">Next</span>
    <span class="title">update</span>
  </a>
</div>
