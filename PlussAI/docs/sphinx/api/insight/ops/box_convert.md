<!-- pluss-hand-authored -->

# `pluss::ai::insight::ops::box_convert`

Writes boxes in another format.

## Signature

```cpp
pluss::Series pluss::ai::insight::ops::box_convert(
    const pluss::Series& boxes, pluss::ai::insight::ops::BoxFormat from,
    pluss::ai::insight::ops::BoxFormat to);
```

## What It Does

Changes how each box is written, between corners (`Xyxy`), top left corner and size (`Xywh`) and centre and size (`Cxcywh`). Annotation files and models each have a favourite, and every other function here takes corners. Converting to the same format returns the boxes as they are.

## Parameters

`const pluss::Series& boxes`
: `[N, 4]` floating point, in format `from`.

`pluss::ai::insight::ops::BoxFormat from`
: How `boxes` is written.

`pluss::ai::insight::ops::BoxFormat to`
: How you want them.

## Returns

A new `[N, 4]` Series in format `to`.

## Errors

A `pluss::Error` when `boxes` is not `[N, 4]` floating point.

## Practical Examples

### Example 1

Corners to the other two.

<!-- example: NodeV/reference/ops/box_convert_1.cpp -->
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
  const auto corners = boxes3();
  std::cout << "Xyxy -> Xywh   " << values(insight::ops::box_convert(corners, insight::ops::BoxFormat::Xyxy, insight::ops::BoxFormat::Xywh)) << "\n";
  std::cout << "Xyxy -> Cxcywh " << values(insight::ops::box_convert(corners, insight::ops::BoxFormat::Xyxy, insight::ops::BoxFormat::Cxcywh)) << "\n";
}
```

Output

```text
Xyxy -> Xywh   0 0 10 10 1 1 10 10 20 20 10 10
Xyxy -> Cxcywh 5 5 10 10 6 6 10 10 25 25 10 10
```
<!-- /example -->

### Example 2

Every pair, with a round trip.

<!-- example: NodeV/reference/ops/box_convert_2.cpp -->
```cpp
#include <pluss/ai/insight.h>

#include <iostream>

namespace insight = pluss::ai::insight;

int main() {
  // Every pair of formats, converting the same box and back: nothing is lost.
  using insight::ops::BoxFormat;
  const auto box = pluss::make_series({10.0f, 20.0f, 40.0f, 60.0f}).reshape({1, 4});
  for (const auto from : {BoxFormat::Xyxy, BoxFormat::Xywh, BoxFormat::Cxcywh}) {
    for (const auto to : {BoxFormat::Xyxy, BoxFormat::Xywh, BoxFormat::Cxcywh}) {
      const auto there = insight::ops::box_convert(box, BoxFormat::Xyxy, from);
      const auto back = insight::ops::box_convert(insight::ops::box_convert(there, from, to), to, BoxFormat::Xyxy);
      std::cout << back.equal(box) << " ";
    }
  }
  std::cout << "\n";
}
```

Output

```text
1 1 1 1 1 1 1 1 1
```
<!-- /example -->

### Example 3

No boxes.

<!-- example: NodeV/reference/ops/box_convert_3.cpp -->
```cpp
#include <pluss/ai/insight.h>
#include <pluss/tils.h>

#include <iostream>
#include <string>

namespace insight = pluss::ai::insight;

// The shape as text, e.g. [3, 64, 64].
std::string shape(const pluss::Series& x) {
  return "[" + pluss::tils::OutputEngine::join(x.sizes(), ", ") + "]";
}

int main() {
  // No boxes in, no boxes out.
  const auto none = pluss::series::zeros({0, 4}, pluss::ScalarType::Float32);
  std::cout << shape(insight::ops::box_convert(none, insight::ops::BoxFormat::Xyxy, insight::ops::BoxFormat::Xywh)) << "\n";
}
```

Output

```text
[0, 4]
```
<!-- /example -->

### Example 4

Calls that are refused.

<!-- example: NodeV/reference/ops/box_convert_4.cpp -->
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
  attempt([] { (void)insight::ops::box_convert(pluss::make_series({1.0f, 2.0f, 3.0f}).reshape({1, 3}), insight::ops::BoxFormat::Xyxy, insight::ops::BoxFormat::Xywh); });
  attempt([] { (void)insight::ops::box_convert(pluss::make_series({1, 2, 3, 4}).reshape({1, 4}).to(pluss::ScalarType::Int32), insight::ops::BoxFormat::Xyxy, insight::ops::BoxFormat::Xywh); });
}
```

Output

```text
insight::ops::box_convert: the last dimension holds four values
```
<!-- /example -->

## See Also

- [`BoxFormat`](BoxFormat.md)
- [`ops::box_area`](box_area.md)
