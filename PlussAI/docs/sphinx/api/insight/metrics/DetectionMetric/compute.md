<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 1b0d727c8d06 -->

# `pluss::ai::insight::DetectionMetric::compute`

[Back to `pluss::ai::insight::DetectionMetric`](../DetectionMetric.md)

The scores of everything added.

## Signature

```cpp
pluss::ai::insight::DetectionMetric::Result pluss::ai::insight::DetectionMetric::compute() const;
```

## What It Does

Matches the found boxes of every picture to the true ones and returns the mean average precision, at one overlap threshold of 0.5, of 0.75 and averaged over 0.5 to 0.95, and the figure of each class. It does not change the metric, so it can be called after every batch.

## Parameters

None.

## Returns

A [`DetectionMetric::Result`](../Result.md).

## Errors

Does not raise.

## Practical Examples

### Example 1

The three scores.

<!-- example: NodeV/reference/metrics/DetectionMetric_compute_1.cpp -->
```cpp
#include <pluss/ai/insight.h>

#include <iostream>

namespace insight = pluss::ai::insight;

int main() {
  // Two true objects, a cat (class 1) and a dog (class 2).
  const insight::ops::Objects truth{pluss::make_series({0.0f, 0.0f, 10.0f, 10.0f, 20.0f, 20.0f, 30.0f, 30.0f}).reshape({2, 4}), pluss::make_series({1, 2}).to(pluss::ScalarType::Int64), {}};
  insight::DetectionMetric metric;
  metric.add({truth.boxes, truth.labels, pluss::make_series({0.9f, 0.8f})}, truth);
  const auto result = metric.compute();
  std::cout << "map " << result.map << ", map50 " << result.map50 << ", map75 " << result.map75 << "\n";
}
```

Output

```text
map 1, map50 1, map75 1
```
<!-- /example -->

### Example 2

Each class.

<!-- example: NodeV/reference/metrics/DetectionMetric_compute_2.cpp -->
```cpp
#include <pluss/ai/insight.h>

#include <iostream>

namespace insight = pluss::ai::insight;

int main() {
  // Two true objects, a cat (class 1) and a dog (class 2).
  const insight::ops::Objects truth{pluss::make_series({0.0f, 0.0f, 10.0f, 10.0f, 20.0f, 20.0f, 30.0f, 30.0f}).reshape({2, 4}), pluss::make_series({1, 2}).to(pluss::ScalarType::Int64), {}};
  // per_class has an entry for each class number up to the largest seen; -1 where no true object has that class (here class 0).
  insight::DetectionMetric metric;
  const auto boxes = pluss::make_series({0.0f, 0.0f, 10.0f, 10.0f, 22.0f, 22.0f, 32.0f, 32.0f}).reshape({2, 4});
  metric.add({boxes, truth.labels, pluss::make_series({0.9f, 0.8f})}, truth);
  for (const double each : metric.compute().per_class) std::cout << each << " ";
  std::cout << "\n";
}
```

Output

```text
-1 1 0
```
<!-- /example -->

### Example 3

Again after more pictures.

<!-- example: NodeV/reference/metrics/DetectionMetric_compute_3.cpp -->
```cpp
#include <pluss/ai/insight.h>

#include <iostream>

namespace insight = pluss::ai::insight;

int main() {
  // Two true objects, a cat (class 1) and a dog (class 2).
  const insight::ops::Objects truth{pluss::make_series({0.0f, 0.0f, 10.0f, 10.0f, 20.0f, 20.0f, 30.0f, 30.0f}).reshape({2, 4}), pluss::make_series({1, 2}).to(pluss::ScalarType::Int64), {}};
  // It can be called again after more pictures are added.
  insight::DetectionMetric metric;
  metric.add({truth.boxes, truth.labels, pluss::make_series({0.9f, 0.8f})}, truth);
  std::cout << metric.compute().map << "\n";
  const auto wrong = pluss::make_series({50.0f, 50.0f, 60.0f, 60.0f, 70.0f, 70.0f, 80.0f, 80.0f}).reshape({2, 4});
  metric.add({wrong, truth.labels, pluss::make_series({0.9f, 0.8f})}, truth);
  std::cout << metric.compute().map << "\n";
}
```

Output

```text
1
0.50495
```
<!-- /example -->

## See Also

- [`DetectionMetric::add`](add.md)
- [`DetectionMetric::Result`](../Result.md)

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="add.html">
    <span class="label">Previous</span>
    <span class="title">add</span>
  </a>
</div>
<!-- apiref:nav:end -->
