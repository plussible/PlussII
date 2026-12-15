<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: aa2aa358b4e6 -->

# `pluss::ai::insight::DetectionMetric::add`

[Back to `pluss::ai::insight::DetectionMetric`](../DetectionMetric.md)

Adds the objects of one picture.

## Signature

```cpp
void pluss::ai::insight::DetectionMetric::add(
    const pluss::ai::insight::ops::Objects& found,
    const pluss::ai::insight::ops::Objects& truth);
```

## What It Does

Remembers what the detector found in a picture and what was really there. Call it once for each picture, in any order. Nothing is scored until [`compute`](compute.md).

## Parameters

`const pluss::ai::insight::ops::Objects& found`
: What the detector found: boxes, labels and scores.

`const pluss::ai::insight::ops::Objects& truth`
: What is there: boxes and labels; the scores are ignored.

## Returns

Nothing.

## Errors

A `pluss::Error` when found objects lack boxes, labels or scores, true objects lack boxes or labels, or the numbers of boxes, labels and scores differ.

## Practical Examples

### Example 1

One picture.

<!-- example: NodeV/reference/metrics/DetectionMetric_add_1.cpp -->
```cpp
#include <pluss/ai/insight.h>

#include <iostream>

namespace insight = pluss::ai::insight;

int main() {
  // Two true objects, a cat (class 1) and a dog (class 2).
  const insight::ops::Objects truth{pluss::make_series({0.0f, 0.0f, 10.0f, 10.0f, 20.0f, 20.0f, 30.0f, 30.0f}).reshape({2, 4}), pluss::make_series({1, 2}).to(pluss::ScalarType::Int64), {}};
  insight::DetectionMetric metric;
  metric.add({truth.boxes, truth.labels, pluss::make_series({0.9f, 0.8f})}, truth);
  std::cout << metric.compute().map50 << "\n";
}
```

Output

```text
1
```
<!-- /example -->

### Example 2

The scores order the boxes.

<!-- example: NodeV/reference/metrics/DetectionMetric_add_2.cpp -->
```cpp
#include <pluss/ai/insight.h>

#include <iostream>

namespace insight = pluss::ai::insight;

int main() {
  // Two true objects, a cat (class 1) and a dog (class 2).
  const insight::ops::Objects truth{pluss::make_series({0.0f, 0.0f, 10.0f, 10.0f, 20.0f, 20.0f, 30.0f, 30.0f}).reshape({2, 4}), pluss::make_series({1, 2}).to(pluss::ScalarType::Int64), {}};
  // The higher score is tried first. Here a box that is slightly off scores higher than the exact one, which costs at the stricter thresholds, so map is below map50.
  insight::DetectionMetric metric;
  const auto boxes = pluss::make_series({21.0f, 21.0f, 31.0f, 31.0f, 20.0f, 20.0f, 30.0f, 30.0f}).reshape({2, 4});
  const auto labels = pluss::make_series({2, 2}).to(pluss::ScalarType::Int64);
  metric.add({boxes, labels, pluss::make_series({0.9f, 0.3f})}, {truth.boxes.slice(0, 1, 2), pluss::make_series({2}).to(pluss::ScalarType::Int64), {}});
  const auto result = metric.compute();
  std::cout << result.map50 << " " << result.map << "\n";
}
```

Output

```text
1 0.7
```
<!-- /example -->

### Example 3

Calls that are refused.

<!-- example: NodeV/reference/metrics/DetectionMetric_add_3.cpp -->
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
  // Two true objects, a cat (class 1) and a dog (class 2).
  const insight::ops::Objects truth{pluss::make_series({0.0f, 0.0f, 10.0f, 10.0f, 20.0f, 20.0f, 30.0f, 30.0f}).reshape({2, 4}), pluss::make_series({1, 2}).to(pluss::ScalarType::Int64), {}};
  insight::DetectionMetric metric;
  attempt([&] { metric.add({truth.boxes, truth.labels, {}}, truth); });
  attempt([&] { metric.add({truth.boxes, truth.labels, pluss::make_series({0.9f})}, truth); });
}
```

Output

```text
insight::DetectionMetric::add: found objects need boxes, labels and scores; true ones boxes and labels
insight::DetectionMetric::add: boxes, labels and scores differ in number
```
<!-- /example -->

## See Also

- [`DetectionMetric::compute`](compute.md)
- [`ops::Objects`](../../ops/Objects.md)

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="Introduction.html">
    <span class="label">Previous</span>
    <span class="title">Introduction</span>
  </a>
  <a class="next-link" href="compute.html">
    <span class="label">Next</span>
    <span class="title">compute</span>
  </a>
</div>
<!-- apiref:nav:end -->
