<!-- pluss-hand-authored -->

# `pluss::cuda::set_device`

[Back to CUDA Devices API Reference](../../cuda_api_reference)

## Signature

```cpp
bool pluss::cuda::set_device(std::int32_t index) noexcept
```

## What It Does

Makes device `index` the calling thread's device until it is changed again. Use [`DeviceGuard`](DeviceGuard.md) instead when the change should end with a scope; `set_device` leaves the new device in place. A Series that was made on another device is not moved: it stays where it is, and using it on this thread raises an error (see [`DeviceGuard`](DeviceGuard.md)).

## Parameters

**index** (`std::int32_t`): the device to compute on. Changing it changes where new Series are allocated and where kernels run.

## Returns

`true` when the device was set; `false` when there is no device `index`, in which case the current device does not change.

## Errors

None: a missing device is reported by the return value.

## Practical Examples

### Example 1

Make device 1 the thread's device.

<!-- example: api/cuda/set_device_1.cpp -->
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
  // Make device 1 the thread's device.
  const bool ok = pluss::cuda::set_device(1);
  out.writeln("set", ok, "current device", pluss::cuda::current_device());
}
```

Output

```text
set true current device 1
```
<!-- /example -->

### Example 2

A device that does not exist is refused, and the current device stays.

<!-- example: api/cuda/set_device_2.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;

int main() {
  OutputEngine out;
  // A device that does not exist is refused, and the current device stays.
  const bool ok = pluss::cuda::set_device(pluss::cuda::device_count());
  out.writeln("set", ok, "current device", pluss::cuda::current_device());
}
```

Output

```text
set false current device 0
```
<!-- /example -->

### Example 3

Work after set_device runs on the new device: a sum made there stays there.

<!-- example: api/cuda/set_device_3.cpp -->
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
  // Work after set_device runs on the new device: a sum made there stays there.
  const pluss::Config cfg = pluss::Config{}.with_dtype(pluss::ScalarType::Float64).with_platform(pluss::pCUDA);
  (void)pluss::cuda::set_device(1);
  const pluss::Series x = pluss::series::ones({4}, cfg);
  const pluss::Series total = x.sum();
  out.writeln("sum", total.to(pluss::pCPU).item<double>(), "on device", total.device_index());
}
```

Output

```text
sum 4 on device 1
```
<!-- /example -->

## See Also

- [`current_device`](current_device.md)
- [`DeviceGuard`](DeviceGuard.md)
- [`device_count`](device_count.md)
