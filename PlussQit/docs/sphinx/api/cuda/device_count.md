<!-- pluss-hand-authored -->

# `pluss::cuda::device_count`

[Back to CUDA Devices API Reference](../../cuda_api_reference)

## Signature

```cpp
std::int32_t pluss::cuda::device_count() noexcept
```

## What It Does

The number of CUDA devices this machine offers. Device indices run from 0 to `device_count() - 1`. It is 0 when there is no usable GPU, so it is also a way to ask whether a second device exists before placing work on it. It does not start any work on a device.

## Parameters

None.

## Returns

The number of devices, 0 or more.

## Errors

None.

## Practical Examples

### Example 1

How many devices this machine offers; indices run from 0 to one less.

<!-- example: api/cuda/device_count_1.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;

int main() {
  OutputEngine out;
  // How many devices this machine offers; indices run from 0 to one less.
  const std::int32_t count = pluss::cuda::device_count();
  out.writeln("devices", count, "highest index", count - 1);
}
```

Output

```text
devices 2 highest index 1
```
<!-- /example -->

### Example 2

Every device by index and name.

<!-- example: api/cuda/device_count_2.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;

int main() {
  OutputEngine out;
  // Every device by index and name.
  for (std::int32_t d = 0; d < pluss::cuda::device_count(); ++d) out.writeln("device", d, pluss::cuda::device_name(d));
}
```

Output

```text
device 0 NVIDIA L40S
device 1 NVIDIA L40S
```
<!-- /example -->

### Example 3

A device number outside the range is an error where it is used.

<!-- example: api/cuda/device_count_3.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;

int main() {
  OutputEngine out;
  // A device number outside the range is an error where it is used.
  const pluss::Config cfg = pluss::Config{}.with_dtype(pluss::ScalarType::Float64).with_platform(pluss::pCUDA);
  const pluss::Series x = pluss::series::ones({3}, cfg);
  try {
    (void)x.to(pluss::pCUDA, pluss::cuda::device_count());
  } catch (const pluss::Error& e) {
    out.writeln(e.message());
  }
}
```

Output

```text
Series::to(CUDA, 2): there is no CUDA device 2; this machine has 2
```
<!-- /example -->

## See Also

- [`current_device`](current_device.md)
- [`device_name`](device_name.md)
- [`peer_access`](peer_access.md)
