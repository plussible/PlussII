<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: ab65deb80720 -->

# Atlas::flow

[Back to Atlas API Reference](../../atlas_api_reference)

## Signature

```cpp
pluss::table::Atlas pluss::table::Atlas::flow(const std::function<pluss::table::Atlas(const pluss::table::Atlas&)>& fn) const
```

## What It Does

Hands the whole atlas to a function and returns what the function returns. It lets a chain of calls continue through a step written as a function.

## Parameters

| Parameter | Meaning |
|---|---|
| `fn` | Called once with the atlas; returns an `Atlas`. |

## Returns

The `Atlas` the function returns.

## Errors

Raises `pluss::Error` when the function is empty or returns an undefined atlas.

## Practical Examples

### Example 1

A step that keeps the first frame.

<!-- example: table/reference/atlas/flow_1.cpp -->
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
  std::cout << data.flow([](const Atlas& a) { return a.head(1); }) << "\n";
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
depth         | 1 frames
cases         | 3 each
features      | 2 each
feature names | the same in every frame
ptypes        | Series × 2
depth labels  | none
========================================================================================================================
```
<!-- /example -->

### Example 2

The function can be named, so the chain reads in order.

<!-- example: table/reference/atlas/flow_2.cpp -->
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
  const auto first_only = [](const Atlas& a) { return a.head(1); };
  std::cout << data.flow(first_only).flow([](const Atlas& a) { return a.features({"score"}); }) << "\n";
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
depth         | 1 frames
cases         | 3 each
features      | 1 each
feature names | the same in every frame
ptypes        | Series × 1
depth labels  | none
========================================================================================================================
```
<!-- /example -->

### Example 3

The input is passed unchanged.

<!-- example: table/reference/atlas/flow_3.cpp -->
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
  std::cout << data.flow([](const Atlas& a) { return a; }).depth() << "\n";
  return 0;
}
```

Output

```text
2
```
<!-- /example -->

### Example 4

An error: an empty function.

<!-- example: table/reference/atlas/flow_4.cpp -->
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
    std::cout << data.flow(std::function<Atlas(const Atlas&)>{}) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "flow: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
flow: Atlas::flow: callback is empty. Pass a function here, such as a lambda: [](const auto& x) { return ...; }.
```
<!-- /example -->

### Example 5

An error: a function that returns an undefined atlas.

<!-- example: table/reference/atlas/flow_5.cpp -->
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
    std::cout << data.flow([](const Atlas&) { return Atlas(); }) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "flow: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
flow: Atlas::flow: callback returned an undefined Atlas
```
<!-- /example -->

## See Also

- [`map_frames`](map_frames.md): work frame by frame
- [`aggregate_depth`](aggregate_depth.md): combine frames

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="fillposinf.html">
    <span class="label">Previous</span>
    <span class="title">fillposinf</span>
  </a>
  <a class="next-link" href="frame.html">
    <span class="label">Next</span>
    <span class="title">frame</span>
  </a>
</div>
