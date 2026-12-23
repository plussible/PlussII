<!-- pluss-hand-authored -->

# `pluss::cuda::best_devices`

[Back to CUDA Devices API Reference](../../cuda_api_reference)

## Signature

```cpp
std::vector<std::int32_t> pluss::cuda::best_devices(std::int64_t count)
```

## What It Does

The `count` devices that are best to train on, best first. A device counts as free when no more than a tenth of its memory is in use; the free ones are ranked by [`speed`](speed.md) times the share of memory that is free. The result is a list of device numbers to build replicas on, one replica per device, for [`DataParallel`](../../../../../../PlussAI/docs/sphinx/api/nn/parallel/DataParallel.md).

## Parameters

**count** (`std::int64_t`): how many devices, at least 1.

## Returns

`count` distinct device numbers, the best first.

## Errors

Raises `pluss::Error` when `count` is below 1, and when fewer than `count` devices are free, naming how many are.

## Practical Examples

### Example 1

The best free device.

<!-- example: api/cuda/best_devices_1.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;

int main() {
  OutputEngine out;
  // The best free device.
  const auto best = pluss::cuda::best_devices(1);
  out.writeln("one device", best.size(), "valid", best[0] >= 0 && best[0] < pluss::cuda::device_count());
}
```

Output

```text
one device 1 valid true
```
<!-- /example -->

### Example 2

The two best devices are different, and a Series is made on each.

<!-- example: api/cuda/best_devices_2.cpp -->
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
  // The two best devices are different, and a Series is made on each.
  const pluss::Config cfg = pluss::Config{}.with_dtype(pluss::ScalarType::Float64).with_platform(pluss::pCUDA);
  const auto best = pluss::cuda::best_devices(2);
  for (const std::int32_t d : best) {
    const pluss::cuda::DeviceGuard guard(d);
    out.writeln("series made on the chosen device", pluss::series::ones({3}, cfg).device_index() == d);
  }
  out.writeln("distinct", best[0] != best[1]);
}
```

Output

```text
series made on the chosen device true
series made on the chosen device true
distinct true
```
<!-- /example -->

### Example 3

Asking for more devices than are free is an error that says how many are.

<!-- example: api/cuda/best_devices_3.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;

int main() {
  OutputEngine out;
  // Asking for more devices than are free is an error that says how many are.
  try {
    (void)pluss::cuda::best_devices(pluss::cuda::device_count() + 1);
  } catch (const pluss::Error& e) {
    out.writeln(e.message());
  }
}
```

Output

```text
pluss::cuda::best_devices: 3 free devices were asked for, but 2 of the 2 on this machine are free (a device is free when at least nine tenths of its memory is)
```
<!-- /example -->

## See Also

- [`speed`](speed.md)
- [`free_memory`](free_memory.md)
- [`total_memory`](total_memory.md)
- [`device_count`](device_count.md)
