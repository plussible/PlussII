<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: b6d6ee4c526b -->

# Axel::map_registries

[Back to Axel API Reference](../../axel_api_reference)

## Signature

```cpp
pluss::scribble::Axel pluss::scribble::Axel::map_registries(const std::function<pluss::scribble::Registry(const pluss::scribble::Registry&)>& fn) const
```

## What It Does

Applies a function to each registry and collects the results into a new axel, keeping the depth labels. It is the general tool for a change that the named methods do not cover.

## Parameters

| Parameter | Meaning |
|---|---|
| `fn` | Called once per registry, in depth order, with a `const Registry&`; returns the new `Registry`. |

## Returns

An `Axel` of the returned registries.

## Errors

Raises `pluss::Error` when the function is empty, and when the axel was declared without a value. Errors raised by the function are passed on.

## Practical Examples

### Example 1

Keep one track of each registry.

<!-- example: scribble/reference/axel/map_registries_1.cpp -->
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
  std::cout << data.map_registries([](const Registry& c) { return c.tracks({"score"}); }) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
Axel
------------------------------------------------------------------------------------------------------------------------
fact             | value
------------------------------------------------------------------------------------------------------------------------
depth            | 2 registries
fields           | 1 each
states per field | 3 each
field names      | the same in every registry
ptypes           | Series × 2
depth labels     | none
========================================================================================================================
```
<!-- /example -->

### Example 2

Return a changed registry, here the first two states.

<!-- example: scribble/reference/axel/map_registries_2.cpp -->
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
  std::cout << data.map_registries([](const Registry& c) { return c.head(2); }) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
Axel
------------------------------------------------------------------------------------------------------------------------
fact             | value
------------------------------------------------------------------------------------------------------------------------
depth            | 2 registries
fields           | 2 each
states per field | 2 each
field names      | the same in every registry
ptypes           | Series × 4
depth labels     | none
========================================================================================================================
```
<!-- /example -->

### Example 3

Depth labels are kept.

<!-- example: scribble/reference/axel/map_registries_3.cpp -->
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
      Registry({{"score", Slot(pluss::make_series({5.0, 5.0, 9.0}))}, {"visits", Slot(pluss::make_series({70.0, 80.0, 90.0}))}}),
  },
      Slot(pluss::make_note({"mon", "tue", "wed"})));
  std::cout << data.map_registries([](const Registry& c) { return c.head(1); }).label().values() << "\n";
  return 0;
}
```

Output

```text
0  mon
1  tue
2  wed
ptype: Note
```
<!-- /example -->

### Example 4

An error: an empty function.

<!-- example: scribble/reference/axel/map_registries_4.cpp -->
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
  try {
    std::cout << data.map_registries(std::function<Registry(const Registry&)>{}) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "map_registries: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
map_registries: Axel::map_registries: fn is empty. Pass a function here, such as a lambda: [](const auto& x) { return ...; }.
```
<!-- /example -->

### Example 5

An error: an axel declared without a value cannot be used.

<!-- example: scribble/reference/axel/map_registries_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;
using pluss::scribble::Registry;

int main() {
  const Axel data;
  try {
    std::cout << data.map_registries([](const Registry& c) { return c; }) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "map_registries: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
map_registries: Axel: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`map`](map.md): change every value
- [`flow`](flow.md): a function of the whole axel
- [`aggregate_depth`](aggregate_depth.md): combine the registries into one

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="map.html">
    <span class="label">Previous</span>
    <span class="title">map</span>
  </a>
  <a class="next-link" href="max_depth.html">
    <span class="label">Next</span>
    <span class="title">max_depth</span>
  </a>
</div>
