<!-- pluss-hand-authored -->

# `pluss::cuda::free_memory`

[Back to CUDA Devices API Reference](../../cuda_api_reference)

## Signature

```cpp
std::size_t pluss::cuda::free_memory(std::int32_t index) noexcept
```

## What It Does

The bytes of device `index` that no process is using right now. It is read from the device, so it changes as programs start and stop; use it to see whether a device is free before training on it, which is what [`best_devices`](best_devices.md) does.

## Parameters

**index** (`std::int32_t`): the device, from 0 to `device_count() - 1`.

## Returns

The free bytes, or 0 when there is no such device.

## Errors

None: a missing device gives 0.

## Practical Examples

### Example 1

The free memory of a device is never more than its total.

<!-- example: api/cuda/free_memory_1.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;

int main() {
  OutputEngine out;
  // The free memory of a device is never more than its total.
  out.writeln("free is at most total", pluss::cuda::free_memory(0) <= pluss::cuda::total_memory(0));
}
```

Output

```text
free is at most total true
```
<!-- /example -->

### Example 2

Every device has some memory free when nothing else runs on it.

<!-- example: api/cuda/free_memory_2.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;

int main() {
  OutputEngine out;
  // Every device has some memory free when nothing else runs on it.
  bool all = true;
  for (std::int32_t d = 0; d < pluss::cuda::device_count(); ++d) all = all && pluss::cuda::free_memory(d) > 0;
  out.writeln("every device has memory free", all);
}
```

Output

```text
every device has memory free true
```
<!-- /example -->

### Example 3

A device that does not exist has none.

<!-- example: api/cuda/free_memory_3.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;

int main() {
  OutputEngine out;
  // A device that does not exist has none.
  out.writeln("free bytes of a missing device", pluss::cuda::free_memory(pluss::cuda::device_count()));
}
```

Output

```text
free bytes of a missing device 0
```
<!-- /example -->

## See Also

- [`total_memory`](total_memory.md)
- [`best_devices`](best_devices.md)
- [`device_count`](device_count.md)
