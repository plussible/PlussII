<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: f2a90b5490dd -->

# Registry::get

[Back to Registry API Reference](../../registry_api_reference)

## Signature

```cpp
} std::optional<pluss::scribble::Slot> pluss::scribble::Registry::get(std::string_view key) const
```

## What It Does

Looks a track up and gives its slot, or nothing when the track is not there.

## Parameters

| Parameter | Meaning |
|---|---|
| `field` | The name to look up. |

## Returns

A `std::optional<Stream>`: the slot, or empty.

## Errors

Raises `pluss::Error` when the registry was declared without a value.

## Practical Examples

### Example 1

A track that exists gives its stream.

<!-- example: scribble/reference/registry/get_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"score", Slot(pluss::make_series({3.0, 1.0, 4.0, 2.0}))},
      {"visits", Slot(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  std::cout << std::boolalpha << data.get("score").has_value() << "\n";
  std::cout << *data.get("score") << "\n";
  return 0;
}
```

Output

```text
true
0  3
1  1
2  4
3  2
ptype: Series
```
<!-- /example -->

### Example 2

A track that does not exist gives nothing, not an error.

<!-- example: scribble/reference/registry/get_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"score", Slot(pluss::make_series({3.0, 1.0, 4.0, 2.0}))},
      {"visits", Slot(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  std::cout << std::boolalpha << data.get("height").has_value() << "\n";
  return 0;
}
```

Output

```text
false
```
<!-- /example -->

### Example 3

An error: a registry declared without a value cannot be used.

<!-- example: scribble/reference/registry/get_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;

int main() {
  const Registry data;
  try {
    std::cout << std::boolalpha << data.get("score").has_value() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "get: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
false
```
<!-- /example -->

## See Also

- [`contains`](contains.md): only test for the track

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="ge.html">
    <span class="label">Previous</span>
    <span class="title">ge</span>
  </a>
  <a class="next-link" href="grep.html">
    <span class="label">Next</span>
    <span class="title">grep</span>
  </a>
</div>
