<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: c775f1dc90ed -->

# Registry::fieldaxis

[Back to Registry API Reference](../../registry_api_reference)

## Signature

```cpp
RegistryFieldAxisAccessor pluss::scribble::Registry::fieldaxis() const
```

## What It Does

Starts a selection of tracks by their name or kind. The selections (`like`, `match`, `prefix`, `suffix`, `series`, `note`, `timeline`, `duration`) are listed in the accessor's own reference.

## Parameters

None.

## Returns

A `RegistryFieldAxisAccessor`.

## Errors

Raises `pluss::Error` when the registry was declared without a value.

## Practical Examples

### Example 1

The accessor works on the names and kinds of tracks.

<!-- example: scribble/reference/registry/fieldaxis_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"user_id", Slot(pluss::make_series({1.0}))},
      {"score", Slot(pluss::make_series({2.0}))},
  });
  const auto picked = data.fieldaxis().prefix("user");
  for (const auto& field : picked.tracks()) std::cout << field << " ";
  std::cout << "\n";
  return 0;
}
```

Output

```text
user_id 
```
<!-- /example -->

### Example 2

Choose tracks by the kind of value they hold.

<!-- example: scribble/reference/registry/fieldaxis_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"city", Slot(pluss::make_note({" Accra ", "tema"}))},
      {"v", Slot(pluss::make_series({1.0, 2.0}))},
  });
  const auto picked = data.fieldaxis().note();
  for (const auto& field : picked.tracks()) std::cout << field << " ";
  std::cout << "\n";
  return 0;
}
```

Output

```text
city 
```
<!-- /example -->

### Example 3

An error: a registry declared without a value cannot be used.

<!-- example: scribble/reference/registry/fieldaxis_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;

int main() {
  Registry none;
  try {
    const auto picked = none.fieldaxis().like("a");
  for (const auto& field : picked.tracks()) std::cout << field << " ";
  std::cout << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "fieldaxis: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
fieldaxis: Registry::fieldaxis: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`tracks`](tracks.md): select tracks by name

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="ffill.html">
    <span class="label">Previous</span>
    <span class="title">ffill</span>
  </a>
  <a class="next-link" href="fillabsent.html">
    <span class="label">Next</span>
    <span class="title">fillabsent</span>
  </a>
</div>
