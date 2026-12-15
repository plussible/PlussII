<!-- pluss-hand-authored -->

# `pluss::ai::sonic::deltas`

How features change from one frame to the next.

## Signature

```cpp
pluss::Series pluss::ai::sonic::deltas(const pluss::Series& features, std::int64_t window = 5);
```

## What It Does

Fits a line through `window` neighbouring frames and returns its slope at each frame, along the last dimension. The
ends repeat the edge value. Models often take features together with their deltas, and the deltas of those, which tell
them how the sound is moving.

## Parameters

`const pluss::Series& features`
: Floating values, `[..., frames]`.

`std::int64_t window`
: The frames the slope is fitted over, at least 3. An even number counts as the odd number below it.

## Returns

A Series of the input's shape and type.

## Errors

A `pluss::Error` when `window` is below 3 or the input is not floating.

## Practical Examples

### Example 1

The slope of a straight ramp.

<!-- example: NodeA/reference/features/deltas_1.cpp -->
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
  const pluss::Series ramp = pluss::make_series({0.0f, 1.0f, 2.0f, 3.0f, 4.0f, 5.0f, 6.0f});

  std::cout << values(sonic::deltas(ramp)) << "\n";
}
```

Output

```text
0.5 0.8 1 1 1 0.8 0.5
```
<!-- /example -->

### Example 2

Three window widths over a step.

<!-- example: NodeA/reference/features/deltas_2.cpp -->
```cpp
#include <pluss/ai/sonic.h>
#include <pluss/tils.h>

#include <cstdint>
#include <iostream>
#include <string>

namespace sonic = pluss::ai::sonic;

// The values as text, in one line.
std::string values(const pluss::Series& x) {
  return pluss::tils::OutputEngine::join(x.to(pluss::ScalarType::Float32).flatten().items<float>(), " ");
}

int main() {
  // A wider window smooths the slope around a single step.
  const pluss::Series step = pluss::make_series({0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 1.0f, 1.0f});
  for (const std::int64_t window : {3, 5, 7}) {
    std::cout << window << ": " << values(sonic::deltas(step, window)) << "\n";
  }
}
```

Output

```text
3: 0 0 0 0.5 0.5 0 0 0
5: 0 0 0.2 0.3 0.3 0.2 0 0
7: 0 0.10714286 0.17857143 0.21428572 0.21428572 0.17857143 0.10714286 0
```
<!-- /example -->

### Example 3

A feature matrix, once and twice.

<!-- example: NodeA/reference/features/deltas_3.cpp -->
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

// The shape as text, e.g. [2, 40, 51].
std::string shape(const pluss::Series& x) {
  return "[" + pluss::tils::OutputEngine::join(x.sizes(), ", ") + "]";
}

int main() {
  // Applied to each row of a feature matrix; twice for the change of the change.
  const pluss::Series features = pluss::make_series({0.0f, 1.0f, 4.0f, 9.0f, 16.0f, 5.0f, 5.0f, 5.0f, 5.0f, 5.0f}).reshape({2, 5});
  const pluss::Series first = sonic::deltas(features, 3);
  const pluss::Series second = sonic::deltas(first, 3);
  std::cout << shape(first) << "\n" << values(first) << "\n" << values(second) << "\n";
}
```

Output

```text
[2, 5]
0.5 2 4 6 3.5 0 0 0 0 0
0.75 1.75 2 -0.25 -1.25 0 0 0 0 0
```
<!-- /example -->

### Example 4

The errors.

<!-- example: NodeA/reference/features/deltas_4.cpp -->
```cpp
#include <pluss/ai/sonic.h>

#include <cstdint>
#include <iostream>

namespace sonic = pluss::ai::sonic;

int main() {
  const auto attempt = [](const pluss::Series& x, std::int64_t window) {
    try {
      sonic::deltas(x, window);
    } catch (const pluss::Error& e) {
      std::cout << e.message() << "\n";
    }
  };
  attempt(pluss::make_series({1.0f, 2.0f}), 2);
  attempt(pluss::make_series({1, 2}), 5);
}
```

Output

```text
sonic::deltas: window must be at least 3.
sonic::deltas: the waveform is int64; it must be floating. Load it normalised, or convert and scale it yourself.
```
<!-- /example -->

## See Also

- [`mfcc`](mfcc.md)
