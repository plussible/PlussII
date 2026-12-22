<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 7bcaaab4e0a3 -->

# Atlas::map

[Back to Atlas API Reference](../../atlas_api_reference)

## Signature

```cpp
pluss::table::Atlas pluss::table::Atlas::map( const std::function<pluss::table::ShelfValue(const pluss::table::ShelfValue&)>& fn) const
```

## What It Does

Applies a function to the value of every feature of every frame and gathers the results into a new atlas of the same depth. The function receives a `ShelfValue` and returns the replacement.

## Parameters

| Parameter | Meaning |
|---|---|
| `fn` | Called once for every feature of every frame with its `ShelfValue`; returns the replacement value. |

## Returns

An `Atlas` with the same depth and labels, holding the returned values.

## Errors

Raises `pluss::Error` when the function is empty, and when the atlas was declared without a value. Errors raised by the function are passed on.

## Practical Examples

### Example 1

Double every number.

<!-- example: table/reference/atlas/map_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::table::Atlas;
using pluss::table::DataFrame;
using pluss::table::Shelf;

int main() {
  const auto data = Atlas({
      DataFrame({{"score", Shelf(pluss::make_series({3.0, 1.0, 4.0}))}, {"visits", Shelf(pluss::make_series({10.0, 20.0, 30.0}))}}),
      DataFrame({{"score", Shelf(pluss::make_series({2.0, 7.0, 1.0}))}, {"visits", Shelf(pluss::make_series({40.0, 50.0, 60.0}))}}),
  });
  const auto twice = [](const pluss::table::ShelfValue& value) {
    return pluss::table::ShelfValue(value.as_series() * 2.0);
  };
  std::cout << data.map(twice) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
Atlas
------------------------------------------------------------------------------------------------------------------------
fact          | value
------------------------------------------------------------------------------------------------------------------------
depth         | 2 frames
cases         | 3 each
features      | 2 each
feature names | the same in every frame
ptypes        | Series × 4
depth labels  | none
========================================================================================================================
```
<!-- /example -->

### Example 2

The depth labels are kept.

<!-- example: table/reference/atlas/map_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::table::Atlas;
using pluss::table::DataFrame;
using pluss::table::Shelf;

int main() {
  const auto data = Atlas({
      DataFrame({{"score", Shelf(pluss::make_series({3.0, 1.0, 4.0}))}, {"visits", Shelf(pluss::make_series({10.0, 20.0, 30.0}))}}),
      DataFrame({{"score", Shelf(pluss::make_series({2.0, 7.0, 1.0}))}, {"visits", Shelf(pluss::make_series({40.0, 50.0, 60.0}))}}),
      DataFrame({{"score", Shelf(pluss::make_series({5.0, 5.0, 9.0}))}, {"visits", Shelf(pluss::make_series({70.0, 80.0, 90.0}))}}),
  },
      Shelf(pluss::make_note({"mon", "tue", "wed"})));
  const auto twice = [](const pluss::table::ShelfValue& value) {
    return pluss::table::ShelfValue(value.as_series() * 2.0);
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

The function is applied to every feature, so it must accept all of them; here a function that reads numbers meets a text feature.

<!-- example: table/reference/atlas/map_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::table::Atlas;
using pluss::table::DataFrame;
using pluss::table::Shelf;

int main() {
  const auto data = Atlas({
      DataFrame({{"city", Shelf(pluss::make_note({"Accra", "Tema"}))}}),
  });
  const auto twice = [](const pluss::table::ShelfValue& value) {
    return pluss::table::ShelfValue(value.as_series() * 2.0);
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
map: Atlas: payload is not Series
```
<!-- /example -->

### Example 4

An error: an empty function.

<!-- example: table/reference/atlas/map_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::table::Atlas;
using pluss::table::DataFrame;
using pluss::table::Shelf;

int main() {
  const auto data = Atlas({
      DataFrame({{"score", Shelf(pluss::make_series({3.0, 1.0, 4.0}))}, {"visits", Shelf(pluss::make_series({10.0, 20.0, 30.0}))}}),
      DataFrame({{"score", Shelf(pluss::make_series({2.0, 7.0, 1.0}))}, {"visits", Shelf(pluss::make_series({40.0, 50.0, 60.0}))}}),
  });
  try {
    std::cout << data.map(std::function<pluss::table::ShelfValue(const pluss::table::ShelfValue&)>{}) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "map: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
map: Atlas::map: callback is empty. Pass a function here, such as a lambda: [](const auto& x) { return ...; }.
```
<!-- /example -->

### Example 5

An error: an atlas declared without a value cannot be used.

<!-- example: table/reference/atlas/map_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::table::Atlas;

int main() {
  const Atlas data;
  const auto twice = [](const pluss::table::ShelfValue& value) {
    return pluss::table::ShelfValue(value.as_series() * 2.0);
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
map: Atlas: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`map_frames`](map_frames.md): work frame by frame
- [`flow`](flow.md): a function of the whole atlas

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="loc.html">
    <span class="label">Previous</span>
    <span class="title">loc</span>
  </a>
  <a class="next-link" href="map_frames.html">
    <span class="label">Next</span>
    <span class="title">map_frames</span>
  </a>
</div>
