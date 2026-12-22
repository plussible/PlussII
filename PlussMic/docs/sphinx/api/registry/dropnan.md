<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 03564d8480b6 -->

# Registry::dropnan

[Back to Registry API Reference](../../registry_api_reference)

## Signature

```cpp
pluss::scribble::Registry pluss::scribble::Registry::dropnan(pluss::msharp::RangeView::Of<std::string_view> fields = {}, bool all = false) const
pluss::scribble::Registry pluss::scribble::Registry::dropnan(const NameRange& fields, bool all = false) const  pluss::detail::with_name_span(fields, [&](auto names)  dropnan(pluss::msharp::RangeView::Of<std::string_view>(names), all); })
```

## What It Does

Removes the states where a track holds NaN, from every track at once, so the tracks stay the same length.

## Parameters

| Parameter | Meaning |
|---|---|
| `fields` | The tracks to look at; without them every track. A track that is not numbers cannot hold this value, so it never causes a drop. |
| `all` | False (default) drops a state when any of the tracks looked at holds the value; true drops it only when all of them do. |

## Returns

A new `Registry` with the states removed. The original is unchanged.

## Errors

Raises `pluss::Error` when the registry was declared without a value.

## Practical Examples

### Example 1

Drops every state where a track holds NaN.

<!-- example: scribble/reference/registry/dropnan_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"score", Slot(pluss::make_series({3.0, std::numeric_limits<double>::quiet_NaN(), 4.0, std::numeric_limits<double>::infinity()}))},
      {"visits", Slot(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  std::cout << data.dropnan() << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=2
states=3
------------------------------------------------------------------------------------------------------------------------
track  | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
score  | Series | 3      | [3, 4, inf]
visits | Series | 3      | [10, 30, 40]
========================================================================================================================
```
<!-- /example -->

### Example 2

Looks only at the tracks named.

<!-- example: scribble/reference/registry/dropnan_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"score", Slot(pluss::make_series({3.0, std::numeric_limits<double>::quiet_NaN(), 4.0, std::numeric_limits<double>::infinity()}))},
      {"visits", Slot(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  std::cout << data.dropnan(std::vector<std::string_view>{"score"}) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=2
states=3
------------------------------------------------------------------------------------------------------------------------
track  | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
score  | Series | 3      | [3, 4, inf]
visits | Series | 3      | [10, 30, 40]
========================================================================================================================
```
<!-- /example -->

### Example 3

With `all` true, a state goes only when every track looked at holds it.

<!-- example: scribble/reference/registry/dropnan_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"a", Slot(pluss::make_series({1.0, std::numeric_limits<double>::quiet_NaN(), std::numeric_limits<double>::quiet_NaN(), 4.0}))},
      {"b", Slot(pluss::make_series({5.0, std::numeric_limits<double>::quiet_NaN(), 7.0, 8.0}))},
  });
  std::cout << data.dropnan({}, true) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=2
states=3
------------------------------------------------------------------------------------------------------------------------
track | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
a     | Series | 3      | [1, NaN, 4]
b     | Series | 3      | [5, 7, 8]
========================================================================================================================
```
<!-- /example -->

### Example 4

Without `all`, a state goes when any track holds it.

<!-- example: scribble/reference/registry/dropnan_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"a", Slot(pluss::make_series({1.0, std::numeric_limits<double>::quiet_NaN(), std::numeric_limits<double>::quiet_NaN(), 4.0}))},
      {"b", Slot(pluss::make_series({5.0, std::numeric_limits<double>::quiet_NaN(), 7.0, 8.0}))},
  });
  std::cout << data.dropnan() << "\n";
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
a     | Series | 2      | [1, 4]
b     | Series | 2      | [5, 8]
========================================================================================================================
```
<!-- /example -->

### Example 5

An error: a named track must exist.

<!-- example: scribble/reference/registry/dropnan_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"score", Slot(pluss::make_series({3.0, std::numeric_limits<double>::quiet_NaN(), 4.0, std::numeric_limits<double>::infinity()}))},
      {"visits", Slot(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  try {
    std::cout << data.dropnan(std::vector<std::string_view>{"height"}) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "dropnan: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
dropnan: Registry::dropnan: unknown track 'height'
```
<!-- /example -->

### Example 6

An error: a registry declared without a value cannot be used.

<!-- example: scribble/reference/registry/dropnan_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;

int main() {
  const Registry data;
  try {
    std::cout << data.dropnan() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "dropnan: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
dropnan: Registry: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`dropnull`](dropnull.md): drop missing values
- [`fillnan`](fillnan.md): fill instead of drop

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="dropinvalid.html">
    <span class="label">Previous</span>
    <span class="title">dropinvalid</span>
  </a>
  <a class="next-link" href="dropneginf.html">
    <span class="label">Next</span>
    <span class="title">dropneginf</span>
  </a>
</div>
