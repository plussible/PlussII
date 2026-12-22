<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 0ae71ee86720 -->

# Registry::dropnull

[Back to Registry API Reference](../../registry_api_reference)

## Signature

```cpp
pluss::scribble::Registry pluss::scribble::Registry::dropnull(pluss::msharp::RangeView::Of<std::string_view> fields = {}, bool all = false) const
pluss::scribble::Registry pluss::scribble::Registry::dropnull(const NameRange& fields, bool all = false) const  pluss::detail::with_name_span(fields, [&](auto names)  dropnull(pluss::msharp::RangeView::Of<std::string_view>(names), all); })
} pluss::scribble::Registry pluss::scribble::Registry::dropnull(const pluss::table::DataFrame::DropOptions& options) const
```

## What It Does

Removes the states where a track holds a missing value, from every track at once, so the tracks stay the same length.

## Parameters

| Parameter | Meaning |
|---|---|
| `fields` | The tracks to look at; without them every track. |
| `all` | False (default) drops a state when any of the tracks looked at holds the value; true drops it only when all of them do. |
| `options` | The same choices as one value: `features` (the tracks), `all`, `axis` and `threshold` (the number of present values a state needs; default off). |

## Returns

A new `Registry` with the states removed. The original is unchanged.

## Errors

Raises `pluss::Error` when the registry was declared without a value.

## Practical Examples

### Example 1

Drops every state where a track holds a missing value.

<!-- example: scribble/reference/registry/dropnull_1.cpp -->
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
  std::cout << data.dropnull() << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  fields=2
states=3
------------------------------------------------------------------------------------------------------------------------
field  | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
score  | Series | 3      | [3, 4, 2]
visits | Series | 3      | [10, 30, 40]
========================================================================================================================
```
<!-- /example -->

### Example 2

Looks only at the tracks named.

<!-- example: scribble/reference/registry/dropnull_2.cpp -->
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
  std::cout << data.dropnull(std::vector<std::string_view>{"score"}) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  fields=2
states=3
------------------------------------------------------------------------------------------------------------------------
field  | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
score  | Series | 3      | [3, 4, 2]
visits | Series | 3      | [10, 30, 40]
========================================================================================================================
```
<!-- /example -->

### Example 3

With `all` true, a state goes only when every track looked at holds it.

<!-- example: scribble/reference/registry/dropnull_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"a", Slot(pluss::make_series({1.0, 2.0, 3.0, 4.0}), pluss::make_series({true, false, false, true}))},
      {"b", Slot(pluss::make_series({5.0, 6.0, 7.0, 8.0}), pluss::make_series({true, false, true, true}))},
  });
  std::cout << data.dropnull({}, true) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  fields=2
states=3
------------------------------------------------------------------------------------------------------------------------
field | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
a     | Series | 3      | [1, NULL, 4]
b     | Series | 3      | [5, 7, 8]
========================================================================================================================
```
<!-- /example -->

### Example 4

Without `all`, a state goes when any track holds it.

<!-- example: scribble/reference/registry/dropnull_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"a", Slot(pluss::make_series({1.0, 2.0, 3.0, 4.0}), pluss::make_series({true, false, false, true}))},
      {"b", Slot(pluss::make_series({5.0, 6.0, 7.0, 8.0}), pluss::make_series({true, false, true, true}))},
  });
  std::cout << data.dropnull() << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  fields=2
states=2
------------------------------------------------------------------------------------------------------------------------
field | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
a     | Series | 2      | [1, 4]
b     | Series | 2      | [5, 8]
========================================================================================================================
```
<!-- /example -->

### Example 5

An error: a named track must exist.

<!-- example: scribble/reference/registry/dropnull_5.cpp -->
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
  try {
    std::cout << data.dropnull(std::vector<std::string_view>{"height"}) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "dropnull: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
dropnull: Registry::dropnull: unknown track 'height'
```
<!-- /example -->

### Example 6

Drop options as one value: `threshold` keeps states with at least that many present values.

<!-- example: scribble/reference/registry/dropnull_6.cpp -->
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
  pluss::table::DataFrame::DropOptions options;
  options.threshold = 2;
  std::cout << data.dropnull(options) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  fields=2
states=3
------------------------------------------------------------------------------------------------------------------------
field  | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
score  | Series | 3      | [3, 4, 2]
visits | Series | 3      | [10, 30, 40]
========================================================================================================================
```
<!-- /example -->

### Example 7

An error: a registry declared without a value cannot be used.

<!-- example: scribble/reference/registry/dropnull_7.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;

int main() {
  const Registry data;
  try {
    std::cout << data.dropnull() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "dropnull: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
dropnull: Registry: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`fillnull`](fillnull.md): fill instead of drop
- [`shownull`](shownull.md): show the states

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="dropneginf.html">
    <span class="label">Previous</span>
    <span class="title">dropneginf</span>
  </a>
  <a class="next-link" href="dropposinf.html">
    <span class="label">Next</span>
    <span class="title">dropposinf</span>
  </a>
</div>
