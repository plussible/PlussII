<!-- pluss-hand-authored -->

# `pluss::ai::insight::hflip`

Mirrors a picture left to right.

## Signature

```cpp
pluss::Series pluss::ai::insight::hflip(const pluss::Series& image);
pluss::ai::insight::Boxes pluss::ai::insight::hflip(const pluss::ai::insight::Boxes& boxes);
```

## What It Does

Mirrors the picture left to right. The `Boxes` form mirrors the boxes inside the same picture size, so that a box still covers the same object. Flipping twice gives back the picture. For a flip that happens only some of the time, see the random form.

## Parameters

`const pluss::Series& image`
: `[..., channels, height, width]`.

`const pluss::ai::insight::Boxes& boxes`
: Boxes with their picture's size.

## Returns

The mirrored picture, or the mirrored boxes.

## Errors

It raises no errors of its own.

## Practical Examples

### Example 1

A picture.

<!-- example: NodeV/reference/geometry/hflip_1.cpp -->
```cpp
#include <pluss/ai/insight.h>
#include <pluss/tils.h>

#include <iostream>
#include <string>

namespace insight = pluss::ai::insight;

// A grey picture of 4 x 6 pixels numbered 0 to 23, row by row.
pluss::Series numbers() {
  return pluss::series::arange(0, 24, pluss::Config{}.with_dtype(pluss::ScalarType::Float32)).reshape({1, 4, 6}).to(pluss::ScalarType::UInt8);
}

// The values as text, in one line.
std::string values(const pluss::Series& x) {
  return pluss::tils::OutputEngine::join(x.to(pluss::ScalarType::Float32).flatten().items<float>(), " ");
}

int main() {
  std::cout << values(numbers()) << "\n";
  std::cout << values(insight::hflip(numbers())) << "\n";
}
```

Output

```text
0 1 2 3 4 5 6 7 8 9 10 11 12 13 14 15 16 17 18 19 20 21 22 23
5 4 3 2 1 0 11 10 9 8 7 6 17 16 15 14 13 12 23 22 21 20 19 18
```
<!-- /example -->

### Example 2

Twice.

<!-- example: NodeV/reference/geometry/hflip_2.cpp -->
```cpp
#include <pluss/ai/insight.h>

#include <iostream>

namespace insight = pluss::ai::insight;

// A grey picture of 4 x 6 pixels numbered 0 to 23, row by row.
pluss::Series numbers() {
  return pluss::series::arange(0, 24, pluss::Config{}.with_dtype(pluss::ScalarType::Float32)).reshape({1, 4, 6}).to(pluss::ScalarType::UInt8);
}

int main() {
  // Flipping twice gives the picture back.
  std::cout << insight::hflip(insight::hflip(numbers())).equal(numbers()) << "\n";
}
```

Output

```text
1
```
<!-- /example -->

### Example 3

Boxes.

<!-- example: NodeV/reference/geometry/hflip_3.cpp -->
```cpp
#include <pluss/ai/insight.h>
#include <pluss/tils.h>

#include <iostream>
#include <string>

namespace insight = pluss::ai::insight;

// The boxes as corner values, with the size of the picture they belong to.
std::string show_boxes(const insight::Boxes& b) {
  return pluss::tils::OutputEngine::join(b.xyxy.to(pluss::ScalarType::Float32).flatten().items<float>(), " ") + " in " +
         std::to_string(b.height) + " x " + std::to_string(b.width);
}

int main() {
  const insight::Boxes top_left{pluss::make_series({0.0f, 0.0f, 2.0f, 1.0f}).reshape({1, 4}), 4, 6};
  std::cout << show_boxes(top_left) << "\n";
  std::cout << show_boxes(insight::hflip(top_left)) << "\n";
}
```

Output

```text
0 0 2 1 in 4 x 6
4 0 6 1 in 4 x 6
```
<!-- /example -->

## See Also

- [`random hflip`](../random/hflip.md)
- [`Boxes`](Boxes.md)
