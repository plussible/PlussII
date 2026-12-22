<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: dd38b27b6972 -->

# Atlas::map_frames

[Back to Atlas API Reference](../../atlas_api_reference)

## Signature

```cpp
pluss::table::Atlas pluss::table::Atlas::map_frames(const std::function<pluss::table::DataFrame(const pluss::table::DataFrame&)>& fn) const
```

## What It Does

Applies a function to each frame and collects the results into a new atlas, keeping the depth labels. It is the general tool for a change that the named methods do not cover.

## Parameters

| Parameter | Meaning |
|---|---|
| `fn` | Called once per frame, in depth order, with a `const DataFrame&`; returns the new `DataFrame`. |

## Returns

An `Atlas` of the returned frames.

## Errors

Raises `pluss::Error` when the function is empty, and when the atlas was declared without a value. Errors raised by the function are passed on.

## Practical Examples

### Example 1

Keep one feature of each frame.

<!-- example: table/reference/atlas/map_frames_1.cpp -->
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
  std::cout << data.map_frames([](const DataFrame& c) { return c.features({"score"}); }) << "\n";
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
features      | 1 each
feature names | the same in every frame
ptypes        | Series × 2
depth labels  | none
========================================================================================================================
```
<!-- /example -->

### Example 2

Return a changed frame, here the first two cases.

<!-- example: table/reference/atlas/map_frames_2.cpp -->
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
  std::cout << data.map_frames([](const DataFrame& c) { return c.head(2); }) << "\n";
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
cases         | 2 each
features      | 2 each
feature names | the same in every frame
ptypes        | Series × 4
depth labels  | none
========================================================================================================================
```
<!-- /example -->

### Example 3

Depth labels are kept.

<!-- example: table/reference/atlas/map_frames_3.cpp -->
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
  std::cout << data.map_frames([](const DataFrame& c) { return c.head(1); }).label().values() << "\n";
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

<!-- example: table/reference/atlas/map_frames_4.cpp -->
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
    std::cout << data.map_frames(std::function<DataFrame(const DataFrame&)>{}) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "map_frames: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
map_frames: Atlas::map_frames: mapper function is empty. Pass a function here, such as a lambda: [](const auto& x) { return ...; }.
```
<!-- /example -->

### Example 5

An error: an atlas declared without a value cannot be used.

<!-- example: table/reference/atlas/map_frames_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::table::Atlas;
using pluss::table::DataFrame;

int main() {
  const Atlas data;
  try {
    std::cout << data.map_frames([](const DataFrame& c) { return c; }) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "map_frames: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
map_frames: Atlas: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`map`](map.md): change every value
- [`flow`](flow.md): a function of the whole atlas
- [`aggregate_depth`](aggregate_depth.md): combine the frames into one

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="map.html">
    <span class="label">Previous</span>
    <span class="title">map</span>
  </a>
  <a class="next-link" href="mean_depth.html">
    <span class="label">Next</span>
    <span class="title">mean_depth</span>
  </a>
</div>
