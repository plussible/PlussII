<!-- pluss-hand-authored -->

# `pluss::ai::insight::ops::box_iou`

How much every box of one set overlaps every box of another.

## Signature

```cpp
pluss::Series pluss::ai::insight::ops::box_iou(
    const pluss::Series& a, const pluss::Series& b,
    pluss::ai::insight::ops::Overlap kind = pluss::ai::insight::ops::Overlap::Plain);
```

## What It Does

Compares each of the `N` boxes of `a` with each of the `M` boxes of `b` and returns the `[N, M]` table. `Plain` is intersection over union, from 0 for boxes that do not touch to 1 for equal boxes. The other measures also say something about boxes that do not touch, so that they can be used in training. See [`Overlap`](Overlap.md). The result is differentiable.

## Parameters

`const pluss::Series& a`
: `[N, 4]` corners.

`const pluss::Series& b`
: `[M, 4]` corners.

`pluss::ai::insight::ops::Overlap kind`
: The measure.

## Returns

An `[N, M]` Series.

## Errors

A `pluss::Error` when `a` or `b` is not `[., 4]` floating point.

## Practical Examples

### Example 1

A set against itself.

<!-- example: NodeV/reference/ops/box_iou_1.cpp -->
```cpp
#include <pluss/ai/insight.h>
#include <pluss/tils.h>

#include <iostream>
#include <string>

namespace insight = pluss::ai::insight;

// Three boxes as [3, 4] corners (x1, y1, x2, y2): A and B overlap a lot, C is far away.
pluss::Series boxes3() {
  return pluss::make_series({0.0f, 0.0f, 10.0f, 10.0f, 1.0f, 1.0f, 11.0f, 11.0f, 20.0f, 20.0f, 30.0f, 30.0f}).reshape({3, 4});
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
  // Every box of the first set against every box of the second: [3, 3].
  const auto overlap = insight::ops::box_iou(boxes3(), boxes3());
  std::cout << shape(overlap) << "\n" << values(overlap) << "\n";
}
```

Output

```text
[3, 3]
1 0.6806723 0 0.6806723 1 0 0 0 1
```
<!-- /example -->

### Example 2

Two different sets.

<!-- example: NodeV/reference/ops/box_iou_2.cpp -->
```cpp
#include <pluss/ai/insight.h>
#include <pluss/tils.h>

#include <iostream>
#include <string>

namespace insight = pluss::ai::insight;

// Three boxes as [3, 4] corners (x1, y1, x2, y2): A and B overlap a lot, C is far away.
pluss::Series boxes3() {
  return pluss::make_series({0.0f, 0.0f, 10.0f, 10.0f, 1.0f, 1.0f, 11.0f, 11.0f, 20.0f, 20.0f, 30.0f, 30.0f}).reshape({3, 4});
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
  // Different numbers of boxes: 3 against 2 gives [3, 2].
  const auto some = boxes3().slice(0, 1, 3);
  const auto overlap = insight::ops::box_iou(boxes3(), some);
  std::cout << shape(overlap) << "\n" << values(overlap) << "\n";
}
```

Output

```text
[3, 2]
0.6806723 0 1 0 0 1
```
<!-- /example -->

### Example 3

The four measures.

<!-- example: NodeV/reference/ops/box_iou_3.cpp -->
```cpp
#include <pluss/ai/insight.h>
#include <pluss/tils.h>

#include <iostream>
#include <string>
#include <utility>
#include <vector>

namespace insight = pluss::ai::insight;

// Three boxes as [3, 4] corners (x1, y1, x2, y2): A and B overlap a lot, C is far away.
pluss::Series boxes3() {
  return pluss::make_series({0.0f, 0.0f, 10.0f, 10.0f, 1.0f, 1.0f, 11.0f, 11.0f, 20.0f, 20.0f, 30.0f, 30.0f}).reshape({3, 4});
}

// The values as text, in one line.
std::string values(const pluss::Series& x) {
  return pluss::tils::OutputEngine::join(x.to(pluss::ScalarType::Float32).flatten().items<float>(), " ");
}

int main() {
  // The three other measures for the same boxes; each differs most for boxes that do not touch.
  using insight::ops::Overlap;
  for (const auto& [name, kind] : std::vector<std::pair<std::string, Overlap>>{{"Plain", Overlap::Plain}, {"Generalized", Overlap::Generalized}, {"Distance", Overlap::Distance}, {"Complete", Overlap::Complete}}) {
    std::cout << name << ": A with C " << values(insight::ops::box_iou(boxes3().slice(0, 0, 1), boxes3().slice(0, 2, 3), kind)) << "\n";
  }
}
```

Output

```text
Plain: A with C 0
Generalized: A with C -0.7777778
Distance: A with C -0.44444445
Complete: A with C -0.44444445
```
<!-- /example -->

### Example 4

A call that is refused.

<!-- example: NodeV/reference/ops/box_iou_4.cpp -->
```cpp
#include <pluss/ai/insight.h>

#include <iostream>

namespace insight = pluss::ai::insight;

// Three boxes as [3, 4] corners (x1, y1, x2, y2): A and B overlap a lot, C is far away.
pluss::Series boxes3() {
  return pluss::make_series({0.0f, 0.0f, 10.0f, 10.0f, 1.0f, 1.0f, 11.0f, 11.0f, 20.0f, 20.0f, 30.0f, 30.0f}).reshape({3, 4});
}

int main() {
  const auto attempt = [](const auto& call) {
    try {
      call();
    } catch (const pluss::Error& e) {
      std::cout << e.message() << "\n";
    }
  };
  attempt([] { (void)insight::ops::box_iou(pluss::make_series({1.0f, 2.0f}).reshape({1, 2}), boxes3()); });
}
```

Output

```text
insight::ops::box_iou: expected boxes shaped [N, 4]
```
<!-- /example -->

## See Also

- [`Overlap`](Overlap.md)
- [`ops::nms`](nms.md)
- [`ops::match_boxes`](match_boxes.md)
