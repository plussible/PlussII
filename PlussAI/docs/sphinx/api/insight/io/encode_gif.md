<!-- pluss-hand-authored -->

# `pluss::ai::insight::encode_gif`

Encodes a picture or an animation as a GIF file.

## Signature

```cpp
pluss::Series pluss::ai::insight::encode_gif(
    const pluss::Series& image, int delay = 100);
```

## What It Does

One picture, or an animation that shows each frame for `delay` milliseconds and repeats. A GIF holds at most 256 colours for the whole file: with more, the nearest of 256 chosen ones is stored, so GIF suits drawings and is a poor choice for photographs.

## Parameters

`const pluss::Series& image`
: `[1 or 3, height, width]` for one picture, or `[frames, 1 or 3, height, width]` for an animation; `UInt8`.

`int delay`
: Milliseconds each frame is shown, 0 or more. It is stored for a single picture too.

## Returns

The bytes of the file, a one-dimensional `UInt8` Series.

## Errors

A `pluss::Error` when `delay` is negative, the pictures do not have 1 or 3 channels, or they are not `UInt8`.

## Practical Examples

### Example 1

One picture.

<!-- example: NodeV/reference/io/encode_gif_1.cpp -->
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
  // One picture. A GIF holds at most 256 colours; this one has few, so nothing changes.
  const auto flat = pluss::series::full({3, 8, 8}, 200.0, pluss::ScalarType::UInt8);
  const auto back = insight::decode(insight::encode_gif(flat));
  std::cout << shape(back) << ", same values " << back.equal(flat) << "\n";
  std::cout << "a different delay changes the file: " << !insight::encode_gif(flat, 50).equal(insight::encode_gif(flat, 100)) << "\n";
}
```

Output

```text
[3, 8, 8], same values 1
a different delay changes the file: 1
```
<!-- /example -->

### Example 2

An animation.

<!-- example: NodeV/reference/io/encode_gif_2.cpp -->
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
  // An animation: [frames, channels, height, width]. delay is how long each frame shows, in milliseconds.
  const auto still = picture().slice(0, 0, 1).unsqueeze(0);
  const auto frames = pluss::series::zeros({4, 1, 4, 6}, pluss::ScalarType::UInt8) + still;
  for (const int delay : {50, 100}) {
    const auto file = insight::encode_gif(frames.contiguous(), delay);
    std::cout << "delay " << delay << " ms: " << shape(insight::decode(file)) << "\n";
  }
  std::cout << "a different delay changes the file: " << !insight::encode_gif(frames.contiguous(), 50).equal(insight::encode_gif(frames.contiguous(), 100)) << "\n";
}
```

Output

```text
delay 50 ms: [4, 3, 4, 6]
delay 100 ms: [4, 3, 4, 6]
a different delay changes the file: 1
```
<!-- /example -->

### Example 3

More than 256 colours.

<!-- example: NodeV/reference/io/encode_gif_3.cpp -->
```cpp
#include <pluss/ai/insight.h>
#include <pluss/tils.h>

#include <iostream>
#include <string>

namespace insight = pluss::ai::insight;

// A colour picture of 64 x 64 pixels: red grows to the right, blue downwards, green is half of each.
pluss::Series scene() {
  const auto ramp = pluss::series::arange(0, 64, pluss::Config{}.with_dtype(pluss::ScalarType::Float32)) * 4.0f;
  const auto share = pluss::make_series({1.0f, 0.5f, 0.0f}).reshape({3, 1, 1});
  return (ramp.reshape({1, 1, 64}) * share + ramp.reshape({1, 64, 1}) * (share * -1.0f + 1.0f)).to(pluss::ScalarType::UInt8);
}

// The shape as text, e.g. [3, 64, 64].
std::string shape(const pluss::Series& x) {
  return "[" + pluss::tils::OutputEngine::join(x.sizes(), ", ") + "]";
}

// How far two pictures are apart: the mean absolute difference of their values.
double error_of(const pluss::Series& a, const pluss::Series& b) {
  return (a.to(pluss::ScalarType::Float32) - b.to(pluss::ScalarType::Float32)).abs().mean().item<float>();
}

int main() {
  // More than 256 colours: the nearest of 256 chosen ones is stored, so values change a little.
  const auto back = insight::decode(insight::encode_gif(scene()));
  std::cout << shape(back) << ", same values " << back.equal(scene()) << ", mean difference " << error_of(back, scene()) << "\n";
}
```

Output

```text
[3, 64, 64], same values 0, mean difference 3.5
```
<!-- /example -->

### Example 4

Calls that are refused.

<!-- example: NodeV/reference/io/encode_gif_4.cpp -->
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
  attempt([] { (void)insight::encode_gif(picture(), -1); });
  attempt([] { (void)insight::encode_gif(picture().slice(0, 0, 2)); });
  attempt([] { (void)insight::encode_gif(picture().to(pluss::ScalarType::Float32)); });
}
```

Output

```text
insight::encode_gif: the delay cannot be negative
insight::encode_gif: expected UInt8 pictures with 1 or 3 channels
insight::encode_gif: expected UInt8 pictures with 1 or 3 channels
```
<!-- /example -->

## See Also

- [`decode`](decode.md)
- [`save`](save.md)
