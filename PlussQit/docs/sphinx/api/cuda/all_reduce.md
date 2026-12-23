<!-- pluss-hand-authored -->

# `pluss::cuda::all_reduce`

[Back to CUDA Devices API Reference](../../cuda_api_reference)

## Signature

```cpp
void pluss::cuda::all_reduce(std::vector<pluss::Series>& parts)
```

## What It Does

Replaces each Series of `parts` with the sum of all of them, in place: afterwards every device holds the total. Give one contiguous Series per device, all of one shape and one floating type, on distinct devices, in the order of the devices you want the result on. The data moves from device to device and never visits the host. Data-parallel training uses it for the `Collective` setting; call it directly to sum your own per-device values.

## Parameters

**parts** (`std::vector<pluss::Series>&`): one Series per device. Each is overwritten with the sum.

## Returns

Nothing; `parts` holds the sums.

## Errors

Raises `pluss::Error` when `parts` is empty, a part is not a CUDA Series, two parts differ in shape or type, a part is not contiguous or not floating point, two parts share a device, or the collective library cannot be loaded (the message says why).

## Practical Examples

### Example 1

Two devices each hold a vector; afterwards both hold the sum.

<!-- example: api/cuda/all_reduce_1.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>
#include <vector>

using namespace pluss::tils;

int main() {
  OutputEngine out;
  if (pluss::cuda::device_count() < 2) {
    out.writeln("this example needs two GPUs");
    return 0;
  }
  // Two devices each hold a vector; afterwards both hold the sum.
  const pluss::Config cfg = pluss::Config{}.with_dtype(pluss::ScalarType::Float64).with_platform(pluss::pCUDA);
  std::vector<pluss::Series> parts;
  for (std::int32_t d = 0; d < 2; ++d) {
    const pluss::cuda::DeviceGuard guard(d);
    parts.push_back(pluss::series::full({3}, d + 1.0, cfg));
  }
  pluss::cuda::all_reduce(parts);
  for (std::int32_t d = 0; d < 2; ++d) {
    const pluss::cuda::DeviceGuard guard(d);
    out.writeln("device", d, "holds", parts[d].to(pluss::pCPU).items<double>().front());
  }
}
```

Output

```text
device 0 holds 3
device 1 holds 3
```
<!-- /example -->

### Example 2

Each part keeps its own device and shape.

<!-- example: api/cuda/all_reduce_2.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>
#include <vector>

using namespace pluss::tils;

int main() {
  OutputEngine out;
  if (pluss::cuda::device_count() < 2) {
    out.writeln("this example needs two GPUs");
    return 0;
  }
  // Each part keeps its own device and shape.
  const pluss::Config cfg = pluss::Config{}.with_dtype(pluss::ScalarType::Float64).with_platform(pluss::pCUDA);
  std::vector<pluss::Series> parts;
  for (std::int32_t d = 0; d < 2; ++d) {
    const pluss::cuda::DeviceGuard guard(d);
    parts.push_back(pluss::series::ones({2, 3}, cfg));
  }
  pluss::cuda::all_reduce(parts);
  out.writeln("devices", parts[0].device_index(), parts[1].device_index(), "shape", parts[0].sizes()[0], parts[0].sizes()[1]);
}
```

Output

```text
devices 0 1 shape 2 3
```
<!-- /example -->

### Example 3

Two parts on one device are an error: each needs a device of its own.

<!-- example: api/cuda/all_reduce_3.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>
#include <vector>

using namespace pluss::tils;

int main() {
  OutputEngine out;
  if (pluss::cuda::device_count() < 2) {
    out.writeln("this example needs two GPUs");
    return 0;
  }
  // Two parts on one device are an error: each needs a device of its own.
  const pluss::Config cfg = pluss::Config{}.with_dtype(pluss::ScalarType::Float64).with_platform(pluss::pCUDA);
  std::vector<pluss::Series> parts{pluss::series::ones({2}, cfg), pluss::series::ones({2}, cfg)};
  try {
    pluss::cuda::all_reduce(parts);
  } catch (const pluss::Error& e) {
    out.writeln(e.message());
  }
}
```

Output

```text
pluss::cuda::all_reduce: two parts live on device 0; each needs its own
```
<!-- /example -->

### Example 4

Float32 sums the same way.

<!-- example: api/cuda/all_reduce_4.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>
#include <vector>

using namespace pluss::tils;

int main() {
  OutputEngine out;
  if (pluss::cuda::device_count() < 2) {
    out.writeln("this example needs two GPUs");
    return 0;
  }
  // Float32 sums the same way.
  const pluss::Config cfg = pluss::Config{}.with_dtype(pluss::ScalarType::Float32).with_platform(pluss::pCUDA);
  std::vector<pluss::Series> parts;
  for (std::int32_t d = 0; d < 2; ++d) {
    const pluss::cuda::DeviceGuard guard(d);
    parts.push_back(pluss::series::full({4}, 0.5 * (d + 1), cfg));
  }
  pluss::cuda::all_reduce(parts);
  out.writeln("sum", parts[0].to(pluss::pCPU).items<double>().front());
}
```

Output

```text
sum 1.5
```
<!-- /example -->

## See Also

- [`collective_available`](collective_available.md)
- [`peer_access`](peer_access.md)
