<!-- pluss-hand-authored -->

# `pluss::ai::sonic::mulaw_encode`

Compresses samples in -1..1 into a small number of whole-number levels.

## Signature

```cpp
pluss::Series pluss::ai::sonic::mulaw_encode(
    const pluss::Series& waveform, std::int64_t levels = 256);
```

## What It Does

Mu-law companding spends more levels on quiet sounds than on loud ones, so that few levels still sound close to the
original. Use it to shrink audio, or to turn a waveform into class numbers a model can predict.
[`mulaw_decode`](mulaw_decode.md) reverses it.

## Parameters

`const pluss::Series& waveform`
: A floating waveform with values in -1..1. Values outside that range are not held in: they give codes below 0 or
  above `levels - 1`.

`std::int64_t levels`
: How many levels, at least 2. 256 fits in one byte.

## Returns

An Int64 Series of the waveform's shape, with codes `0 .. levels - 1` for input in -1..1.

## Errors

A `pluss::Error` when `levels` is below 2 or the waveform is not floating.

## Practical Examples

### Example 1

Quiet values are spread over more codes than loud ones.

<!-- example: NodeA/reference/transforms/mulaw_encode_1.cpp -->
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
  const pluss::Series wave = pluss::make_series({-1.0f, -0.5f, -0.01f, 0.0f, 0.01f, 0.5f, 1.0f});

  const pluss::Series codes = sonic::mulaw_encode(wave);

  std::cout << codes.dtype() << ": " << values(codes) << "\n";
}
```

Output

```text
int64: 0 16 98 128 157 239 255
```
<!-- /example -->

### Example 2

The same samples with different numbers of levels.

<!-- example: NodeA/reference/transforms/mulaw_encode_2.cpp -->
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
  // Fewer levels, coarser codes.
  const pluss::Series wave = pluss::make_series({-1.0f, -0.1f, 0.0f, 0.1f, 1.0f});
  for (const std::int64_t levels : {2, 16, 256, 1024}) {
    std::cout << levels << " levels: " << values(sonic::mulaw_encode(wave, levels)) << "\n";
  }
}
```

Output

```text
2 levels: 0 0 1 1 1
16 levels: 0 5 8 10 15
256 levels: 0 52 128 203 255
1024 levels: 0 169 512 854 1023
```
<!-- /example -->

### Example 3

Input outside -1..1, and the errors.

<!-- example: NodeA/reference/transforms/mulaw_encode_3.cpp -->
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
  // Values outside -1..1 give codes outside 0..levels-1; hold them first if the signal may be louder.
  const pluss::Series loud = pluss::make_series({-2.0f, 2.0f});
  std::cout << "as they are " << values(sonic::mulaw_encode(loud)) << "\n";
  std::cout << "held        " << values(sonic::mulaw_encode(loud.clamp(-1.0, 1.0))) << "\n";

  const auto attempt = [](const pluss::Series& x, std::int64_t levels) {
    try {
      sonic::mulaw_encode(x, levels);
    } catch (const pluss::Error& e) {
      std::cout << e.message() << "\n";
    }
  };
  attempt(loud, 1);
  attempt(loud.to(pluss::ScalarType::Int32), 256);
}
```

Output

```text
as they are -15 271
held        0 255
sonic::mulaw_encode: needs at least 2 levels.
sonic::mulaw_encode: the waveform is int32; it must be floating. Load it normalised, or convert and scale it yourself.
```
<!-- /example -->

## See Also

- [`mulaw_decode`](mulaw_decode.md)
