# `pluss::ai::insight::DetectionMetric::Result`

What [`DetectionMetric::compute`](DetectionMetric/compute.md) returns.

## Fields

### `map`

`double`. Mean average precision, averaged over the overlap thresholds 0.5, 0.55, ... 0.95. 1 is perfect.

### `map50`

`double`. At the overlap threshold 0.5 alone: the box only has to be about right.

### `map75`

`double`. At 0.75: the box has to be close.

### `per_class`

`std::vector<double>`. The `map` of each class number, from 0 up to the largest seen, and -1 for a class with no true object.

## Practical Examples

### Example 1

The fields.

<!-- example: NodeV/reference/metrics/Result_1.cpp -->
```cpp
#include <pluss/ai/insight.h>

#include <iostream>

namespace insight = pluss::ai::insight;

int main() {
  // Two true objects, a cat (class 1) and a dog (class 2).
  const insight::ops::Objects truth{pluss::make_series({0.0f, 0.0f, 10.0f, 10.0f, 20.0f, 20.0f, 30.0f, 30.0f}).reshape({2, 4}), pluss::make_series({1, 2}).to(pluss::ScalarType::Int64), {}};
  insight::DetectionMetric metric;
  metric.add({truth.boxes, truth.labels, pluss::make_series({0.9f, 0.8f})}, truth);
  const insight::DetectionMetric::Result result = metric.compute();
  std::cout << result.map << " " << result.map50 << " " << result.map75 << " " << result.per_class.size() << "\n";
}
```

Output

```text
1 1 1 3
```
<!-- /example -->

### Example 2

A box that is about right.

<!-- example: NodeV/reference/metrics/Result_2.cpp -->
```cpp
#include <pluss/ai/insight.h>

#include <iostream>

namespace insight = pluss::ai::insight;

int main() {
  // Two true objects, a cat (class 1) and a dog (class 2).
  const insight::ops::Objects truth{pluss::make_series({0.0f, 0.0f, 10.0f, 10.0f, 20.0f, 20.0f, 30.0f, 30.0f}).reshape({2, 4}), pluss::make_series({1, 2}).to(pluss::ScalarType::Int64), {}};
  // A box that overlaps its object by about 0.68 is right at the threshold 0.5 and wrong at 0.75, so map50 is above map75.
  insight::DetectionMetric metric;
  const auto boxes = pluss::make_series({1.0f, 1.0f, 11.0f, 11.0f, 21.0f, 21.0f, 31.0f, 31.0f}).reshape({2, 4});
  metric.add({boxes, truth.labels, pluss::make_series({0.9f, 0.8f})}, truth);
  const auto result = metric.compute();
  std::cout << result.map50 << " " << result.map75 << " " << result.map << "\n";
}
```

Output

```text
1 0 0.4
```
<!-- /example -->

### Example 3

Classes.

<!-- example: NodeV/reference/metrics/Result_3.cpp -->
```cpp
#include <pluss/ai/insight.h>

#include <iostream>

namespace insight = pluss::ai::insight;

int main() {
  // Two true objects, a cat (class 1) and a dog (class 2).
  const insight::ops::Objects truth{pluss::make_series({0.0f, 0.0f, 10.0f, 10.0f, 20.0f, 20.0f, 30.0f, 30.0f}).reshape({2, 4}), pluss::make_series({1, 2}).to(pluss::ScalarType::Int64), {}};
  // per_class: class 0 has no true object (-1); classes 1 and 2 are scored.
  insight::DetectionMetric metric;
  const auto boxes = pluss::make_series({0.0f, 0.0f, 10.0f, 10.0f, 50.0f, 50.0f, 60.0f, 60.0f}).reshape({2, 4});
  metric.add({boxes, truth.labels, pluss::make_series({0.9f, 0.8f})}, truth);
  for (const double each : metric.compute().per_class) std::cout << each << "\n";
}
```

Output

```text
-1
1
0
```
<!-- /example -->

## See Also

- [`DetectionMetric`](DetectionMetric.md)
