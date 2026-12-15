# `pluss::ai::insight::CropRange`

The windows [`random::resized_crop`](resized_crop.md) draws.

## Fields

### `scale`

`std::array<double, 2>`, default `{0.08, 1.0}`. The window's share of the picture's area, drawn from this range.

### `ratio`

`std::array<double, 2>`, default `{3/4, 4/3}`. The window's width over its height, drawn from this range.

## Practical Examples

### Example 1

The defaults.

<!-- example: NodeV/reference/random/CropRange_1.cpp -->
```cpp
#include <pluss/ai/insight.h>

#include <iostream>

namespace insight = pluss::ai::insight;

int main() {
  const insight::CropRange defaults;
  std::cout << "scale " << defaults.scale[0] << " to " << defaults.scale[1] << ", ratio " << defaults.ratio[0] << " to " << defaults.ratio[1] << "\n";
}
```

Output

```text
scale 0.08 to 1, ratio 0.75 to 1.33333
```
<!-- /example -->

### Example 2

A fixed share of the area.

<!-- example: NodeV/reference/random/CropRange_2.cpp -->
```cpp
#include <pluss/ai/insight.h>

#include <cstdint>
#include <iostream>
#include <string>

namespace insight = pluss::ai::insight;

int main() {
  // A picture whose values say where each pixel is: value = row * 64 + column. A 2 x 2 nearest resize of the window
  // then picks four pixels, and their values give their places.
  const auto where = pluss::series::arange(0, 4096, pluss::Config{}.with_dtype(pluss::ScalarType::Float32)).reshape({1, 64, 64});
  const auto picked = [&](const insight::CropRange& range, std::uint64_t seed) {
    const auto v = insight::random::resized_crop(where, {2, 2}, range, {.mode = insight::InterpolationMode::Nearest}, seed).flatten().items<float>();
    return std::to_string(int(v[0]) / 64) + "," + std::to_string(int(v[0]) % 64) + " to " + std::to_string(int(v[3]) / 64) + "," + std::to_string(int(v[3]) % 64);
  };
  // A window of a quarter of the area, square: about 32 x 32, so the picked pixels are 16 apart.
  for (const std::uint64_t seed : {1, 2, 3}) {
    std::cout << "seed " << seed << ": row,column " << picked({.scale = {0.25, 0.25}, .ratio = {1.0, 1.0}}, seed) << "\n";
  }
}
```

Output

```text
seed 1: row,column 4,4 to 20,20
seed 2: row,column 29,28 to 45,44
seed 3: row,column 18,6 to 34,22
```
<!-- /example -->

### Example 3

A fixed shape.

<!-- example: NodeV/reference/random/CropRange_3.cpp -->
```cpp
#include <pluss/ai/insight.h>

#include <cstdint>
#include <iostream>
#include <string>

namespace insight = pluss::ai::insight;

int main() {
  // A picture whose values say where each pixel is: value = row * 64 + column. A 2 x 2 nearest resize of the window
  // then picks four pixels, and their values give their places.
  const auto where = pluss::series::arange(0, 4096, pluss::Config{}.with_dtype(pluss::ScalarType::Float32)).reshape({1, 64, 64});
  const auto picked = [&](const insight::CropRange& range, std::uint64_t seed) {
    const auto v = insight::random::resized_crop(where, {2, 2}, range, {.mode = insight::InterpolationMode::Nearest}, seed).flatten().items<float>();
    return std::to_string(int(v[0]) / 64) + "," + std::to_string(int(v[0]) % 64) + " to " + std::to_string(int(v[3]) / 64) + "," + std::to_string(int(v[3]) % 64);
  };
  // The same area, twice as wide as tall: about 22 tall and 45 wide, so the picked rows are about 11 apart and the columns about 22.
  for (const std::uint64_t seed : {1, 2, 3}) {
    std::cout << "seed " << seed << ": row,column " << picked({.scale = {0.25, 0.25}, .ratio = {2.0, 2.0}}, seed) << "\n";
  }
}
```

Output

```text
seed 1: row,column 5,2 to 16,24
seed 2: row,column 37,17 to 48,39
seed 3: row,column 23,3 to 34,25
```
<!-- /example -->

## See Also

- [`random::resized_crop`](resized_crop.md)
