<!-- pluss-hand-authored -->

# `pluss::ai::insight::ops::encode_boxes`

The offsets that turn anchors into boxes.

## Signature

```cpp
pluss::Series pluss::ai::insight::ops::encode_boxes(
    const pluss::Series& boxes, const pluss::Series& anchors,
    std::array<double, 4> weights = {1, 1, 1, 1});
```

## What It Does

For each box and its anchor, the offsets `(dx, dy, dw, dh)`: how far the centre moved, in shares of the anchor's size, and the logarithm of the ratio of the sizes. These are the numbers a detector learns to predict. [`ops::decode_boxes`](decode_boxes.md) is the inverse.

## Parameters

`const pluss::Series& boxes`
: `[N, 4]` corners.

`const pluss::Series& anchors`
: `[N, 4]` corners, anchor `i` for box `i`.

`std::array<double, 4> weights`
: Multiplies the four offsets; the default leaves them as they are.

## Returns

An `[N, 4]` Series of offsets.

## Errors

A `pluss::Error` when the two are not both `[N, 4]` with the same `N`.

## Practical Examples

### Example 1

One box.

<!-- example: NodeV/reference/ops/encode_boxes_1.cpp -->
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
  // The offsets (dx, dy, dw, dh) that turn the anchor into the box: here a box shifted 2 right and wider.
  const auto anchor = pluss::make_series({0.0f, 0.0f, 10.0f, 10.0f}).reshape({1, 4});
  const auto box = pluss::make_series({2.0f, 0.0f, 14.0f, 10.0f}).reshape({1, 4});
  std::cout << values(insight::ops::encode_boxes(box, anchor)) << "\n";
}
```

Output

```text
0.3 0 0.1823216 0
```
<!-- /example -->

### Example 2

Weights.

<!-- example: NodeV/reference/ops/encode_boxes_2.cpp -->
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
  // weights scale the four offsets, as many detectors do to balance their losses.
  const auto anchor = pluss::make_series({0.0f, 0.0f, 10.0f, 10.0f}).reshape({1, 4});
  const auto box = pluss::make_series({2.0f, 0.0f, 14.0f, 10.0f}).reshape({1, 4});
  std::cout << values(insight::ops::encode_boxes(box, anchor, {10.0, 10.0, 5.0, 5.0})) << "\n";
}
```

Output

```text
3 0 0.911608 0
```
<!-- /example -->

### Example 3

Anchors that fit.

<!-- example: NodeV/reference/ops/encode_boxes_3.cpp -->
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
  // An anchor that is already the box needs no change.
  std::cout << values(insight::ops::encode_boxes(boxes3(), boxes3())) << "\n";
}
```

Output

```text
0 0 0 0 0 0 0 0 0 0 0 0
```
<!-- /example -->

### Example 4

A call that is refused.

<!-- example: NodeV/reference/ops/encode_boxes_4.cpp -->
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
  attempt([] { (void)insight::ops::encode_boxes(boxes3(), boxes3().slice(0, 0, 2)); });
}
```

Output

```text
insight::ops::encode_boxes: one anchor for each box
```
<!-- /example -->

## See Also

- [`ops::decode_boxes`](decode_boxes.md)
