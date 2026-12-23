<!-- pluss-hand-authored -->

# `pluss::cuda::total_memory`

[Back to CUDA Devices API Reference](../../cuda_api_reference)

## Signature

```cpp
std::size_t pluss::cuda::total_memory(std::int32_t index) noexcept
```

## What It Does

The bytes of memory device `index` has in all. Together with [`free_memory`](free_memory.md) it tells how much of a device is in use.

## Parameters

**index** (`std::int32_t`): the device, from 0 to `device_count() - 1`.

## Returns

The total bytes, or 0 when there is no such device.

## Errors

None: a missing device gives 0.

## Practical Examples

### Example 1

A device has memory.

<!-- example: api/cuda/total_memory_1.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;

int main() {
  OutputEngine out;
  // A device has memory.
  out.writeln("device 0 has memory", pluss::cuda::total_memory(0) > 0);
}
```

Output

```text
device 0 has memory true
```
<!-- /example -->

### Example 2

Device 0 is the one the library reports as its primary device.

<!-- example: api/cuda/total_memory_2.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;

int main() {
  OutputEngine out;
  // Device 0 is the one the library reports as its primary device.
  out.writeln("same as the primary device", pluss::cuda::total_memory(0) == pluss::cuda::primary_global_memory_bytes());
}
```

Output

```text
same as the primary device true
```
<!-- /example -->

### Example 3

A device that does not exist has none.

<!-- example: api/cuda/total_memory_3.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;

int main() {
  OutputEngine out;
  // A device that does not exist has none.
  out.writeln("total bytes of a missing device", pluss::cuda::total_memory(pluss::cuda::device_count()));
}
```

Output

```text
total bytes of a missing device 0
```
<!-- /example -->

## See Also

- [`free_memory`](free_memory.md)
- [`best_devices`](best_devices.md)
- [`device_count`](device_count.md)
