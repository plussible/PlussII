<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: a822256c5876 -->

# Registry::contains_any

[Back to Registry API Reference](../../registry_api_reference)

## Signature

```cpp
} bool pluss::scribble::Registry::contains_any(std::span<const std::string_view> keys) const
bool pluss::scribble::Registry::contains_any(std::initializer_list<std::string_view> keys) const
bool pluss::scribble::Registry::contains_any(const NameRange& keys) const  pluss::detail::with_name_span(keys, [&](auto names)  contains_any(names); })
```

## What It Does

Tells whether at least one name in a list is a track of the registry. Use `contains` for one name and `contains_all` when every name must be there.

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

One name is a track.

<!-- example: scribble/reference/registry/contains_any_1.cpp -->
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
  std::cout << std::boolalpha << data.contains_any({"z", "b"}) << "\n";
  return 0;
}
```

Output

```text
true
```
<!-- /example -->

### Example 2

No name is a track.

<!-- example: scribble/reference/registry/contains_any_2.cpp -->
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
  std::cout << std::boolalpha << data.contains_any({"y", "z"}) << "\n";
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

<!-- example: scribble/reference/registry/contains_any_3.cpp -->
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
  const std::vector<std::string_view> names = {"y", "a"};
  std::cout << std::boolalpha << data.contains_any(names) << "\n";
  return 0;
}
```

Output

```text
true
```
<!-- /example -->

### Example 4

An empty list matches nothing.

<!-- example: scribble/reference/registry/contains_any_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"a", Slot(pluss::make_series({1.0}))},
  });
  std::cout << std::boolalpha << data.contains_any({}) << "\n";
  return 0;
}
```

Output

```text
false
```
<!-- /example -->

### Example 5

An error: a registry declared without a value cannot be used.

<!-- example: scribble/reference/registry/contains_any_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;

int main() {
  Registry none;
  try {
    std::cout << std::boolalpha << none.contains_any({"a"}) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "contains_any: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
contains_any: Registry: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`contains`](contains.md): one name
- [`contains_all`](contains_all.md): every name
- [`tracks`](tracks.md): the names of the tracks

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="contains_all.html">
    <span class="label">Previous</span>
    <span class="title">contains_all</span>
  </a>
  <a class="next-link" href="contingency.html">
    <span class="label">Next</span>
    <span class="title">contingency</span>
  </a>
</div>
