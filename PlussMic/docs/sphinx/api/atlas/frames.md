<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: d6a2f54c05db -->

# Atlas::frames

[Back to Atlas API Reference](../../atlas_api_reference)

## Signature

```cpp
const std::vector<pluss::table::DataFrame>& pluss::table::Atlas::frames() const
```

## What It Does

Gives all the frames of the stack, in depth order, as a vector. Use it to loop over the stack with ordinary C++.

## Parameters

None.

## Returns

A `const std::vector<DataFrame>&` that stays valid while the atlas is alive.

## Errors

Raises `pluss::Error` when the atlas was declared without a value.

## Practical Examples

### Example 1

Loop over every frame.

<!-- example: table/reference/atlas/frames_1.cpp -->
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
  for (const auto& frame : data.frames()) {
    std::cout << frame.nfeatures() << " features, " << frame.ncases() << " cases\n";
  }
  return 0;
}
```

Output

```text
2 features, 3 cases
2 features, 3 cases
```
<!-- /example -->

### Example 2

The count is the depth.

<!-- example: table/reference/atlas/frames_2.cpp -->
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
  std::cout << data.frames().size() << "\n";
  return 0;
}
```

Output

```text
2
```
<!-- /example -->

### Example 3

An atlas with no frames gives an empty vector.

<!-- example: table/reference/atlas/frames_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::table::Atlas;
using pluss::table::DataFrame;

int main() {
  const auto data = Atlas(std::vector<DataFrame>{});
  std::cout << std::boolalpha << (data.frames().empty()) << "\n";
  return 0;
}
```

Output

```text
true
```
<!-- /example -->

### Example 4

An error: an atlas declared without a value cannot be used.

<!-- example: table/reference/atlas/frames_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::table::Atlas;

int main() {
  const Atlas data;
  try {
    std::cout << data.frames().size() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "frames: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
frames: Atlas: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`frame`](frame.md): one frame
- [`map_frames`](map_frames.md): change every frame

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="frame.html">
    <span class="label">Previous</span>
    <span class="title">frame</span>
  </a>
  <a class="next-link" href="head.html">
    <span class="label">Next</span>
    <span class="title">head</span>
  </a>
</div>
