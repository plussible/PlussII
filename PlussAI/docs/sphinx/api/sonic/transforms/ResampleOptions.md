# `pluss::ai::sonic::ResampleOptions`

How [`resample`](resample.md) filters.

## Fields

### `filter_width`

`std::int64_t`, default 6. Zero crossings of the filter on each side. More gives a sharper edge between what is kept and what is removed, and costs more arithmetic per sample. Raise it when content close to the limit matters.

### `rolloff`

`double`, default 0.99. Where the filter cuts, as a share of the highest frequency the lower rate can hold. It must be above 0 and at most 1. Lower it to remove more of what lies near the limit.

## Practical Examples

### Example 1

The defaults.

<!-- example: NodeA/reference/transforms/ResampleOptions_1.cpp -->
```cpp
#include <pluss/ai/sonic.h>

#include <iostream>

namespace sonic = pluss::ai::sonic;

int main() {
  const sonic::ResampleOptions defaults;
  std::cout << "filter_width " << defaults.filter_width << "\n";
  std::cout << "rolloff " << defaults.rolloff << "\n";
}
```

Output

```text
filter_width 6
rolloff 0.99
```
<!-- /example -->

### Example 2

A tone just above the limit, removed better by a wider filter.

<!-- example: NodeA/reference/transforms/ResampleOptions_2.cpp -->
```cpp
#include <pluss/ai/sonic.h>

#include <cstdint>
#include <iostream>
#include <numbers>

namespace sonic = pluss::ai::sonic;

// A pure tone at 8000 samples a second.
pluss::Series tone(double hertz, std::int64_t samples) {
  const auto at = pluss::series::arange(0, samples, pluss::Config{}.with_dtype(pluss::ScalarType::Float32));
  return (at * (2.0 * std::numbers::pi * hertz / 8000.0)).sin() * 0.5;
}

int main() {
  // More zero crossings give a sharper edge between what is kept and what is removed.
  const pluss::Series wave = tone(2200.0, 8000);  // just above what 4000 samples a second can hold
  for (const std::int64_t width : {2, 6, 64}) {
    const pluss::Series out = sonic::resample(wave, 8000, 4000, {.filter_width = width});
    std::cout << "width " << width << ": left over " << out.slice(-1, 100, 3900).abs().max().item<float>() << "\n";
  }
}
```

Output

```text
width 2: left over 0.195089
width 6: left over 0.0983034
width 64: left over 0.000183433
```
<!-- /example -->

### Example 3

A tone just below the limit, lowered by a smaller rolloff.

<!-- example: NodeA/reference/transforms/ResampleOptions_3.cpp -->
```cpp
#include <pluss/ai/sonic.h>

#include <cstdint>
#include <iostream>
#include <numbers>

namespace sonic = pluss::ai::sonic;

// A pure tone at 8000 samples a second.
pluss::Series tone(double hertz, std::int64_t samples) {
  const auto at = pluss::series::arange(0, samples, pluss::Config{}.with_dtype(pluss::ScalarType::Float32));
  return (at * (2.0 * std::numbers::pi * hertz / 8000.0)).sin() * 0.5;
}

int main() {
  // A lower rolloff starts cutting earlier, which also lowers high tones that could have been kept.
  const pluss::Series wave = tone(1800.0, 8000);
  for (const double rolloff : {0.99, 0.9, 0.8}) {
    const pluss::Series out = sonic::resample(wave, 8000, 4000, {.rolloff = rolloff});
    std::cout << "rolloff " << rolloff << ": largest sample " << out.slice(-1, 100, 3900).abs().max().item<float>()
              << "\n";
  }
}
```

Output

```text
rolloff 0.99: largest sample 0.378108
rolloff 0.9: largest sample 0.25009
rolloff 0.8: largest sample 0.0833657
```
<!-- /example -->

## See Also

- [`resample`](resample.md)
