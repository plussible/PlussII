<!-- pluss-hand-authored -->

# `pluss::cuda::DeviceGuard`

[Back to CUDA Devices API Reference](../../cuda_api_reference)

## Signature

```cpp
pluss::cuda::DeviceGuard::DeviceGuard(std::int32_t index)
pluss::cuda::DeviceGuard::~DeviceGuard()
```

## What It Does

Makes device `index` the calling thread's device for the life of the guard and puts the previous device back when the guard ends. Work on a device belongs inside a guard for it: a Series remembers the device it was allocated on, and an operation given a Series of another device than the thread's current one raises an error, so nothing computes on the wrong device and nothing is copied between devices on its own. A guard changes only the calling thread.

## Parameters

**index** (`std::int32_t`): the device to compute on inside the scope.

## Returns

Not applicable: the guard is a scope object.

## Errors

Raises `pluss::Error` when there is no device `index`, naming how many the machine has.

## Practical Examples

### Example 1

Work inside the guard runs on its device; the previous device returns when the guard ends.

<!-- example: api/cuda/DeviceGuard_1.cpp -->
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
  // Work inside the guard runs on its device; the previous device returns when the guard ends.
  const pluss::Config cfg = pluss::Config{}.with_dtype(pluss::ScalarType::Float64).with_platform(pluss::pCUDA);
  const pluss::cuda::DeviceGuard guard(1);
  const pluss::Series x = pluss::series::ones({3}, cfg);
  out.writeln("series on device", x.device_index(), "current", pluss::cuda::current_device());
}
```

Output

```text
series on device 1 current 1
```
<!-- /example -->

### Example 2

Guards nest, and each restores the device it found.

<!-- example: api/cuda/DeviceGuard_2.cpp -->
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
  // Guards nest, and each restores the device it found.
  const pluss::cuda::DeviceGuard outer(1);
  {
    const pluss::cuda::DeviceGuard inner(0);
    out.writeln("inner", pluss::cuda::current_device());
  }
  out.writeln("back in outer", pluss::cuda::current_device());
}
```

Output

```text
inner 0
back in outer 1
```
<!-- /example -->

### Example 3

A Series of one device is used inside a guard for that device; outside it the call is an error.

<!-- example: api/cuda/DeviceGuard_3.cpp -->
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
  // A Series of one device is used inside a guard for that device; outside it the call is an error.
  const pluss::Config cfg = pluss::Config{}.with_dtype(pluss::ScalarType::Float64).with_platform(pluss::pCUDA);
  pluss::Series x = pluss::series::ones({3}, cfg);
  {
    const pluss::cuda::DeviceGuard guard(1);
    x = pluss::series::ones({3}, cfg);
  }
  try {
    (void)x.add(x);
  } catch (const pluss::Error& e) {
    out.writeln(e.message());
  }
}
```

Output

```text
a CUDA operation was given a Series that lives on device 1 while this thread computes on device 0. Work on a device runs inside a pluss::cuda::DeviceGuard for it, and a Series reaches another device only through to(pluss::pCUDA, device); nothing is copied between devices on its own.
```
<!-- /example -->

### Example 4

A device that does not exist is an error.

<!-- example: api/cuda/DeviceGuard_4.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;

int main() {
  OutputEngine out;
  // A device that does not exist is an error.
  try {
    const pluss::cuda::DeviceGuard guard(pluss::cuda::device_count());
  } catch (const pluss::Error& e) {
    out.writeln(e.message());
  }
}
```

Output

```text
pluss::cuda::DeviceGuard: there is no CUDA device 2; this machine has 2
```
<!-- /example -->

## See Also

- [`current_device`](current_device.md)
- [`set_device`](set_device.md)
- [`device_count`](device_count.md)
