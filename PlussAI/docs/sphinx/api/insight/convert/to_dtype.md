<!-- pluss-hand-authored -->

# `pluss::ai::insight::to_dtype`

Changes the type of an image, and with it the range of its values.

## Signature

```cpp
pluss::Series pluss::ai::insight::to_dtype(
    const pluss::Series& image, pluss::ScalarType dtype, bool scale = false);
```

## What It Does

Converts between `UInt8`, `UInt16`, `Float32` and `Float64`. What the numbers mean is up to `scale`.

With `scale` off the values are only converted: a `UInt8` 200 becomes a float 200, and a float 0.25 becomes the integer 0. With `scale` on, the value range follows the type: the integer types use their whole range (0 to 255, 0 to 65535) and the float types 0 to 1, so a picture means the same thing before and after. Use `scale` to prepare a decoded picture for a model (`UInt8` to `Float32`) and to turn a model's output back into something to save. A value that is not a whole number in an integer type is cut, not rounded: 0.25 of the range becomes 63 of 255.

## Parameters

`const pluss::Series& image`
: Any shape; usually `[channels, height, width]` or a batch of them.

`pluss::ScalarType dtype`
: The target: `UInt8`, `UInt16`, `Float32` or `Float64`.

`bool scale`
: `true` rescales the range as described; `false` (the default) converts the numbers as they are.

## Returns

A new Series of the target type with the shape of `image`.

## Errors

A `pluss::Error` when `dtype` is not one of the four types.

## Practical Examples

### Example 1

`UInt8` to `Float32`, with and without scale.

<!-- example: NodeV/reference/convert/to_dtype_1.cpp -->
```cpp
#include <pluss/ai/insight.h>
#include <pluss/tils.h>

#include <iostream>
#include <string>

namespace insight = pluss::ai::insight;

// Two pixels of three channels, as [3, 1, 2]: an orange (200, 90, 40) and a blue (30, 20, 230).
pluss::Series pixels() {
  return pluss::make_series({200, 30, 90, 20, 40, 230}).reshape({3, 1, 2}).to(pluss::ScalarType::UInt8);
}

// The values as text, in one line.
std::string values(const pluss::Series& x) {
  return pluss::tils::OutputEngine::join(x.to(pluss::ScalarType::Float32).flatten().items<float>(), " ");
}

int main() {
  // Without scale the numbers are only converted: 200 stays 200.
  const auto as_float = insight::to_dtype(pixels(), pluss::ScalarType::Float32);
  std::cout << values(as_float) << "\n";
  // With scale the range follows the type: UInt8 0..255 becomes Float32 0..1.
  std::cout << values(insight::to_dtype(pixels(), pluss::ScalarType::Float32, true)) << "\n";
}
```

Output

```text
200 30 90 20 40 230
0.7843138 0.11764707 0.3529412 0.078431375 0.15686275 0.90196085
```
<!-- /example -->

### Example 2

Float back to `UInt8`.

<!-- example: NodeV/reference/convert/to_dtype_2.cpp -->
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
  // Float32 0..1 back to UInt8: with scale the whole 0..255 range is used.
  const auto unit = pluss::make_series({0.0f, 0.25f, 0.5f, 1.0f}).reshape({1, 2, 2});
  std::cout << values(insight::to_dtype(unit, pluss::ScalarType::UInt8, true)) << "\n";
  // Without it the values are cut to integers: 0.25 becomes 0.
  std::cout << values(insight::to_dtype(unit, pluss::ScalarType::UInt8)) << "\n";
}
```

Output

```text
0 63 127 255
0 0 0 1
```
<!-- /example -->

### Example 3

Between the integer types.

<!-- example: NodeV/reference/convert/to_dtype_3.cpp -->
```cpp
#include <pluss/ai/insight.h>
#include <pluss/tils.h>

#include <iostream>
#include <string>

namespace insight = pluss::ai::insight;

// Two pixels of three channels, as [3, 1, 2]: an orange (200, 90, 40) and a blue (30, 20, 230).
pluss::Series pixels() {
  return pluss::make_series({200, 30, 90, 20, 40, 230}).reshape({3, 1, 2}).to(pluss::ScalarType::UInt8);
}

// The values as text, in one line.
std::string values(const pluss::Series& x) {
  return pluss::tils::OutputEngine::join(x.to(pluss::ScalarType::Float32).flatten().items<float>(), " ");
}

int main() {
  // The integer types use their whole range, so UInt8 and UInt16 convert by a factor of 257.
  const auto wide = insight::to_dtype(pixels(), pluss::ScalarType::UInt16, true);
  std::cout << values(wide) << "\n";
  std::cout << "back: " << values(insight::to_dtype(wide, pluss::ScalarType::UInt8, true)) << "\n";
}
```

Output

```text
51200 7680 23040 5120 10240 58880
back: 200 30 90 20 40 230
```
<!-- /example -->

### Example 4

`Float64` and a batch.

<!-- example: NodeV/reference/convert/to_dtype_4.cpp -->
```cpp
#include <pluss/ai/insight.h>
#include <pluss/tils.h>

#include <iostream>
#include <string>

namespace insight = pluss::ai::insight;

// Two pixels of three channels, as [3, 1, 2]: an orange (200, 90, 40) and a blue (30, 20, 230).
pluss::Series pixels() {
  return pluss::make_series({200, 30, 90, 20, 40, 230}).reshape({3, 1, 2}).to(pluss::ScalarType::UInt8);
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
  // Float64 is the same as Float32 in a wider type; a whole batch converts at once.
  const auto batch = pixels().unsqueeze(0);
  const auto out = insight::to_dtype(batch, pluss::ScalarType::Float64, true);
  std::cout << shape(out) << ", Float64 " << (out.scalar_type() == pluss::ScalarType::Float64) << "\n";
  std::cout << "highest " << values(out.max()) << "\n";
}
```

Output

```text
[1, 3, 1, 2], Float64 1
highest 0.9019608
```
<!-- /example -->

### Example 5

Values outside the range.

<!-- example: NodeV/reference/convert/to_dtype_5.cpp -->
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
  // Values outside the range of the target are held to it when scaling.
  const auto loud = pluss::make_series({-0.5f, 0.5f, 1.5f}).reshape({1, 1, 3});
  std::cout << values(insight::to_dtype(loud, pluss::ScalarType::UInt8, true)) << "\n";
}
```

Output

```text
0 127 255
```
<!-- /example -->

### Example 6

Types that are refused.

<!-- example: NodeV/reference/convert/to_dtype_6.cpp -->
```cpp
#include <pluss/ai/insight.h>

#include <iostream>

namespace insight = pluss::ai::insight;

// Two pixels of three channels, as [3, 1, 2]: an orange (200, 90, 40) and a blue (30, 20, 230).
pluss::Series pixels() {
  return pluss::make_series({200, 30, 90, 20, 40, 230}).reshape({3, 1, 2}).to(pluss::ScalarType::UInt8);
}

int main() {
  const auto attempt = [](const auto& call) {
    try {
      call();
    } catch (const pluss::Error& e) {
      std::cout << e.message() << "\n";
    }
  };
  attempt([] { (void)insight::to_dtype(pixels(), pluss::ScalarType::Int32); });
  attempt([] { (void)insight::to_dtype(pixels(), pluss::ScalarType::Bool, true); });
}
```

Output

```text
insight::to_dtype: supported dtypes are UInt8, UInt16, Float32 and Float64
insight::to_dtype: supported dtypes are UInt8, UInt16, Float32 and Float64
```
<!-- /example -->

## See Also

- [`normalize`](normalize.md)
- [`decode`](../io/decode.md)
