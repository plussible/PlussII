<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: b8a731cbef52 -->

# Registry::contains_all

[Back to Registry API Reference](../../registry_api_reference)

## Signature

```cpp
bool pluss::scribble::Registry::contains_all(std::span<const std::string_view> keys) const
bool pluss::scribble::Registry::contains_all(std::initializer_list<std::string_view> keys) const
bool pluss::scribble::Registry::contains_all(const NameRange& keys) const  pluss::detail::with_name_span(keys, [&](auto names)  contains_all(names); })
```

## What It Does

Tells whether every name in a list is a track of the registry. Use `contains` for one name and `contains_any` when one match is enough.

## Parameters

| Parameter | Meaning |
|---|---|
| `keys` | The names to look for. |

## Returns

A `bool`.

## Errors

Raises `pluss::Error` when the registry was declared without a value.

## Practical Examples

### Example 1

Every name is a track.

<!-- example: scribble/reference/registry/contains_all_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"a", Slot(pluss::make_series({1.0}))},
      {"b", Slot(pluss::make_series({2.0}))},
  });
  std::cout << std::boolalpha << data.contains_all({"a", "b"}) << "\n";
  return 0;
}
```

Output

```text
true
```
<!-- /example -->

### Example 2

One name is missing.

<!-- example: scribble/reference/registry/contains_all_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"a", Slot(pluss::make_series({1.0}))},
      {"b", Slot(pluss::make_series({2.0}))},
  });
  std::cout << std::boolalpha << data.contains_all({"a", "z"}) << "\n";
  return 0;
}
```

Output

```text
false
```
<!-- /example -->

### Example 3

A list of names held in a vector.

<!-- example: scribble/reference/registry/contains_all_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"a", Slot(pluss::make_series({1.0}))},
      {"b", Slot(pluss::make_series({2.0}))},
  });
  const std::vector<std::string_view> names = {"a", "b"};
  std::cout << std::boolalpha << data.contains_all(names) << "\n";
  return 0;
}
```

Output

```text
true
```
<!-- /example -->

### Example 4

An empty list is always contained.

<!-- example: scribble/reference/registry/contains_all_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"a", Slot(pluss::make_series({1.0}))},
  });
  std::cout << std::boolalpha << data.contains_all({}) << "\n";
  return 0;
}
```

Output

```text
true
```
<!-- /example -->

### Example 5

An error: a registry declared without a value cannot be used.

<!-- example: scribble/reference/registry/contains_all_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;

int main() {
  Registry none;
  try {
    std::cout << std::boolalpha << none.contains_all({"a"}) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "contains_all: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
contains_all: Registry: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`contains`](contains.md): one name
- [`contains_any`](contains_any.md): at least one name
- [`tracks`](tracks.md): the names of the tracks

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="contains.html">
    <span class="label">Previous</span>
    <span class="title">contains</span>
  </a>
  <a class="next-link" href="contains_any.html">
    <span class="label">Next</span>
    <span class="title">contains_any</span>
  </a>
</div>
