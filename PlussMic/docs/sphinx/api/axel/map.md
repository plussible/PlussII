<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: a37f73d8ae7a -->

# Axel::map

[Back to Axel API Reference](../../axel_api_reference)

## Signature

```cpp
pluss::scribble::Axel pluss::scribble::Axel::map(const std::function<pluss::scribble::SlotValue(const pluss::scribble::SlotValue&)>& fn) const
```

## What It Does

Applies a function to the value of every track of every registry and gathers the results into a new axel of the same depth. The function receives a `SlotValue` and returns the replacement.

## Parameters

| Parameter | Meaning |
|---|---|
| `fn` | Called once for every track of every registry with its `SlotValue`; returns the replacement value. |

## Returns

An `Axel` with the same depth and labels, holding the returned values.

## Errors

Raises `pluss::Error` when the function is empty, and when the axel was declared without a value. Errors raised by the function are passed on.

## Practical Examples

### Example 1

Double every number.

<!-- example: scribble/reference/axel/map_1.cpp -->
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
  const auto twice = [](const pluss::scribble::SlotValue& value) {
    return pluss::scribble::SlotValue(value.as_series() * 2.0);
  };
  std::cout << data.map(twice) << "\n";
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
states per field | 3 each
field names      | the same in every registry
ptypes           | Series × 4
depth labels     | none
========================================================================================================================
```
<!-- /example -->

### Example 2

The depth labels are kept.

<!-- example: scribble/reference/axel/map_2.cpp -->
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
  const auto twice = [](const pluss::scribble::SlotValue& value) {
    return pluss::scribble::SlotValue(value.as_series() * 2.0);
  };
  std::cout << data.map(twice).label().values() << "\n";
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

### Example 3

The function is applied to every track, so it must accept all of them; here a function that reads numbers meets a text track.

<!-- example: scribble/reference/axel/map_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;
using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Axel({
      Registry({{"city", Slot(pluss::make_note({"Accra", "Tema"}))}}),
  });
  const auto twice = [](const pluss::scribble::SlotValue& value) {
    return pluss::scribble::SlotValue(value.as_series() * 2.0);
  };
  try {
    std::cout << data.map(twice) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "map: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
map: SlotValue: the cell holds Note, not Series
```
<!-- /example -->

### Example 4

An error: an empty function.

<!-- example: scribble/reference/axel/map_4.cpp -->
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
    std::cout << data.map(std::function<pluss::scribble::SlotValue(const pluss::scribble::SlotValue&)>{}) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "map: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
map: Axel::map: callback is empty. Pass a function here, such as a lambda: [](const auto& x) { return ...; }.
```
<!-- /example -->

### Example 5

An error: an axel declared without a value cannot be used.

<!-- example: scribble/reference/axel/map_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;

int main() {
  const Axel data;
  const auto twice = [](const pluss::scribble::SlotValue& value) {
    return pluss::scribble::SlotValue(value.as_series() * 2.0);
  };
  try {
    std::cout << data.map(twice) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "map: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
map: Axel: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`map_registries`](map_registries.md): work registry by registry
- [`flow`](flow.md): a function of the whole axel

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="loc.html">
    <span class="label">Previous</span>
    <span class="title">loc</span>
  </a>
  <a class="next-link" href="map_registries.html">
    <span class="label">Next</span>
    <span class="title">map_registries</span>
  </a>
</div>
