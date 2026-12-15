<!-- pluss-hand-authored -->

# `pluss::ai::sonic::mulaw_decode`

Turns mu-law codes back into samples.

## Signature

```cpp
pluss::Series pluss::ai::sonic::mulaw_decode(
    const pluss::Series& codes, std::int64_t levels = 256,
    pluss::ScalarType type = pluss::ScalarType::Float32);
```

## What It Does

Maps codes `0 .. levels - 1` back to samples in -1..1. The result is close to what was encoded, not equal to it:
the more levels, the closer. Decode with the same `levels` you encoded with.

## Parameters

`const pluss::Series& codes`
: The codes, usually from [`mulaw_encode`](mulaw_encode.md).

`std::int64_t levels`
: The number of levels the codes were made with.

`pluss::ScalarType type`
: The floating type of the result.

## Returns

A floating Series of the codes' shape.

## Errors

A `pluss::Error` when `levels` is below 2 or `type` is not floating.

## Practical Examples

### Example 1

Encode and decode a few samples.

<!-- example: NodeA/reference/transforms/mulaw_decode_1.cpp -->
```cpp
#include <pluss/ai/sonic.h>
#include <pluss/tils.h>

#include <cstdint>
#include <iostream>
#include <string>

namespace sonic = pluss::ai::sonic;

// The samples as text, in one line.
std::string values(const pluss::Series& x) {
  using pluss::tils::OutputEngine;
  return x.is_floating_point()
             ? OutputEngine::join(x.to(pluss::ScalarType::Float32).flatten().items<float>(), " ")
             : OutputEngine::join(x.to(pluss::ScalarType::Int64).flatten().items<std::int64_t>(), " ");
}

int main() {
  const pluss::Series wave = pluss::make_series({-1.0f, -0.5f, 0.0f, 0.5f, 1.0f});

  const pluss::Series codes = sonic::mulaw_encode(wave);
  const pluss::Series back = sonic::mulaw_decode(codes);

  std::cout << "codes " << values(codes) << "\n";
  std::cout << "back  " << values(back) << "\n";
}
```

Output

```text
codes 0 16 128 239 255
back  -1 -0.4966767 8.621309e-05 0.49667698 1
```
<!-- /example -->

### Example 2

The largest round-trip error for three numbers of levels, decoded in Float64.

<!-- example: NodeA/reference/transforms/mulaw_decode_2.cpp -->
```cpp
#include <pluss/ai/sonic.h>

#include <cstdint>
#include <iostream>

namespace sonic = pluss::ai::sonic;

int main() {
  // The largest error of a round trip shrinks as the levels grow. Decode with the levels you encoded with.
  const pluss::Series wave = pluss::series::linspace(-1.0, 1.0, 1001, pluss::ScalarType::Float64);
  for (const std::int64_t levels : {16, 256, 4096}) {
    const pluss::Series codes = sonic::mulaw_encode(wave, levels);
    const pluss::Series back = sonic::mulaw_decode(codes, levels, pluss::ScalarType::Float64);
    std::cout << levels << " levels: " << back.dtype() << ", largest error " << (back - wave).abs().max().item<double>()
              << "\n";
  }
}
```

Output

```text
16 levels: float64, largest error 0.18
256 levels: float64, largest error 0.0207263
4096 levels: float64, largest error 0.002
```
<!-- /example -->

### Example 3

The errors, then an ordinary call.

<!-- example: NodeA/reference/transforms/mulaw_decode_3.cpp -->
```cpp
#include <pluss/ai/sonic.h>
#include <pluss/tils.h>

#include <cstdint>
#include <iostream>
#include <string>

namespace sonic = pluss::ai::sonic;

// The samples as text, in one line.
std::string values(const pluss::Series& x) {
  using pluss::tils::OutputEngine;
  return x.is_floating_point()
             ? OutputEngine::join(x.to(pluss::ScalarType::Float32).flatten().items<float>(), " ")
             : OutputEngine::join(x.to(pluss::ScalarType::Int64).flatten().items<std::int64_t>(), " ");
}

int main() {
  const pluss::Series codes = pluss::make_series({0, 128, 255}).to(pluss::ScalarType::Int64);
  const auto attempt = [&](std::int64_t levels, pluss::ScalarType type) {
    try {
      sonic::mulaw_decode(codes, levels, type);
    } catch (const pluss::Error& e) {
      std::cout << e.message() << "\n";
    }
  };
  attempt(1, pluss::ScalarType::Float32);
  attempt(256, pluss::ScalarType::Int32);
  std::cout << values(sonic::mulaw_decode(codes)) << "\n";
}
```

Output

```text
sonic::mulaw_decode: needs codes and at least 2 levels.
sonic::mulaw_decode: the samples are floating; int32 cannot hold them.
-1 8.621309e-05 1
```
<!-- /example -->

## See Also

- [`mulaw_encode`](mulaw_encode.md)
