<!-- pluss-hand-authored -->

# `pluss::ai::insight::ops::nms`

Drops boxes that repeat a better box.

## Signature

```cpp
pluss::Series pluss::ai::insight::ops::nms(
    const pluss::Series& boxes, const pluss::Series& scores, double iou_threshold);
```

## What It Does

Non-maximum suppression. A detector reports the same object several times with slightly different boxes; this keeps the best of each group. It takes the boxes from best score to worst, keeps one, and drops every remaining box that overlaps a kept box with a higher score by more than `iou_threshold` (intersection over union). To compare only boxes of the same class use [`ops::batched_nms`](batched_nms.md).

## Parameters

`const pluss::Series& boxes`
: `[N, 4]` corners.

`const pluss::Series& scores`
: `[N]`, how sure the detector is of each.

`double iou_threshold`
: Overlap above which the lower-scoring box is dropped, 0 to 1. Lower drops more.

## Returns

The positions (`Int64`) of the boxes kept, best score first.

## Errors

A `pluss::Error` when `boxes` is not `[N, 4]` or `scores` is not `[N]`.

## Practical Examples

### Example 1

Two boxes on one object.

<!-- example: NodeV/reference/ops/nms_1.cpp -->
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

// The values as text, in one line.
std::string values(const pluss::Series& x) {
  return pluss::tils::OutputEngine::join(x.to(pluss::ScalarType::Float32).flatten().items<float>(), " ");
}

int main() {
  // A and B overlap a lot, and B scores higher: B is kept, A is dropped, C stands alone.
  std::cout << values(insight::ops::nms(boxes3(), scores3(), 0.5)) << "\n";
}
```

Output

```text
1 2
```
<!-- /example -->

### Example 2

The threshold.

<!-- example: NodeV/reference/ops/nms_2.cpp -->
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

// The values as text, in one line.
std::string values(const pluss::Series& x) {
  return pluss::tils::OutputEngine::join(x.to(pluss::ScalarType::Float32).flatten().items<float>(), " ");
}

int main() {
  // The threshold decides how much overlap counts: above A and B's overlap, both stay.
  std::cout << "0.5  " << values(insight::ops::nms(boxes3(), scores3(), 0.5)) << "\n";
  std::cout << "0.9  " << values(insight::ops::nms(boxes3(), scores3(), 0.9)) << "\n";
  std::cout << "0.0  " << values(insight::ops::nms(boxes3(), scores3(), 0.0)) << "\n";
}
```

Output

```text
0.5  1 2
0.9  1 0 2
0.0  1 2
```
<!-- /example -->

### Example 3

Order of the result.

<!-- example: NodeV/reference/ops/nms_3.cpp -->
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
  // The result lists the kept boxes best score first.
  const auto scores = pluss::make_series({0.1f, 0.2f, 0.9f});
  std::cout << values(insight::ops::nms(boxes3(), scores, 0.5)) << "\n";
}
```

Output

```text
2 1
```
<!-- /example -->

### Example 4

A call that is refused.

<!-- example: NodeV/reference/ops/nms_4.cpp -->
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
  attempt([] { (void)insight::ops::nms(boxes3(), pluss::make_series({0.1f, 0.2f}), 0.5); });
}
```

Output

```text
insight::ops::nms: expected one score per box
```
<!-- /example -->

## See Also

- [`ops::batched_nms`](batched_nms.md)
- [`ops::box_iou`](box_iou.md)
