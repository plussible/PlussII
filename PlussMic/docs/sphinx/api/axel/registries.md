<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: f3740bdfdc09 -->

# Axel::registries

[Back to Axel API Reference](../../axel_api_reference)

## Signature

```cpp
const std::vector<pluss::scribble::Registry>& pluss::scribble::Axel::registries() const
```

## What It Does

Gives all the registries of the stack, in depth order, as a vector. Use it to loop over the stack with ordinary C++.

## Parameters

None.

## Returns

A `const std::vector<Registry>&` that stays valid while the axel is alive.

## Errors

Raises `pluss::Error` when the axel was declared without a value.

## Practical Examples

### Example 1

Loop over every registry.

<!-- example: scribble/reference/axel/registries_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;
using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Axel({
      Registry({{"score", Slot(pluss::make_series({3.0, 1.0, 4.0}))}, {"visits", Slot(pluss::make_series({10.0, 20.0, 30.0}))}}),
      Registry({{"score", Slot(pluss::make_series({2.0, 7.0, 1.0}))}, {"visits", Slot(pluss::make_series({40.0, 50.0, 60.0}))}}),
  });
  for (const auto& registry : data.registries()) {
    std::cout << registry.nfields() << " tracks, " << registry.nstate() << " states\n";
  }
  return 0;
}
```

Output

```text
2 tracks, 3 states
2 tracks, 3 states
```
<!-- /example -->

### Example 2

The count is the depth.

<!-- example: scribble/reference/axel/registries_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;
using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Axel({
      Registry({{"score", Slot(pluss::make_series({3.0, 1.0, 4.0}))}, {"visits", Slot(pluss::make_series({10.0, 20.0, 30.0}))}}),
      Registry({{"score", Slot(pluss::make_series({2.0, 7.0, 1.0}))}, {"visits", Slot(pluss::make_series({40.0, 50.0, 60.0}))}}),
  });
  std::cout << data.registries().size() << "\n";
  return 0;
}
```

Output

```text
2
```
<!-- /example -->

### Example 3

An axel with no registries gives an empty vector.

<!-- example: scribble/reference/axel/registries_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;
using pluss::scribble::Registry;

int main() {
  const auto data = Axel(std::vector<Registry>{});
  std::cout << std::boolalpha << (data.registries().empty()) << "\n";
  return 0;
}
```

Output

```text
true
```
<!-- /example -->

### Example 4

An error: an axel declared without a value cannot be used.

<!-- example: scribble/reference/axel/registries_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;

int main() {
  const Axel data;
  try {
    std::cout << data.registries().size() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "registries: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
registries: Axel: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`registry`](registry.md): one registry
- [`map_registries`](map_registries.md): change every registry

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="nt.html">
    <span class="label">Previous</span>
    <span class="title">nt</span>
  </a>
  <a class="next-link" href="registry.html">
    <span class="label">Next</span>
    <span class="title">registry</span>
  </a>
</div>
