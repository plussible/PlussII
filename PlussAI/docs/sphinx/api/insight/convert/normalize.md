<!-- pluss-hand-authored -->

# `pluss::ai::insight::normalize`

Shifts and scales each channel: (value - mean) / std.

## Signature

```cpp
pluss::Series pluss::ai::insight::normalize(
    const pluss::Series& image, pluss::RangeView<double> mean, pluss::RangeView<double> std);
```

## What It Does

Subtracts `mean` and divides by `std`, channel by channel, which is how most image models expect their input: values centred on zero with a spread near one. Pass the mean and standard deviation of the data the model was trained on. The image must be a floating type; convert a decoded picture first with [`to_dtype`](to_dtype.md) and `scale` on.

## Parameters

`const pluss::Series& image`
: A floating image, `[channels, height, width]` or a batch with a leading dimension.

`pluss::RangeView<double> mean`
: One value for all channels, or one per channel.

`pluss::RangeView<double> std`
: One value for all channels, or one per channel. None may be zero.

## Returns

A new Series of the shape and type of `image`.

## Errors

A `pluss::Error` when `image` is not a floating type, `mean` or `std` has a length other than 1 or the number of channels, or a `std` is zero.

## Practical Examples

### Example 1

Per-channel normalization.

<!-- example: NodeV/reference/convert/normalize_1.cpp -->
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
  // (value - mean) / std for each channel, as models are usually fed.
  const auto image = insight::to_dtype(pixels(), pluss::ScalarType::Float32, true);
  const auto out = insight::normalize(image, {0.5, 0.5, 0.5}, {0.25, 0.25, 0.25});
  std::cout << values(image) << "\n" << values(out) << "\n";
}
```

Output

```text
0.7843138 0.11764707 0.3529412 0.078431375 0.15686275 0.90196085
1.1372552 -1.5294118 -0.58823526 -1.6862745 -1.372549 1.6078434
```
<!-- /example -->

### Example 2

One value or one per channel.

<!-- example: NodeV/reference/convert/normalize_2.cpp -->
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
  // One value for all channels, or one per channel.
  const auto image = pluss::series::full({3, 1, 2}, 0.5, pluss::ScalarType::Float32);
  std::cout << "one value  " << values(insight::normalize(image, {0.5}, {2.0})) << "\n";
  std::cout << "per channel " << values(insight::normalize(image, {0.0, 0.25, 0.5}, {1.0, 0.5, 0.25})) << "\n";
}
```

Output

```text
one value  0 0 0 0 0 0
per channel 0.5 0.5 0.5 0.5 0 0
```
<!-- /example -->

### Example 3

A batch.

<!-- example: NodeV/reference/convert/normalize_3.cpp -->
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
  // Normalizing a batch applies the same channel values to every picture.
  const auto batch = pluss::series::ones({2, 3, 1, 2}, pluss::ScalarType::Float32);
  const auto out = insight::normalize(batch, {0.0, 0.5, 1.0}, {1.0, 1.0, 1.0});
  std::cout << shape(out) << "\n" << values(out) << "\n";
}
```

Output

```text
[2, 3, 1, 2]
1 1 0.5 0.5 0 0 1 1 0.5 0.5 0 0
```
<!-- /example -->

### Example 4

Calls that are refused.

<!-- example: NodeV/reference/convert/normalize_4.cpp -->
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
  const auto image = insight::to_dtype(pixels(), pluss::ScalarType::Float32, true);
  attempt([&] { (void)insight::normalize(pixels(), {0.5}, {0.5}); });
  attempt([&] { (void)insight::normalize(image, {0.5, 0.5}, {0.5, 0.5}); });
  attempt([&] { (void)insight::normalize(image, {0.5}, {0.0}); });
}
```

Output

```text
insight::normalize: expected a float image; convert it with to_dtype first
insight::normalize: mean needs one value or one per channel
insight::normalize: std holds a zero in the image's dtype
```
<!-- /example -->

## See Also

- [`to_dtype`](to_dtype.md)
