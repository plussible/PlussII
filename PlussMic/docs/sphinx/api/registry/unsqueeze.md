<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 53f107d19f31 -->

# Registry::unsqueeze

[Back to Registry API Reference](../../registry_api_reference)

## Signature

```cpp
Axel pluss::scribble::Registry::unsqueeze() const
Axel pluss::scribble::Registry::unsqueeze(const pluss::scribble::Slot& depth_labels) const
```

## What It Does

Wraps a registry in an `Archive` of depth one. An archive is a stack of registries; this is how a registry enters one.

## Parameters

| Parameter | Meaning |
|---|---|
| `depth_labels` | One label for the depth; without it the depth is numbered. |

## Returns

An `Archive` holding this registry.

## Errors

Raises `pluss::Error` when the registry was declared without a value.

## Practical Examples

### Example 1

A registry becomes a one-depth archive.

<!-- example: scribble/reference/registry/unsqueeze_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"text", Slot(pluss::make_note({"Hello, World!", "hello again", "  Fine   day  "}))},
      {"id", Slot(pluss::make_series({1.0, 2.0, 3.0}))},
      {"other", Slot(pluss::make_note({"hello there", "again hello", "fine"}))},
  });
  const auto archive = data.unsqueeze();
  std::cout << archive.depth() << " " << archive.nfields() << "\n";
  return 0;
}
```

Output

```text
1 3
```
<!-- /example -->

### Example 2

With a label for that depth.

<!-- example: scribble/reference/registry/unsqueeze_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"text", Slot(pluss::make_note({"Hello, World!", "hello again", "  Fine   day  "}))},
      {"id", Slot(pluss::make_series({1.0, 2.0, 3.0}))},
      {"other", Slot(pluss::make_note({"hello there", "again hello", "fine"}))},
  });
  const auto archive = data.unsqueeze(Slot(pluss::make_note({"first"})));
  std::cout << archive.depth() << "\n" << archive.label().values() << "\n";
  return 0;
}
```

Output

```text
1
0  first
ptype: Note
```
<!-- /example -->

### Example 3

The registry comes back with `squeeze`.

<!-- example: scribble/reference/registry/unsqueeze_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"text", Slot(pluss::make_note({"Hello, World!", "hello again", "  Fine   day  "}))},
      {"id", Slot(pluss::make_series({1.0, 2.0, 3.0}))},
      {"other", Slot(pluss::make_note({"hello there", "again hello", "fine"}))},
  });
  const auto back = data.unsqueeze().squeeze();
  std::cout << back.nfields() << " " << back.nstate() << "\n";
  return 0;
}
```

Output

```text
3 3
```
<!-- /example -->

### Example 4

An error: the depth label must be one value.

<!-- example: scribble/reference/registry/unsqueeze_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"text", Slot(pluss::make_note({"Hello, World!", "hello again", "  Fine   day  "}))},
      {"id", Slot(pluss::make_series({1.0, 2.0, 3.0}))},
      {"other", Slot(pluss::make_note({"hello there", "again hello", "fine"}))},
  });
  try {
    const auto archive = data.unsqueeze(Slot(pluss::make_note({"a", "b"})));
    std::cout << archive.depth() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "unsqueeze: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
unsqueeze: Registry::unsqueeze: depth labels must have size 1
```
<!-- /example -->

### Example 5

An error: a registry declared without a value cannot be used.

<!-- example: scribble/reference/registry/unsqueeze_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;

int main() {
  Registry none;
  try {
    const auto archive = none.unsqueeze();
    std::cout << archive.depth() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "unsqueeze: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
unsqueeze: Registry::unsqueeze: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`stack`](stack.md): put tracks end to end

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="unique.html">
    <span class="label">Previous</span>
    <span class="title">unique</span>
  </a>
  <a class="next-link" href="unstack.html">
    <span class="label">Next</span>
    <span class="title">unstack</span>
  </a>
</div>
