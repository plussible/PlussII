<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 6c460a98bc78 -->

# Atlas::aggregate_depth

[Back to Atlas API Reference](../../atlas_api_reference)

## Signature

```cpp
pluss::table::DataFrame pluss::table::Atlas::aggregate_depth(const std::function<pluss::table::DataFrame(const std::vector<pluss::table::DataFrame>&)>& fn) const
```

## What It Does

Hands the vector of frames to a function that combines them into one frame. Use it for a reduction across depth that [`sum_depth`](sum_depth.md) and its neighbours do not cover.

## Parameters

| Parameter | Meaning |
|---|---|
| `fn` | Called once with every frame in depth order; returns the combined `DataFrame`. |

## Returns

The `DataFrame` the function returns.

## Errors

Raises `pluss::Error` when the function is empty, and when the atlas was declared without a value.

## Practical Examples

### Example 1

Keep only the last frame.

<!-- example: table/reference/atlas/aggregate_depth_1.cpp -->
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
  std::cout << data.aggregate_depth([](const std::vector<DataFrame>& all) { return all.back(); }) << "\n";
  return 0;
}
```

Output

```text
====================
     | score  visits
--------------------
0    | 2      40    
1    | 7      50    
2    | 1      60    
--------------------
[3 cs x 2 feat]
```
<!-- /example -->

### Example 2

Count the frames in a one-case frame.

<!-- example: table/reference/atlas/aggregate_depth_2.cpp -->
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
  std::cout << data.aggregate_depth([](const std::vector<DataFrame>& all) { return DataFrame({{"depth", Shelf(pluss::make_series({static_cast<double>(all.size())}))}}); }) << "\n";
  return 0;
}
```

Output

```text
============
     | depth
------------
0    | 2    
------------
[1 cs x 1 feat]
```
<!-- /example -->

### Example 3

The function sees every frame in depth order.

<!-- example: table/reference/atlas/aggregate_depth_3.cpp -->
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
  std::cout << data.aggregate_depth([](const std::vector<DataFrame>& all) { return all.front(); }) << "\n";
  return 0;
}
```

Output

```text
====================
     | score  visits
--------------------
0    | 3      10    
1    | 1      20    
2    | 4      30    
--------------------
[3 cs x 2 feat]
```
<!-- /example -->

### Example 4

An error: an empty function.

<!-- example: table/reference/atlas/aggregate_depth_4.cpp -->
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
    std::cout << data.aggregate_depth(std::function<DataFrame(const std::vector<DataFrame>&)>{}) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "aggregate_depth: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
aggregate_depth: Atlas::aggregate_depth: reducer function is empty. Pass a function here, such as a lambda: [](const auto& x) { return ...; }.
```
<!-- /example -->

### Example 5

An error: an atlas declared without a value cannot be used.

<!-- example: table/reference/atlas/aggregate_depth_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::table::Atlas;
using pluss::table::DataFrame;

int main() {
  const Atlas data;
  try {
    std::cout << data.aggregate_depth([](const std::vector<DataFrame>& all) { return all.front(); }) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "aggregate_depth: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
aggregate_depth: Atlas: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`sum_depth`](sum_depth.md): add across depth
- [`mean_depth`](mean_depth.md): average across depth
- [`map_frames`](map_frames.md): work frame by frame

<div class="pluss-inline-prev-next">
  <a class="next-link" href="align_depth.html">
    <span class="label">Next</span>
    <span class="title">align_depth</span>
  </a>
</div>
