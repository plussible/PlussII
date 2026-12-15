# `pluss::ai::insight::PadMode`

How the new pixels of a padded picture are filled. [`pad`](pad.md) takes one.

## Fields

### `Constant`

Every new pixel is the value you pass (0 by default).

### `Reflect`

The picture is mirrored at its edge, without repeating the edge pixel.

### `Replicate`

The edge pixel is repeated.

### `Circular`

The picture wraps round, as if its far edge were next to the near one.

## Practical Examples

### Example 1

All four modes.

<!-- example: NodeV/reference/geometry/PadMode_1.cpp -->
```cpp
#include <pluss/ai/insight.h>
#include <pluss/tils.h>

#include <iostream>
#include <string>
#include <utility>
#include <vector>

namespace insight = pluss::ai::insight;

// The values as text, in one line.
std::string values(const pluss::Series& x) {
  return pluss::tils::OutputEngine::join(x.to(pluss::ScalarType::Float32).flatten().items<float>(), " ");
}

int main() {
  // The four ways of filling new pixels, one column added on each side of a 1 x 3 row.
  const auto row = pluss::make_series({1.0f, 2.0f, 3.0f}).reshape({1, 1, 3});
  const std::vector<std::pair<std::string, insight::PadMode>> modes{
      {"Constant", insight::PadMode::Constant}, {"Reflect", insight::PadMode::Reflect},
      {"Replicate", insight::PadMode::Replicate}, {"Circular", insight::PadMode::Circular}};
  for (const auto& [name, mode] : modes) std::cout << name << ": " << values(insight::pad(row, {1, 1, 0, 0}, mode)) << "\n";
}
```

Output

```text
Constant: 0 1 2 3 0
Reflect: 2 1 2 3 2
Replicate: 1 1 2 3 3
Circular: 3 1 2 3 1
```
<!-- /example -->

### Example 2

The constant.

<!-- example: NodeV/reference/geometry/PadMode_2.cpp -->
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
  // Constant takes the value you give; the other modes ignore it.
  const auto row = pluss::make_series({1.0f, 2.0f, 3.0f}).reshape({1, 1, 3});
  std::cout << values(insight::pad(row, {1, 1, 0, 0}, insight::PadMode::Constant, 9.0)) << "\n";
  std::cout << values(insight::pad(row, {1, 1, 0, 0}, insight::PadMode::Reflect, 9.0)) << "\n";
}
```

Output

```text
9 1 2 3 9
2 1 2 3 2
```
<!-- /example -->

### Example 3

Padding beyond what reflection can fill.

<!-- example: NodeV/reference/geometry/PadMode_3.cpp -->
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
  const auto row = pluss::make_series({1.0f, 2.0f, 3.0f}).reshape({1, 1, 3});
  attempt([&] { (void)insight::pad(row, {3, 0, 0, 0}, insight::PadMode::Reflect); });
}
```

Output

```text
pluss::ai::pad: reflect padding must be smaller than the dimension (3)
```
<!-- /example -->

## See Also

- [`pad`](pad.md)
