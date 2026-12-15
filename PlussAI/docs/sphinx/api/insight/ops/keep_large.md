<!-- pluss-hand-authored -->

# `pluss::ai::insight::ops::keep_large`

Finds the boxes that are big enough.

## Signature

```cpp
pluss::Series pluss::ai::insight::ops::keep_large(
    const pluss::Series& boxes, double min_size);
```

## What It Does

Returns the positions (`Int64`) of the boxes whose width **and** height are both at least `min_size`. Apply the positions with indexing to the boxes, labels and scores together. A detector's tiny and empty boxes, and boxes a transform cut away, are removed this way.

## Parameters

`const pluss::Series& boxes`
: `[N, 4]` corners.

`double min_size`
: The smallest width and height to keep, in pixels.

## Returns

A one-dimensional `Int64` Series of positions, in order.

## Errors

A `pluss::Error` when `boxes` is not `[N, 4]`.

## Practical Examples

### Example 1

Tiny and thin boxes.

<!-- example: NodeV/reference/ops/keep_large_1.cpp -->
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
  // Positions of the boxes at least 5 pixels wide and tall.
  const auto boxes = pluss::make_series({0.0f, 0.0f, 10.0f, 10.0f, 0.0f, 0.0f, 3.0f, 10.0f, 5.0f, 5.0f, 12.0f, 11.0f}).reshape({3, 4});
  std::cout << values(insight::ops::keep_large(boxes, 5.0)) << "\n";
}
```

Output

```text
0 2
```
<!-- /example -->

### Example 2

Positions of boxes.

<!-- example: NodeV/reference/ops/keep_large_2.cpp -->
```cpp
#include <pluss/ai/insight.h>

#include <iostream>

namespace insight = pluss::ai::insight;

// Three boxes as [3, 4] corners (x1, y1, x2, y2): A and B overlap a lot, C is far away.
pluss::Series boxes3() {
  return pluss::make_series({0.0f, 0.0f, 10.0f, 10.0f, 1.0f, 1.0f, 11.0f, 11.0f, 20.0f, 20.0f, 30.0f, 30.0f}).reshape({3, 4});
}

int main() {
  // The count of boxes that stay as the limit rises: all three are 10 pixels wide and tall.
  for (const double limit : {5.0, 10.0, 10.5}) {
    std::cout << "min_size " << limit << ": " << insight::ops::keep_large(boxes3(), limit).size(0) << " of " << boxes3().size(0) << "\n";
  }
}
```

Output

```text
min_size 5: 3 of 3
min_size 10: 3 of 3
min_size 10.5: 0 of 3
```
<!-- /example -->

### Example 3

Boxes with no size.

<!-- example: NodeV/reference/ops/keep_large_3.cpp -->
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
  // Boxes cut away by a transform have no width: min_size 0 keeps all, anything above drops them.
  const auto gone = insight::ops::clip_boxes(pluss::make_series({30.0f, 30.0f, 40.0f, 40.0f, 1.0f, 1.0f, 5.0f, 5.0f}).reshape({2, 4}), 20, 20);
  std::cout << values(insight::ops::keep_large(gone, 0.0)) << " | " << values(insight::ops::keep_large(gone, 1.0)) << "\n";
}
```

Output

```text
0 1 | 1
```
<!-- /example -->

## See Also

- [`ops::clip_boxes`](clip_boxes.md)
- [`ops::nms`](nms.md)
