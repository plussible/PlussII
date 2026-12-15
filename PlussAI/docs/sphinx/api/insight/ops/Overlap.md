# `pluss::ai::insight::Overlap`

How much two boxes overlap. [`ops::box_iou`](box_iou.md) and [`ops::box_loss`](box_loss.md) take one.

## Fields

### `Plain`

Intersection over union, 0 to 1. Boxes that do not touch give 0.

### `Generalized`

Also penalizes the empty part of the box that encloses both, so far-apart boxes score below 0 (-1 to 1).

### `Distance`

Also accounts for how far apart the centres are (-1 to 1).

### `Complete`

As `Distance`, and also the difference between the boxes' shapes (-1 to 1); boxes of the same shape score as with `Distance`.

## Practical Examples

### Example 1

All four, for overlapping and distant boxes.

<!-- example: NodeV/reference/ops/Overlap_1.cpp -->
```cpp
#include <pluss/ai/insight.h>
#include <pluss/tils.h>

#include <iostream>
#include <string>
#include <utility>
#include <vector>

namespace insight = pluss::ai::insight;

// The values as text, in one line.
std::string values(const pluss::Series& x) {
  return pluss::tils::OutputEngine::join(x.to(pluss::ScalarType::Float32).flatten().items<float>(), " ");
}

int main() {
  // The four measures for two boxes that overlap, and for two that do not touch.
  const auto a = pluss::make_series({0.0f, 0.0f, 10.0f, 10.0f}).reshape({1, 4});
  const auto near = pluss::make_series({5.0f, 5.0f, 15.0f, 15.0f}).reshape({1, 4});
  const auto far = pluss::make_series({20.0f, 20.0f, 30.0f, 30.0f}).reshape({1, 4});
  using insight::ops::Overlap;
  for (const auto& [name, kind] : std::vector<std::pair<std::string, Overlap>>{{"Plain", Overlap::Plain}, {"Generalized", Overlap::Generalized}, {"Distance", Overlap::Distance}, {"Complete", Overlap::Complete}}) {
    std::cout << name << ": overlapping " << values(insight::ops::box_iou(a, near, kind)) << ", apart " << values(insight::ops::box_iou(a, far, kind)) << "\n";
  }
}
```

Output

```text
Plain: overlapping 0.14285715, apart 0
Generalized: overlapping -0.079365075, apart -0.7777778
Distance: overlapping 0.031746037, apart -0.44444445
Complete: overlapping 0.031746037, apart -0.44444445
```
<!-- /example -->

### Example 2

Telling apart boxes that do not touch.

<!-- example: NodeV/reference/ops/Overlap_2.cpp -->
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
  // Plain gives 0 for every pair that does not touch; the others still tell which pair is closer.
  const auto a = pluss::make_series({0.0f, 0.0f, 10.0f, 10.0f}).reshape({1, 4});
  const auto candidates = pluss::make_series({20.0f, 0.0f, 30.0f, 10.0f, 50.0f, 0.0f, 60.0f, 10.0f}).reshape({2, 4});
  std::cout << "Plain       " << values(insight::ops::box_iou(a, candidates)) << "\n";
  std::cout << "Generalized " << values(insight::ops::box_iou(a, candidates, insight::ops::Overlap::Generalized)) << "\n";
}
```

Output

```text
Plain       0 0
Generalized -0.33333334 -0.6666667
```
<!-- /example -->

## See Also

- [`ops::box_iou`](box_iou.md)
- [`ops::box_loss`](box_loss.md)
