<!-- pluss-hand-authored -->

# `pluss::ai::insight::ops::match_boxes`

Chooses which target each anchor learns.

## Signature

```cpp
pluss::Series pluss::ai::insight::ops::match_boxes(
    const pluss::Series& overlaps, double high = 0.5, double low = 0.4,
    bool keep_best = true);
```

## What It Does

Training a detector means deciding, for each anchor, which true box it should predict, or that it should predict nothing. `overlaps` is `box_iou(targets, anchors)`, `[targets, anchors]`. Each anchor takes the target it overlaps most when that overlap reaches `high`; below `low` it is background; in between it is left out of the loss. With `keep_best`, each target also takes the anchors that overlap it most, so that no target is without an anchor.

## Parameters

`const pluss::Series& overlaps`
: `[targets, anchors]`.

`double high`
: Overlap from which an anchor belongs to a target.

`double low`
: Overlap below which an anchor is background. At most `high`.

`bool keep_best`
: `true` also assigns each target its best anchors.

## Returns

An `Int64` Series with one entry per anchor: the target's position, -1 for background, or -2 for "leave out of the loss".

## Errors

A `pluss::Error` when `overlaps` is not two-dimensional or `low` is above `high`.

## Practical Examples

### Example 1

Three anchors.

<!-- example: NodeV/reference/ops/match_boxes_1.cpp -->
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

int main() {
  // Which target each of the three anchors learns: overlaps are [targets, anchors].
  const auto targets = pluss::make_series({0.0f, 0.0f, 10.0f, 10.0f}).reshape({1, 4});
  const auto overlaps = insight::ops::box_iou(targets, boxes3());
  std::cout << values(overlaps) << "\n" << values(insight::ops::match_boxes(overlaps)) << "\n";
}
```

Output

```text
1 0.6806723 0
0 0 -1
```
<!-- /example -->

### Example 2

The thresholds.

<!-- example: NodeV/reference/ops/match_boxes_2.cpp -->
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
  // -1 is background, -2 is left out of the loss: overlaps between the two thresholds.
  const auto overlaps = pluss::make_series({0.9f, 0.45f, 0.2f}).reshape({1, 3});
  std::cout << values(insight::ops::match_boxes(overlaps, 0.5, 0.4, false)) << "\n";
  std::cout << values(insight::ops::match_boxes(overlaps, 0.3, 0.1, false)) << "\n";
}
```

Output

```text
0 -2 -1
0 0 -2
```
<!-- /example -->

### Example 3

`keep_best`.

<!-- example: NodeV/reference/ops/match_boxes_3.cpp -->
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
  // keep_best: the target also takes the anchor that overlaps it most, even when that is low.
  const auto overlaps = pluss::make_series({0.3f, 0.2f, 0.1f}).reshape({1, 3});
  std::cout << "keep_best    " << values(insight::ops::match_boxes(overlaps, 0.5, 0.4, true)) << "\n";
  std::cout << "not kept     " << values(insight::ops::match_boxes(overlaps, 0.5, 0.4, false)) << "\n";
}
```

Output

```text
keep_best    0 -1 -1
not kept     -1 -1 -1
```
<!-- /example -->

### Example 4

Calls that are refused.

<!-- example: NodeV/reference/ops/match_boxes_4.cpp -->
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
  attempt([] { (void)insight::ops::match_boxes(pluss::make_series({0.5f, 0.2f}), 0.5, 0.4); });
  attempt([] { (void)insight::ops::match_boxes(pluss::make_series({0.5f, 0.2f}).reshape({1, 2}), 0.3, 0.4); });
}
```

Output

```text
insight::ops::match_boxes: expected [targets, anchors]
insight::ops::match_boxes: low must not exceed high
```
<!-- /example -->

## See Also

- [`ops::box_iou`](box_iou.md)
- [`ops::grid_anchors`](grid_anchors.md)
