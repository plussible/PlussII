<!-- pluss-hand-authored -->

# `pluss::cuda::speed`

[Back to CUDA Devices API Reference](../../cuda_api_reference)

## Signature

```cpp
double pluss::cuda::speed(std::int32_t index)
```

## What It Does

How fast device `index` multiplies matrices, in billions of float operations a second. The first call for a device times a few 2048 by 2048 products on it; the answer is kept, so later calls return the same number at once. It is what [`best_devices`](best_devices.md) ranks by and what `Shards::Speed` uses to size the shards of a [`DataParallel`](../../../../../../PlussAI/docs/sphinx/api/nn/parallel/DataParallelOptions.md) step. The number compares devices on one machine; it is not a promise of what a model reaches.

## Parameters

**index** (`std::int32_t`): the device, from 0 to `device_count() - 1`.

## Returns

Billions of float operations a second, or 0 when there is no such device.

## Errors

None: a missing device gives 0.

## Practical Examples

### Example 1

A device that works multiplies matrices at a positive speed.

<!-- example: api/cuda/speed_1.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;

int main() {
  OutputEngine out;
  // A device that works multiplies matrices at a positive speed.
  out.writeln("speed is positive", pluss::cuda::speed(0) > 0.0);
}
```

Output

```text
speed is positive true
```
<!-- /example -->

### Example 2

The measurement is kept: asking again gives the same number.

<!-- example: api/cuda/speed_2.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;

int main() {
  OutputEngine out;
  // The measurement is kept: asking again gives the same number.
  const double first = pluss::cuda::speed(0);
  const double second = pluss::cuda::speed(0);
  out.writeln("same number", first == second);
}
```

Output

```text
same number true
```
<!-- /example -->

### Example 3

A device that does not exist has no speed.

<!-- example: api/cuda/speed_3.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;

int main() {
  OutputEngine out;
  // A device that does not exist has no speed.
  out.writeln("speed of a missing device", pluss::cuda::speed(pluss::cuda::device_count()));
}
```

Output

```text
speed of a missing device 0
```
<!-- /example -->

## See Also

- [`best_devices`](best_devices.md)
- [`free_memory`](free_memory.md)
- [`device_name`](device_name.md)
