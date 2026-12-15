# `pluss::ai::insight::BoxFormat`

The ways of writing a box. [`ops::box_convert`](box_convert.md) takes two.

## Fields

### `Xyxy`

`x1, y1, x2, y2`: the top left and bottom right corners. The form every other function here takes.

### `Xywh`

`x, y, width, height`: the top left corner and the size.

### `Cxcywh`

`cx, cy, width, height`: the centre and the size.

## Practical Examples

### Example 1

One box in all three forms.

<!-- example: NodeV/reference/ops/BoxFormat_1.cpp -->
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
  // The same box in the three ways of writing it. A box from (10, 20) that is 30 wide and 40 tall:
  const auto corners = pluss::make_series({10.0f, 20.0f, 40.0f, 60.0f}).reshape({1, 4});
  std::cout << "Xyxy   " << values(corners) << "\n";
  std::cout << "Xywh   " << values(insight::ops::box_convert(corners, insight::ops::BoxFormat::Xyxy, insight::ops::BoxFormat::Xywh)) << "\n";
  std::cout << "Cxcywh " << values(insight::ops::box_convert(corners, insight::ops::BoxFormat::Xyxy, insight::ops::BoxFormat::Cxcywh)) << "\n";
}
```

Output

```text
Xyxy   10 20 40 60
Xywh   10 20 30 40
Cxcywh 25 40 30 40
```
<!-- /example -->

### Example 2

Back to corners.

<!-- example: NodeV/reference/ops/BoxFormat_2.cpp -->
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
  // Back again: converting from a format to itself changes nothing.
  const auto centred = pluss::make_series({25.0f, 40.0f, 30.0f, 40.0f}).reshape({1, 4});
  std::cout << values(insight::ops::box_convert(centred, insight::ops::BoxFormat::Cxcywh, insight::ops::BoxFormat::Xyxy)) << "\n";
  std::cout << values(insight::ops::box_convert(centred, insight::ops::BoxFormat::Cxcywh, insight::ops::BoxFormat::Cxcywh)) << "\n";
}
```

Output

```text
10 20 40 60
25 40 30 40
```
<!-- /example -->

## See Also

- [`ops::box_convert`](box_convert.md)
