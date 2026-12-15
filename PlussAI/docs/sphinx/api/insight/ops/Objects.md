# `pluss::ai::insight::Objects`

The objects of one picture: what is there, or what a detector found.

## Fields

### `boxes`

`pluss::Series`, `[N, 4]`. The boxes, `x1, y1, x2, y2` in pixels.

### `labels`

`pluss::Series`, `[N]`, `Int64`. The class number of each box.

### `scores`

`pluss::Series`, `[N]`. How sure the detector is of each box; empty for objects that are really there.

## Practical Examples

### Example 1

A detector's result.

<!-- example: NodeV/reference/ops/Objects_1.cpp -->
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

// How sure a detector is of each of the three boxes.
pluss::Series scores3() { return pluss::make_series({0.8f, 0.9f, 0.7f}); }

// The shape as text, e.g. [3, 64, 64].
std::string shape(const pluss::Series& x) {
  return "[" + pluss::tils::OutputEngine::join(x.sizes(), ", ") + "]";
}

int main() {
  // What a detector found in one picture: boxes, class numbers and a score each.
  insight::ops::Objects found{boxes3(), pluss::make_series({1, 1, 2}).to(pluss::ScalarType::Int64), scores3()};
  std::cout << shape(found.boxes) << " " << shape(found.labels) << " " << shape(found.scores) << "\n";
}
```

Output

```text
[3, 4] [3] [3]
```
<!-- /example -->

### Example 2

The true objects.

<!-- example: NodeV/reference/ops/Objects_2.cpp -->
```cpp
#include <pluss/ai/insight.h>

#include <iostream>

namespace insight = pluss::ai::insight;

// Three boxes as [3, 4] corners (x1, y1, x2, y2): A and B overlap a lot, C is far away.
pluss::Series boxes3() {
  return pluss::make_series({0.0f, 0.0f, 10.0f, 10.0f, 1.0f, 1.0f, 11.0f, 11.0f, 20.0f, 20.0f, 30.0f, 30.0f}).reshape({3, 4});
}

int main() {
  // What is really there has no scores: the field is left empty.
  insight::ops::Objects truth{boxes3(), pluss::make_series({1, 1, 2}).to(pluss::ScalarType::Int64), {}};
  std::cout << "scores defined: " << truth.scores.defined() << "\n";
}
```

Output

```text
scores defined: 0
```
<!-- /example -->

### Example 3

Objects taken from a batch.

<!-- example: NodeV/reference/ops/Objects_3.cpp -->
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

// The shape as text, e.g. [3, 64, 64].
std::string shape(const pluss::Series& x) {
  return "[" + pluss::tils::OutputEngine::join(x.sizes(), ", ") + "]";
}

int main() {
  // Objects of several pictures are told apart by the counts a batch of detection data carries.
  const auto packed = pluss::make_series({1.0f, 0.0f, 0.0f, 5.0f, 5.0f,
                                          2.0f, 1.0f, 1.0f, 6.0f, 6.0f,
                                          1.0f, 2.0f, 2.0f, 4.0f, 4.0f}).reshape({3, 5});
  const auto counts = pluss::make_series({2, 1}).to(pluss::ScalarType::Int64);
  const auto per_picture = insight::split_objects(packed, counts);
  for (const auto& objects : per_picture) std::cout << shape(objects.boxes) << " labels " << values(objects.labels) << "\n";
}
```

Output

```text
[2, 4] labels 1 2
[1, 4] labels 1
```
<!-- /example -->

## See Also

- [`DetectionMetric`](../metrics/DetectionMetric.md)
- [`split_objects`](../datasets/split_objects.md)
