<!-- pluss-hand-authored -->

# `pluss::ai::insight::ops::batched_nms`

Drops repeated boxes within each class.

## Signature

```cpp
pluss::Series pluss::ai::insight::ops::batched_nms(
    const pluss::Series& boxes, const pluss::Series& scores,
    const pluss::Series& groups, double iou_threshold);
```

## What It Does

[`ops::nms`](nms.md) in which only boxes of the same group suppress each other. Give the class of each box as its group, so that a person standing in front of a car does not remove the car; give the picture's number to handle several pictures in one call.

## Parameters

`const pluss::Series& boxes`
: `[N, 4]` corners.

`const pluss::Series& scores`
: `[N]`.

`const pluss::Series& groups`
: `[N]`, `Int64`: the group of each box.

`double iou_threshold`
: As for `nms`.

## Returns

The positions (`Int64`) of the boxes kept, best score first.

## Errors

A `pluss::Error` when the three are not of the same length `N` or `boxes` is not `[N, 4]`.

## Practical Examples

### Example 1

Same and different classes.

<!-- example: NodeV/reference/ops/batched_nms_1.cpp -->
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
  // A and B overlap a lot, but if they are different classes both are kept.
  const auto same = pluss::make_series({0, 0, 1}).to(pluss::ScalarType::Int64);
  const auto different = pluss::make_series({0, 1, 1}).to(pluss::ScalarType::Int64);
  std::cout << "same class       " << values(insight::ops::batched_nms(boxes3(), scores3(), same, 0.5)) << "\n";
  std::cout << "different class  " << values(insight::ops::batched_nms(boxes3(), scores3(), different, 0.5)) << "\n";
}
```

Output

```text
same class       1 2
different class  1 0 2
```
<!-- /example -->

### Example 2

One group.

<!-- example: NodeV/reference/ops/batched_nms_2.cpp -->
```cpp
#include <pluss/ai/insight.h>

#include <iostream>

namespace insight = pluss::ai::insight;

// Three boxes as [3, 4] corners (x1, y1, x2, y2): A and B overlap a lot, C is far away.
pluss::Series boxes3() {
  return pluss::make_series({0.0f, 0.0f, 10.0f, 10.0f, 1.0f, 1.0f, 11.0f, 11.0f, 20.0f, 20.0f, 30.0f, 30.0f}).reshape({3, 4});
}

// How sure a detector is of each of the three boxes.
pluss::Series scores3() { return pluss::make_series({0.8f, 0.9f, 0.7f}); }

int main() {
  // With one group for all boxes it is nms.
  const auto one = pluss::series::zeros({3}, pluss::ScalarType::Int64);
  std::cout << insight::ops::batched_nms(boxes3(), scores3(), one, 0.5).equal(insight::ops::nms(boxes3(), scores3(), 0.5)) << "\n";
}
```

Output

```text
1
```
<!-- /example -->

### Example 3

A call that is refused.

<!-- example: NodeV/reference/ops/batched_nms_3.cpp -->
```cpp
#include <pluss/ai/insight.h>

#include <iostream>

namespace insight = pluss::ai::insight;

// Three boxes as [3, 4] corners (x1, y1, x2, y2): A and B overlap a lot, C is far away.
pluss::Series boxes3() {
  return pluss::make_series({0.0f, 0.0f, 10.0f, 10.0f, 1.0f, 1.0f, 11.0f, 11.0f, 20.0f, 20.0f, 30.0f, 30.0f}).reshape({3, 4});
}

// How sure a detector is of each of the three boxes.
pluss::Series scores3() { return pluss::make_series({0.8f, 0.9f, 0.7f}); }

int main() {
  const auto attempt = [](const auto& call) {
    try {
      call();
    } catch (const pluss::Error& e) {
      std::cout << e.message() << "\n";
    }
  };
  attempt([] { (void)insight::ops::batched_nms(boxes3(), scores3(), pluss::make_series({0, 1}).to(pluss::ScalarType::Int64), 0.5); });
}
```

Output

```text
insight::ops::batched_nms: expected one group per box
```
<!-- /example -->

## See Also

- [`ops::nms`](nms.md)
