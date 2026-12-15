<!-- pluss-hand-authored -->

# `pluss::ai::insight::ops::box_loss`

The loss of predicted boxes against their targets.

## Signature

```cpp
pluss::Series pluss::ai::insight::ops::box_loss(
    const pluss::Series& predicted, const pluss::Series& target,
    pluss::ai::insight::ops::Overlap kind = pluss::ai::insight::ops::Overlap::Complete);
```

## What It Does

One minus the overlap of each predicted box with its own target, so that equal boxes cost 0. Use it as the box term of a detector's loss; the generalized, distance and complete forms keep a useful slope even when the boxes do not touch, where plain intersection over union is flat. It is differentiable in `predicted`.

## Parameters

`const pluss::Series& predicted`
: `[N, 4]` corners.

`const pluss::Series& target`
: `[N, 4]` corners, box `i` the target of predicted box `i`.

`pluss::ai::insight::ops::Overlap kind`
: The measure. The default is `Complete`.

## Returns

An `[N]` Series of losses.

## Errors

A `pluss::Error` when the two are not both `[N, 4]` with the same `N`.

## Practical Examples

### Example 1

Three pairs.

<!-- example: NodeV/reference/ops/box_loss_1.cpp -->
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
  // One minus the overlap of each predicted box with its own target.
  const auto predicted = boxes3();
  const auto target = pluss::make_series({0.0f, 0.0f, 10.0f, 10.0f, 5.0f, 5.0f, 15.0f, 15.0f, 20.0f, 20.0f, 30.0f, 30.0f}).reshape({3, 4});
  std::cout << values(insight::ops::box_loss(predicted, target)) << "\n";
}
```

Output

```text
0 0.86212045 0
```
<!-- /example -->

### Example 2

The three kinds.

<!-- example: NodeV/reference/ops/box_loss_2.cpp -->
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
  // The three kinds on a prediction that does not touch its target.
  const auto predicted = pluss::make_series({0.0f, 0.0f, 10.0f, 10.0f}).reshape({1, 4});
  const auto target = pluss::make_series({20.0f, 20.0f, 30.0f, 30.0f}).reshape({1, 4});
  using insight::ops::Overlap;
  for (const auto& [name, kind] : std::vector<std::pair<std::string, Overlap>>{{"Generalized", Overlap::Generalized}, {"Distance", Overlap::Distance}, {"Complete", Overlap::Complete}}) {
    std::cout << name << " " << values(insight::ops::box_loss(predicted, target, kind)) << "\n";
  }
}
```

Output

```text
Generalized 1.7777778
Distance 1.4444444
Complete 1.4444444
```
<!-- /example -->

### Example 3

The loss falls as the box approaches.

<!-- example: NodeV/reference/ops/box_loss_3.cpp -->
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
  // A loss to train on: it falls as the prediction moves onto its target.
  const auto target = pluss::make_series({0.0f, 0.0f, 10.0f, 10.0f}).reshape({1, 4});
  for (const float shift : {20.0f, 10.0f, 5.0f, 0.0f}) {
    const auto predicted = pluss::make_series({shift, 0.0f, shift + 10.0f, 10.0f}).reshape({1, 4});
    std::cout << "shift " << shift << ": " << values(insight::ops::box_loss(predicted, target)) << "\n";
  }
}
```

Output

```text
shift 20: 1.4
shift 10: 1.2
shift 5: 0.74358976
shift 0: 0
```
<!-- /example -->

### Example 4

A call that is refused.

<!-- example: NodeV/reference/ops/box_loss_4.cpp -->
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
  attempt([] { (void)insight::ops::box_loss(boxes3(), boxes3().slice(0, 0, 2)); });
}
```

Output

```text
insight::ops::box_loss: one target for each predicted box
```
<!-- /example -->

## See Also

- [`Overlap`](Overlap.md)
- [`ops::box_iou`](box_iou.md)
