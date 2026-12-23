<!-- pluss-hand-authored -->

# `pluss::cuda::device_name`

[Back to CUDA Devices API Reference](../../cuda_api_reference)

## Signature

```cpp
std::string pluss::cuda::device_name(std::int32_t index)
```

## What It Does

The marketing name of device `index`, as the driver reports it, for logs and reports. Devices of one machine are usually the same model, which is what makes timings with different numbers of them comparable.

## Parameters

**index** (`std::int32_t`): the device to ask about.

## Returns

The name, or an empty text when there is no device `index`.

## Errors

None.

## Practical Examples

### Example 1

The name of device 0.

<!-- example: api/cuda/device_name_1.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;

int main() {
  OutputEngine out;
  // The name of device 0.
  out.writeln(pluss::cuda::device_name(0));
}
```

Output

```text
NVIDIA L40S
```
<!-- /example -->

### Example 2

The names of all devices, which are usually the same model.

<!-- example: api/cuda/device_name_2.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;

int main() {
  OutputEngine out;
  // The names of all devices, which are usually the same model.
  for (std::int32_t d = 0; d < pluss::cuda::device_count(); ++d) out.writeln(d, pluss::cuda::device_name(d));
}
```

Output

```text
0 NVIDIA L40S
1 NVIDIA L40S
```
<!-- /example -->

### Example 3

A device that does not exist has an empty name.

<!-- example: api/cuda/device_name_3.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;

int main() {
  OutputEngine out;
  // A device that does not exist has an empty name.
  const std::string name = pluss::cuda::device_name(pluss::cuda::device_count());
  out.writeln("name empty", name.empty());
}
```

Output

```text
name empty true
```
<!-- /example -->

## See Also

- [`device_count`](device_count.md)
- [`peer_access`](peer_access.md)
