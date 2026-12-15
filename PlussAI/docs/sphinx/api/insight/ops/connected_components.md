<!-- pluss-hand-authored -->

# `pluss::ai::insight::ops::connected_components`

Tells apart the objects of a mask.

## Signature

```cpp
pluss::Series pluss::ai::insight::ops::connected_components(
    const pluss::Series& mask, bool diagonal = false);
```

## What It Does

Every set of touching non-zero pixels gets a number, 1, 2, ... in the order met row by row; the rest is 0. With `diagonal`, pixels that touch only at a corner belong together. `mask.eq(k)` is then object `k`, and [`ops::mask_boxes`](mask_boxes.md) finds its box.

## Parameters

`const pluss::Series& mask`
: `[height, width]`; pixels are set when non-zero.

`bool diagonal`
: `true` also joins pixels that touch at a corner.

## Returns

An `Int64` Series of the mask's shape.

## Errors

A `pluss::Error` when `mask` is not two-dimensional.

## Practical Examples

### Example 1

Three objects.

<!-- example: NodeV/reference/ops/connected_components_1.cpp -->
```cpp
#include <pluss/ai/insight.h>
#include <pluss/tils.h>

#include <iostream>
#include <string>

namespace insight = pluss::ai::insight;

// A mask of 4 x 6 pixels with three separate objects (two of them touch at a corner).
pluss::Series blobs() {
  return pluss::make_series({1, 1, 0, 0, 0, 0,
                             1, 1, 0, 0, 1, 1,
                             0, 0, 0, 0, 1, 1,
                             0, 0, 1, 1, 0, 0}).reshape({4, 6}).to(pluss::ScalarType::UInt8);
}

// The values as text, in one line.
std::string values(const pluss::Series& x) {
  return pluss::tils::OutputEngine::join(x.to(pluss::ScalarType::Float32).flatten().items<float>(), " ");
}

int main() {
  // Every set of touching pixels gets a number, in the order met row by row.
  const auto objects = insight::ops::connected_components(blobs());
  std::cout << values(objects) << "\n";
}
```

Output

```text
1 1 0 0 0 0 1 1 0 0 2 2 0 0 0 0 2 2 0 0 3 3 0 0
```
<!-- /example -->

### Example 2

Diagonals.

<!-- example: NodeV/reference/ops/connected_components_2.cpp -->
```cpp
#include <pluss/ai/insight.h>
#include <pluss/tils.h>

#include <iostream>
#include <string>

namespace insight = pluss::ai::insight;

// A mask of 4 x 6 pixels with three separate objects (two of them touch at a corner).
pluss::Series blobs() {
  return pluss::make_series({1, 1, 0, 0, 0, 0,
                             1, 1, 0, 0, 1, 1,
                             0, 0, 0, 0, 1, 1,
                             0, 0, 1, 1, 0, 0}).reshape({4, 6}).to(pluss::ScalarType::UInt8);
}

// The values as text, in one line.
std::string values(const pluss::Series& x) {
  return pluss::tils::OutputEngine::join(x.to(pluss::ScalarType::Float32).flatten().items<float>(), " ");
}

int main() {
  // diagonal: pixels touching at a corner count as touching.
  std::cout << "objects without diagonals " << values(insight::ops::connected_components(blobs()).max()) << "\n";
  std::cout << "objects with diagonals    " << values(insight::ops::connected_components(blobs(), true).max()) << "\n";
}
```

Output

```text
objects without diagonals 3
objects with diagonals    2
```
<!-- /example -->

### Example 3

One object and its box.

<!-- example: NodeV/reference/ops/connected_components_3.cpp -->
```cpp
#include <pluss/ai/insight.h>
#include <pluss/tils.h>

#include <iostream>
#include <string>

namespace insight = pluss::ai::insight;

// A mask of 4 x 6 pixels with three separate objects (two of them touch at a corner).
pluss::Series blobs() {
  return pluss::make_series({1, 1, 0, 0, 0, 0,
                             1, 1, 0, 0, 1, 1,
                             0, 0, 0, 0, 1, 1,
                             0, 0, 1, 1, 0, 0}).reshape({4, 6}).to(pluss::ScalarType::UInt8);
}

// The values as text, in one line.
std::string values(const pluss::Series& x) {
  return pluss::tils::OutputEngine::join(x.to(pluss::ScalarType::Float32).flatten().items<float>(), " ");
}

int main() {
  // mask.eq(k) is object k, and mask_boxes gives its box.
  const auto objects = insight::ops::connected_components(blobs());
  const auto second = objects.eq(2).unsqueeze(0);
  std::cout << values(insight::ops::mask_boxes(second)) << "\n";
}
```

Output

```text
4 1 5 2
```
<!-- /example -->

### Example 4

A call that is refused.

<!-- example: NodeV/reference/ops/connected_components_4.cpp -->
```cpp
#include <pluss/ai/insight.h>

#include <iostream>

namespace insight = pluss::ai::insight;

int main() {
  const auto attempt = [](const auto& call) {
    try {
      call();
    } catch (const pluss::Error& e) {
      std::cout << e.message() << "\n";
    }
  };
  attempt([] { (void)insight::ops::connected_components(pluss::make_series({1, 0, 1})); });
}
```

Output

```text
insight::ops::connected_components: expected a mask [height, width]
```
<!-- /example -->

## See Also

- [`ops::mask_boxes`](mask_boxes.md)
