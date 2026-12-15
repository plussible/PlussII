# `pluss::ai::insight::DetectionMetric`

Scores a detector: mean average precision, as it is defined for COCO.

## Signature

```cpp
pluss::ai::insight::DetectionMetric::DetectionMetric();
```

## Construction

`pluss::ai::insight::DetectionMetric metric;` makes an empty metric.

## State

A list of the found and true objects of each picture added. [`compute`](DetectionMetric/compute.md) can be called at any time, as often as you like.

## Methods

| Method | What it gives |
| --- | --- |
| [`add`](DetectionMetric/add.md) | Adds the found and true objects of one picture. |
| [`compute`](DetectionMetric/compute.md) | The scores of everything added. |

## Changelog

- **0.0.7** -- first documented.

## Practical Examples

### Example 1

A perfect detector.

<!-- example: NodeV/reference/metrics/DetectionMetric_1.cpp -->
```cpp
#include <pluss/ai/insight.h>

#include <iostream>

namespace insight = pluss::ai::insight;

int main() {
  // Two true objects, a cat (class 1) and a dog (class 2).
  const insight::ops::Objects truth{pluss::make_series({0.0f, 0.0f, 10.0f, 10.0f, 20.0f, 20.0f, 30.0f, 30.0f}).reshape({2, 4}), pluss::make_series({1, 2}).to(pluss::ScalarType::Int64), {}};
  // The detector finds both exactly.
  insight::DetectionMetric metric;
  metric.add({truth.boxes, truth.labels, pluss::make_series({0.9f, 0.8f})}, truth);
  const auto result = metric.compute();
  std::cout << result.map << " " << result.map50 << " " << result.map75 << "\n";
}
```

Output

```text
1 1 1
```
<!-- /example -->

### Example 2

A box that is off.

<!-- example: NodeV/reference/metrics/DetectionMetric_2.cpp -->
```cpp
#include <pluss/ai/insight.h>

#include <iostream>

namespace insight = pluss::ai::insight;

int main() {
  // Two true objects, a cat (class 1) and a dog (class 2).
  const insight::ops::Objects truth{pluss::make_series({0.0f, 0.0f, 10.0f, 10.0f, 20.0f, 20.0f, 30.0f, 30.0f}).reshape({2, 4}), pluss::make_series({1, 2}).to(pluss::ScalarType::Int64), {}};
  // It finds the cat exactly, and puts the dog's box so far off that it overlaps less than half.
  insight::DetectionMetric metric;
  const auto boxes = pluss::make_series({0.0f, 0.0f, 10.0f, 10.0f, 22.0f, 22.0f, 32.0f, 32.0f}).reshape({2, 4});
  metric.add({boxes, truth.labels, pluss::make_series({0.9f, 0.8f})}, truth);
  const auto result = metric.compute();
  std::cout << result.map << " " << result.map50 << " " << result.map75 << "\n";
  for (const double each : result.per_class) std::cout << each << " ";
  std::cout << "\n";
}
```

Output

```text
0.5 0.5 0.5
-1 1 0
```
<!-- /example -->

### Example 3

Several pictures.

<!-- example: NodeV/reference/metrics/DetectionMetric_3.cpp -->
```cpp
#include <pluss/ai/insight.h>

#include <iostream>

namespace insight = pluss::ai::insight;

int main() {
  // Two true objects, a cat (class 1) and a dog (class 2).
  const insight::ops::Objects truth{pluss::make_series({0.0f, 0.0f, 10.0f, 10.0f, 20.0f, 20.0f, 30.0f, 30.0f}).reshape({2, 4}), pluss::make_series({1, 2}).to(pluss::ScalarType::Int64), {}};
  // Several pictures are added one at a time; the second has nothing in it and the detector reports nothing.
  insight::DetectionMetric metric;
  metric.add({truth.boxes, truth.labels, pluss::make_series({0.9f, 0.8f})}, truth);
  const insight::ops::Objects none{pluss::series::zeros({0, 4}, pluss::ScalarType::Float32), pluss::series::zeros({0}, pluss::ScalarType::Int64), pluss::series::zeros({0}, pluss::ScalarType::Float32)};
  metric.add(none, {pluss::series::zeros({0, 4}, pluss::ScalarType::Float32), pluss::series::zeros({0}, pluss::ScalarType::Int64), {}});
  std::cout << metric.compute().map << "\n";
}
```

Output

```text
1
```
<!-- /example -->

## See Also

- [`DetectionMetric::Result`](Result.md)
- [`ops::Objects`](../ops/Objects.md)
- [`ops::box_iou`](../ops/box_iou.md)

<!-- apiref:toctree:start -->
```{toctree}
:maxdepth: 1
:hidden:

DetectionMetric/Introduction
DetectionMetric/add
DetectionMetric/compute
```
<!-- apiref:toctree:end -->
