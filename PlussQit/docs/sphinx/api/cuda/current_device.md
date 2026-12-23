<!-- pluss-hand-authored -->

# `pluss::cuda::current_device`

[Back to CUDA Devices API Reference](../../cuda_api_reference)

## Signature

```cpp
std::int32_t pluss::cuda::current_device() noexcept
```

## What It Does

The device the calling thread computes on. Every Series it creates is allocated there, and every kernel it launches runs there. A thread starts on device 0; [`set_device`](set_device.md) and [`DeviceGuard`](DeviceGuard.md) change it for that thread only, so other threads are not affected.

## Parameters

None.

## Returns

The device index of this thread.

## Errors

None.

## Practical Examples

### Example 1

A new thread computes on device 0 until it is told otherwise.

<!-- example: api/cuda/current_device_1.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;

int main() {
  OutputEngine out;
  // A new thread computes on device 0 until it is told otherwise.
  out.writeln("current device", pluss::cuda::current_device());
}
```

Output

```text
current device 0
```
<!-- /example -->

### Example 2

set_device changes it for this thread, and new Series are made there.

<!-- example: api/cuda/current_device_2.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;

int main() {
  OutputEngine out;
  if (pluss::cuda::device_count() < 2) {
    out.writeln("this example needs two GPUs");
    return 0;
  }
  // set_device changes it for this thread, and new Series are made there.
  const pluss::Config cfg = pluss::Config{}.with_dtype(pluss::ScalarType::Float64).with_platform(pluss::pCUDA);
  (void)pluss::cuda::set_device(1);
  const pluss::Series x = pluss::series::ones({3}, cfg);
  out.writeln("current device", pluss::cuda::current_device(), "series on device", x.device_index());
}
```

Output

```text
current device 1 series on device 1
```
<!-- /example -->

### Example 3

A DeviceGuard changes it for a scope and restores it.

<!-- example: api/cuda/current_device_3.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;

int main() {
  OutputEngine out;
  if (pluss::cuda::device_count() < 2) {
    out.writeln("this example needs two GPUs");
    return 0;
  }
  // A DeviceGuard changes it for a scope and restores it.
  out.writeln("before", pluss::cuda::current_device());
  {
    const pluss::cuda::DeviceGuard guard(1);
    out.writeln("inside", pluss::cuda::current_device());
  }
  out.writeln("after", pluss::cuda::current_device());
}
```

Output

```text
before 0
inside 1
after 0
```
<!-- /example -->

## See Also

- [`set_device`](set_device.md)
- [`DeviceGuard`](DeviceGuard.md)
- [`device_count`](device_count.md)
