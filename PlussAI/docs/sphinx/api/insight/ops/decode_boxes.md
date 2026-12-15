<!-- pluss-hand-authored -->

# `pluss::ai::insight::ops::decode_boxes`

Turns predicted offsets into boxes.

## Signature

```cpp
pluss::Series pluss::ai::insight::ops::decode_boxes(
    const pluss::Series& offsets, const pluss::Series& anchors,
    std::array<double, 4> weights = {1, 1, 1, 1});
```

## What It Does

Applies the offsets a detector predicted to their anchors and returns the boxes, in corner form. It is the inverse of [`ops::encode_boxes`](encode_boxes.md); pass the same `weights`.

## Parameters

`const pluss::Series& offsets`
: `[N, 4]`, `(dx, dy, dw, dh)`.

`const pluss::Series& anchors`
: `[N, 4]` corners, anchor `i` for offsets `i`.

`std::array<double, 4> weights`
: The weights used to encode.

## Returns

An `[N, 4]` Series of corners.

## Errors

A `pluss::Error` when the two are not both `[N, 4]` with the same `N`.

## Practical Examples

### Example 1

A round trip.

<!-- example: NodeV/reference/ops/decode_boxes_1.cpp -->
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
  // The offsets of encode_boxes give the box back.
  const auto anchor = pluss::make_series({0.0f, 0.0f, 10.0f, 10.0f}).reshape({1, 4});
  const auto box = pluss::make_series({2.0f, 0.0f, 14.0f, 10.0f}).reshape({1, 4});
  const auto offsets = insight::ops::encode_boxes(box, anchor);
  std::cout << values(insight::ops::decode_boxes(offsets, anchor)) << "\n";
}
```

Output

```text
2 0 14 10
```
<!-- /example -->

### Example 2

With weights.

<!-- example: NodeV/reference/ops/decode_boxes_2.cpp -->
```cpp
#include <pluss/ai/insight.h>
#include <pluss/tils.h>

#include <array>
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
  // The same weights must be used both ways.
  const std::array<double, 4> weights{10.0, 10.0, 5.0, 5.0};
  const auto offsets = insight::ops::encode_boxes(boxes3(), boxes3().slice(0, 0, 1).expand({3, 4}).contiguous(), weights);
  std::cout << values(insight::ops::decode_boxes(offsets, boxes3().slice(0, 0, 1).expand({3, 4}).contiguous(), weights)) << "\n";
}
```

Output

```text
0 0 10 10 1 1 11 11 20 20 30 30
```
<!-- /example -->

### Example 3

No offsets.

<!-- example: NodeV/reference/ops/decode_boxes_3.cpp -->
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
  // Zero offsets leave each anchor as it is.
  const auto none = pluss::series::zeros({3, 4}, pluss::ScalarType::Float32);
  std::cout << values(insight::ops::decode_boxes(none, boxes3())) << "\n";
}
```

Output

```text
0 0 10 10 1 1 11 11 20 20 30 30
```
<!-- /example -->

### Example 4

A call that is refused.

<!-- example: NodeV/reference/ops/decode_boxes_4.cpp -->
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
  attempt([] { (void)insight::ops::decode_boxes(pluss::series::zeros({2, 4}, pluss::ScalarType::Float32), boxes3()); });
}
```

Output

```text
insight::ops::decode_boxes: one anchor for each set of offsets
```
<!-- /example -->

## See Also

- [`ops::encode_boxes`](encode_boxes.md)
