<!-- pluss-hand-authored -->

# `pluss::ai::insight::ops::mask_boxes`

The box around each mask.

## Signature

```cpp
pluss::Series pluss::ai::insight::ops::mask_boxes(const pluss::Series& masks);
```

## What It Does

Returns, for every mask, the smallest box around its set pixels, in corner form. The corners are the positions of the first and last set pixel, so the box of a single pixel at column 3, row 2 is `3 2 3 2`. A mask with no pixel set gives zeros. Use it to turn a segmentation result into detections.

## Parameters

`const pluss::Series& masks`
: `[N, height, width]`; a pixel is set when it is true (or non-zero).

## Returns

An `[N, 4]` Series of corners.

## Errors

A `pluss::Error` when `masks` is not three-dimensional.

## Practical Examples

### Example 1

Boxes of three objects.

<!-- example: NodeV/reference/ops/mask_boxes_1.cpp -->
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

// The shape as text, e.g. [3, 64, 64].
std::string shape(const pluss::Series& x) {
  return "[" + pluss::tils::OutputEngine::join(x.sizes(), ", ") + "]";
}

int main() {
  // The smallest box around each object of the mask.
  const auto objects = insight::ops::connected_components(blobs());
  const auto masks = objects.unsqueeze(0).eq(pluss::make_series({1, 2, 3}).to(pluss::ScalarType::Int64).reshape({3, 1, 1}));
  std::cout << shape(masks) << "\n" << values(insight::ops::mask_boxes(masks)) << "\n";
}
```

Output

```text
[3, 4, 6]
0 0 1 1 4 1 5 2 2 3 3 3
```
<!-- /example -->

### Example 2

An empty mask.

<!-- example: NodeV/reference/ops/mask_boxes_2.cpp -->
```cpp
#include <pluss/ai/insight.h>
#include <pluss/tils.h>

#include <iostream>
#include <string>

namespace insight = pluss::ai::insight;

// The values as text, in one line.
std::string values(const pluss::Series& x) {
  return pluss::tils::OutputEngine::join(x.to(pluss::ScalarType::Float32).flatten().items<float>(), " ");
}

int main() {
  // An empty mask has a box of zeros.
  const auto empty = pluss::series::zeros({1, 4, 6}, pluss::ScalarType::Bool);
  std::cout << values(insight::ops::mask_boxes(empty)) << "\n";
}
```

Output

```text
0 0 0 0
```
<!-- /example -->

### Example 3

A call that is refused.

<!-- example: NodeV/reference/ops/mask_boxes_3.cpp -->
```cpp
#include <pluss/ai/insight.h>

#include <iostream>

namespace insight = pluss::ai::insight;

// A mask of 4 x 6 pixels with three separate objects (two of them touch at a corner).
pluss::Series blobs() {
  return pluss::make_series({1, 1, 0, 0, 0, 0,
                             1, 1, 0, 0, 1, 1,
                             0, 0, 0, 0, 1, 1,
                             0, 0, 1, 1, 0, 0}).reshape({4, 6}).to(pluss::ScalarType::UInt8);
}

int main() {
  const auto attempt = [](const auto& call) {
    try {
      call();
    } catch (const pluss::Error& e) {
      std::cout << e.message() << "\n";
    }
  };
  attempt([] { (void)insight::ops::mask_boxes(blobs()); });
}
```

Output

```text
insight::ops::mask_boxes: expected masks [N, height, width]
```
<!-- /example -->

## See Also

- [`ops::connected_components`](connected_components.md)
