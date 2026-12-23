<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: bd29511e37c9 -->

# Registry::title_

[Back to Registry API Reference](../../registry_api_reference)

## Signature

```cpp
pluss::scribble::Registry& pluss::scribble::Registry::title_(std::string title)
```

## What It Does

Sets the display title in place, like `title` but changing this registry and returning it.

## Parameters

| Parameter | Meaning |
|---|---|
| `title` | The new title. |

## Returns

A reference to this registry.

## Errors

Raises `pluss::Error` when the registry was declared without a value.

## Practical Examples

### Example 1

Set the title in place.

<!-- example: scribble/reference/registry/title__1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  auto data = Registry({
      {"score", Slot(pluss::make_series({3.0, 1.0, 4.0, 2.0}))},
      {"visits", Slot(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  data.title_("Sales");
  std::cout << data.title() << "\n";
  return 0;
}
```

Output

```text
Sales
```
<!-- /example -->

### Example 2

The call returns the registry, so it chains.

<!-- example: scribble/reference/registry/title__2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  auto data = Registry({
      {"score", Slot(pluss::make_series({3.0, 1.0, 4.0, 2.0}))},
      {"visits", Slot(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  data.title_("Sales").rename_("score", "points");
  std::cout << data.title() << "\n";
  return 0;
}
```

Output

```text
Sales
```
<!-- /example -->

### Example 3

An error: a registry declared without a value cannot be used.

<!-- example: scribble/reference/registry/title__3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;

int main() {
  Registry data;
  try {
    data.title_("x");
  } catch (const pluss::Error& e) {
    std::cout << "title_: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
title_: Registry: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`title`](title.md): a new registry instead

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="title.html">
    <span class="label">Previous</span>
    <span class="title">title</span>
  </a>
  <a class="next-link" href="tl.html">
    <span class="label">Next</span>
    <span class="title">tl</span>
  </a>
</div>
