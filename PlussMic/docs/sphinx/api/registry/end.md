<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 60f7519b3236 -->

# Registry::end

[Back to Registry API Reference](../../registry_api_reference)

## Signature

```cpp
const_iterator pluss::scribble::Registry::end() const
```

## What It Does

Marks the end of the walk over the track names started by `begin`.

## Parameters

None.

## Returns

A constant iterator one past the last name.

## Errors

Raises `pluss::Error` when the registry was declared without a value.

## Practical Examples

### Example 1

The walk ends after the last track.

<!-- example: scribble/reference/registry/end_1.cpp -->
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
  std::size_t count = 0;
  for (auto it = data.begin(); it != data.end(); ++it) ++count;
  std::cout << count << "\n";
  return 0;
}
```

Output

```text
2
```
<!-- /example -->

### Example 2

An empty registry begins at its end.

<!-- example: scribble/reference/registry/end_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry(std::vector<std::pair<std::string, Slot>>{});
  std::cout << std::boolalpha << (data.begin() == data.end()) << "\n";
  return 0;
}
```

Output

```text
true
```
<!-- /example -->

### Example 3

An error: a registry declared without a value cannot be used.

<!-- example: scribble/reference/registry/end_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;

int main() {
  const Registry data;
  try {
    std::cout << (data.begin() == data.end()) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "end: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
end: Registry: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`begin`](begin.md): the start

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="encode.html">
    <span class="label">Previous</span>
    <span class="title">encode</span>
  </a>
  <a class="next-link" href="eq.html">
    <span class="label">Next</span>
    <span class="title">eq</span>
  </a>
</div>
