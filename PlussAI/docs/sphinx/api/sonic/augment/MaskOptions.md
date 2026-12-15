# `pluss::ai::sonic::MaskOptions`

The band blanked by [`mask_frequency`](mask_frequency.md) and [`mask_time`](mask_time.md).

## Fields

### `max_width`

`std::int64_t`, default 0. The width is drawn below this. 0 blanks nothing.

### `value`

`double`, default 0. What the hidden part is set to.

### `each`

`bool`, default `false`. Draw a separate band for every matrix of a batch instead of one for all.

### `seed`

`std::uint64_t`, default 0, meaning follow pluss's seed. Another value fixes the band of this call.

## Practical Examples

### Example 1

The defaults.

<!-- example: NodeA/reference/augment/MaskOptions_1.cpp -->
```cpp
#include <pluss/ai/sonic.h>

#include <iostream>

namespace sonic = pluss::ai::sonic;

int main() {
  const sonic::MaskOptions o;
  std::cout << "max_width " << o.max_width << ", value " << o.value << ", each " << o.each << ", seed " << o.seed << "\n";
  // A width of 0 changes nothing.
  std::cout << sonic::mask_time(pluss::series::ones({2, 4}), o).sum().item<float>() << "\n";
}
```

Output

```text
max_width 0, value 0, each 0, seed 0
8
```
<!-- /example -->

### Example 2

The widths drawn.

<!-- example: NodeA/reference/augment/MaskOptions_2.cpp -->
```cpp
#include <pluss/ai/sonic.h>

#include <cstdint>
#include <iostream>

namespace sonic = pluss::ai::sonic;

int main() {
  // Widths are drawn below max_width.
  const pluss::Series features = pluss::series::ones({1, 100});
  for (std::uint64_t seed = 1; seed <= 4; ++seed) {
    const pluss::Series masked = sonic::mask_time(features, {.max_width = 20, .seed = seed});
    std::cout << "seed " << seed << ": " << (masked == 0.0f).sum().item<std::int64_t>() << " frames blanked\n";
  }
}
```

Output

```text
seed 1: 2 frames blanked
seed 2: 18 frames blanked
seed 3: 11 frames blanked
seed 4: 15 frames blanked
```
<!-- /example -->

### Example 3

The fill value.

<!-- example: NodeA/reference/augment/MaskOptions_3.cpp -->
```cpp
#include <pluss/ai/sonic.h>
#include <pluss/tils.h>

#include <iostream>
#include <string>

namespace sonic = pluss::ai::sonic;

// The values as text, in one line.
std::string values(const pluss::Series& x) {
  return pluss::tils::OutputEngine::join(x.to(pluss::ScalarType::Float32).flatten().items<float>(), " ");
}

int main() {
  // The value used for the hidden part, for example the mean of the features.
  const pluss::Series features = pluss::make_series({1.0f, 2.0f, 3.0f, 4.0f, 5.0f, 6.0f, 7.0f, 8.0f}).reshape({1, 8});
  const double fill = features.mean().item<float>();
  std::cout << values(sonic::mask_time(features, {.max_width = 4, .value = fill, .seed = 2})) << "\n";
}
```

Output

```text
1 2 3 4.5 4.5 4.5 7 8
```
<!-- /example -->

## See Also

- [`mask_frequency`](mask_frequency.md)
- [`mask_time`](mask_time.md)
