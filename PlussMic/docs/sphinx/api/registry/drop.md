<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: e67d1621ad06 -->

# Registry::drop

[Back to Registry API Reference](../../registry_api_reference)

## Signature

```cpp
pluss::scribble::Registry pluss::scribble::Registry::drop(std::span<const std::string_view> keys) const
pluss::scribble::Registry pluss::scribble::Registry::drop(std::initializer_list<std::string_view> keys) const
pluss::scribble::Registry pluss::scribble::Registry::drop(const std::vector<std::string>& keys) const
pluss::scribble::Registry pluss::scribble::Registry::drop(const NameRange& keys) const  pluss::detail::with_name_span(keys, [&](auto names)  drop(names); })
} pluss::scribble::Registry pluss::scribble::Registry::drop(std::string_view key) const
```

## What It Does

Removes tracks, keeping the others in their order.

## Parameters

| Parameter | Meaning |
|---|---|
| `field_name, field_names, fields` | The track, or tracks, to remove. |

## Returns

A new `Registry` without those tracks. The original is unchanged.

## Errors

Raises `pluss::Error` when the registry was declared without a value.

## Practical Examples

### Example 1

Remove one track.

<!-- example: scribble/reference/registry/drop_1.cpp -->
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
  std::cout << data.drop("score") << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=1
states=4
------------------------------------------------------------------------------------------------------------------------
track  | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
visits | Series | 4      | [10, 20, 30, 40]
========================================================================================================================
```
<!-- /example -->

### Example 2

Remove several tracks.

<!-- example: scribble/reference/registry/drop_2.cpp -->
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
  std::cout << data.drop({"score", "visits"}) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=0
states=0
------------------------------------------------------------------------------------------------------------------------
track | ptype | states | preview
------------------------------------------------------------------------------------------------------------------------
========================================================================================================================
```
<!-- /example -->

### Example 3

A vector of names works the same way.

<!-- example: scribble/reference/registry/drop_3.cpp -->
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
  const std::vector<std::string_view> gone = {"visits"};
  std::cout << data.drop(gone) << "\n";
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
score | Series | 4      | [3, 1, 4, 1]
========================================================================================================================
```
<!-- /example -->

### Example 4

A vector of strings too.

<!-- example: scribble/reference/registry/drop_4.cpp -->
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
  const std::vector<std::string> gone = {"visits"};
  std::cout << data.drop(gone) << "\n";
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
score | Series | 4      | [3, 1, 4, 1]
========================================================================================================================
```
<!-- /example -->

### Example 5

An error: every name must be a track.

<!-- example: scribble/reference/registry/drop_5.cpp -->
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
    std::cout << data.drop("height") << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "drop: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
drop: Registry::drop: unknown track 'height'
```
<!-- /example -->

### Example 6

An error: a registry declared without a value cannot be used.

<!-- example: scribble/reference/registry/drop_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;

int main() {
  const Registry data;
  try {
    std::cout << data.drop("score") << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "drop: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
drop: Registry: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`rename`](rename.md): change names

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="div.html">
    <span class="label">Previous</span>
    <span class="title">div</span>
  </a>
  <a class="next-link" href="drop_duplicates.html">
    <span class="label">Next</span>
    <span class="title">drop_duplicates</span>
  </a>
</div>
