<!-- pluss-hand-authored -->

# `pluss::ai::insight::draw::grid`

Lays pictures side by side.

## Signature

```cpp
pluss::Series pluss::ai::insight::draw::grid(
    const pluss::Series& images, std::int64_t columns = 8, std::int64_t padding = 2,
    double fill = 0);
```

## What It Does

Puts the pictures of a batch in rows of `columns`, with `padding` pixels of `fill` between them and around the whole. Use it to look at a batch, for instance before and after an augmentation. The last row is completed with `fill`.

## Parameters

`const pluss::Series& images`
: `[N, channels, height, width]`, at least one picture.

`std::int64_t columns`
: Pictures to a row, positive.

`std::int64_t padding`
: Pixels around each picture, 0 or more.

`double fill`
: The value of the padding.

## Returns

One picture with the whole batch.

## Errors

A `pluss::Error` when `images` is not four-dimensional with a picture, `columns` is not positive, or `padding` is negative.

## Practical Examples

### Example 1

A row of pictures.

<!-- example: NodeV/reference/draw/grid_1.cpp -->
```cpp
#include <pluss/ai/insight.h>
#include <pluss/tils.h>

#include <iostream>
#include <string>

namespace insight = pluss::ai::insight;

// A small colour picture of 4 x 6 pixels: a ramp in each of three channels.
pluss::Series picture() {
  const auto at = pluss::series::arange(0, 72, pluss::Config{}.with_dtype(pluss::ScalarType::Float32));
  return (at * 3.0f).reshape({3, 4, 6}).to(pluss::ScalarType::UInt8);
}

// The shape as text, e.g. [3, 64, 64].
std::string shape(const pluss::Series& x) {
  return "[" + pluss::tils::OutputEngine::join(x.sizes(), ", ") + "]";
}

int main() {
  // Three pictures of 4 x 6 side by side, with 2 pixels of black around each.
  const auto pictures = picture().unsqueeze(0).expand({3, 3, 4, 6}).contiguous();
  const auto out = insight::draw::grid(pictures);
  std::cout << shape(out) << "\n";
}
```

Output

```text
[3, 8, 26]
```
<!-- /example -->

### Example 2

Columns.

<!-- example: NodeV/reference/draw/grid_2.cpp -->
```cpp
#include <pluss/ai/insight.h>
#include <pluss/tils.h>

#include <iostream>
#include <string>

namespace insight = pluss::ai::insight;

// A small colour picture of 4 x 6 pixels: a ramp in each of three channels.
pluss::Series picture() {
  const auto at = pluss::series::arange(0, 72, pluss::Config{}.with_dtype(pluss::ScalarType::Float32));
  return (at * 3.0f).reshape({3, 4, 6}).to(pluss::ScalarType::UInt8);
}

// The shape as text, e.g. [3, 64, 64].
std::string shape(const pluss::Series& x) {
  return "[" + pluss::tils::OutputEngine::join(x.sizes(), ", ") + "]";
}

int main() {
  // columns sets how many are in a row: 3 pictures, 2 columns, so two rows with a gap.
  const auto pictures = picture().unsqueeze(0).expand({3, 3, 4, 6}).contiguous();
  std::cout << shape(insight::draw::grid(pictures, 2)) << "\n";
  std::cout << shape(insight::draw::grid(pictures, 1)) << "\n";
}
```

Output

```text
[3, 14, 18]
[3, 20, 10]
```
<!-- /example -->

### Example 3

Padding and fill.

<!-- example: NodeV/reference/draw/grid_3.cpp -->
```cpp
#include <pluss/ai/insight.h>

#include <iomanip>
#include <iostream>
#include <sstream>

namespace insight = pluss::ai::insight;

// Channel `channel` of a picture as rows of numbers.
std::string rows(const pluss::Series& image, std::int64_t channel = 0) {
  const auto plane = image.select(0, channel).to(pluss::ScalarType::Float32).contiguous();
  const auto v = plane.flatten().items<float>();
  std::ostringstream out;
  for (std::int64_t r = 0; r < plane.size(0); ++r) {
    for (std::int64_t c = 0; c < plane.size(1); ++c) out << std::setw(4) << static_cast<int>(v[r * plane.size(1) + c]);
    out << "\n";
  }
  return out.str();
}

int main() {
  // padding and fill: no gap, then a white one of 1 pixel.
  const auto pictures = pluss::series::full({2, 1, 2, 2}, 100.0, pluss::ScalarType::UInt8);
  std::cout << rows(insight::draw::grid(pictures, 2, 0));
  std::cout << rows(insight::draw::grid(pictures, 2, 1, 255.0));
}
```

Output

```text
 100 100 100 100
 100 100 100 100
 255 255 255 255 255 255 255
 255 100 100 255 100 100 255
 255 100 100 255 100 100 255
 255 255 255 255 255 255 255
```
<!-- /example -->

### Example 4

Calls that are refused.

<!-- example: NodeV/reference/draw/grid_4.cpp -->
```cpp
#include <pluss/ai/insight.h>

#include <iostream>

namespace insight = pluss::ai::insight;

// A small colour picture of 4 x 6 pixels: a ramp in each of three channels.
pluss::Series picture() {
  const auto at = pluss::series::arange(0, 72, pluss::Config{}.with_dtype(pluss::ScalarType::Float32));
  return (at * 3.0f).reshape({3, 4, 6}).to(pluss::ScalarType::UInt8);
}

int main() {
  const auto attempt = [](const auto& call) {
    try {
      call();
    } catch (const pluss::Error& e) {
      std::cout << e.message() << "\n";
    }
  };
  attempt([] { (void)insight::draw::grid(picture()); });
  attempt([] { (void)insight::draw::grid(picture().unsqueeze(0), 0); });
}
```

Output

```text
insight::draw::grid: expected pictures shaped [N, channels, height, width]
insight::draw::grid: columns must be positive and padding not negative
```
<!-- /example -->

## See Also

- [`draw::boxes`](boxes.md)
