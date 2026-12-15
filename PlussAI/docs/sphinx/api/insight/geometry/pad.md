<!-- pluss-hand-authored -->

# `pluss::ai::insight::pad`

Adds pixels around a picture, or removes them.

## Signature

```cpp
pluss::Series pluss::ai::insight::pad(
    const pluss::Series& input, std::array<std::int64_t, 4> padding,
    pluss::ai::insight::PadMode mode = pluss::ai::insight::PadMode::Constant, double value = 0.0);
```

## What It Does

Grows the last two dimensions, the height and the width, by `padding` pixels on each side, and fills the new pixels as `mode` says. A negative amount removes that many pixels from that side instead. It works on any picture or batch because only the last two dimensions are touched, and it is the same function as `pluss::ai::pad`.

## Parameters

`const pluss::Series& input`
: A picture or batch; at least two dimensions.

`std::array<std::int64_t, 4> padding`
: `{left, right, top, bottom}`, in pixels. Negative removes.

`pluss::ai::insight::PadMode mode`
: How new pixels are filled. See [`PadMode`](PadMode.md).

`double value`
: The fill for `Constant`; ignored by the other modes.

## Returns

A new Series, taller and wider by the amounts given.

## Errors

A `pluss::Error` when `input` has fewer than two dimensions, an amount removes more pixels than there are, or `Reflect` is asked to add as many pixels as the picture is wide or tall, or more.

## Practical Examples

### Example 1

Padding the four sides.

<!-- example: NodeV/reference/geometry/pad_1.cpp -->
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
  // padding is {left, right, top, bottom}: 1 left, 2 right, 1 above, 0 below.
  const auto image = pluss::make_series({1.0f, 2.0f, 3.0f, 4.0f}).reshape({1, 2, 2});
  const auto out = insight::pad(image, {1, 2, 1, 0});
  std::cout << shape(out) << "\n" << values(out) << "\n";
}
```

Output

```text
[1, 3, 5]
0 0 0 0 0 0 1 2 0 0 0 3 4 0 0
```
<!-- /example -->

### Example 2

A constant fill.

<!-- example: NodeV/reference/geometry/pad_2.cpp -->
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
  // A fill value other than 0, for pictures in 0..255.
  const auto image = pluss::series::full({1, 1, 2}, 100.0, pluss::ScalarType::UInt8);
  std::cout << values(insight::pad(image, {1, 1, 1, 1}, insight::PadMode::Constant, 255.0)) << "\n";
}
```

Output

```text
255 255 255 255 255 100 100 255 255 255 255 255
```
<!-- /example -->

### Example 3

Negative amounts.

<!-- example: NodeV/reference/geometry/pad_3.cpp -->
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

// The shape as text, e.g. [3, 64, 64].
std::string shape(const pluss::Series& x) {
  return "[" + pluss::tils::OutputEngine::join(x.sizes(), ", ") + "]";
}

int main() {
  // A negative amount removes pixels instead.
  const auto out = insight::pad(numbers(), {-1, -2, 0, -1});
  std::cout << shape(out) << "\n" << values(out) << "\n";
}
```

Output

```text
[1, 3, 3]
1 2 3 7 8 9 13 14 15
```
<!-- /example -->

### Example 4

Replicate and circular.

<!-- example: NodeV/reference/geometry/pad_4.cpp -->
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
  // The other modes on a 2 x 3 picture, padded one pixel all round.
  const auto image = pluss::make_series({1.0f, 2.0f, 3.0f, 4.0f, 5.0f, 6.0f}).reshape({1, 2, 3});
  std::cout << "Replicate\n" << values(insight::pad(image, {1, 1, 1, 1}, insight::PadMode::Replicate)) << "\n";
  std::cout << "Circular\n" << values(insight::pad(image, {1, 1, 1, 1}, insight::PadMode::Circular)) << "\n";
}
```

Output

```text
Replicate
1 1 2 3 3 1 1 2 3 3 4 4 5 6 6 4 4 5 6 6
Circular
6 4 5 6 4 3 1 2 3 1 6 4 5 6 4 3 1 2 3 1
```
<!-- /example -->

### Example 5

Calls that are refused.

<!-- example: NodeV/reference/geometry/pad_5.cpp -->
```cpp
#include <pluss/ai/insight.h>

#include <iostream>

namespace insight = pluss::ai::insight;

// A grey picture of 4 x 6 pixels numbered 0 to 23, row by row.
pluss::Series numbers() {
  return pluss::series::arange(0, 24, pluss::Config{}.with_dtype(pluss::ScalarType::Float32)).reshape({1, 4, 6}).to(pluss::ScalarType::UInt8);
}

int main() {
  const auto attempt = [](const auto& call) {
    try {
      call();
    } catch (const pluss::Error& e) {
      std::cout << e.message() << "\n";
    }
  };
  attempt([] { (void)insight::pad(pluss::make_series({1.0f, 2.0f}), {1, 1, 0, 0}); });
  attempt([] { (void)insight::pad(numbers(), {-9, 0, 0, 0}); });
}
```

Output

```text
pluss::ai::pad: expected at least two dimensions
pluss::ai::pad: nothing would be left of a dimension of size 6
```
<!-- /example -->

## See Also

- [`PadMode`](PadMode.md)
- [`crop`](crop.md)
