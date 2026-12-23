<!-- pluss-hand-authored -->

# `pluss::Series::device_index`

[Back to Series API Reference](../../series_api_reference)

## Signature

```cpp
std::int32_t pluss::Series::device_index() const noexcept
```

## What It Does

The CUDA device that holds the values of this Series: 0, 1, and so on, or -1 when the Series is not on CUDA. It is a metadata query: it reads no elements and synchronizes nothing. Views share the device of the values they show. Move a Series to another device with [`to`](to.md).

## Parameters

None.

## Returns

The device index, or -1 for a CPU or MPS Series.

## Errors

None.

## Practical Examples

### Example 1

A CPU Series is on no CUDA device.

<!-- example: api/series/device_index_1.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;

int main() {
  OutputEngine out;
  // A CPU Series is on no CUDA device.
  const pluss::Series x = pluss::series::ones({3});
  out.writeln("device index", x.device_index());
}
```

Output

```text
device index -1
```
<!-- /example -->

### Example 2

A CUDA Series made on the default device is on device 0.

<!-- example: api/series/device_index_2.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;

int main() {
  OutputEngine out;
  // A CUDA Series made on the default device is on device 0.
  const pluss::Config cfg = pluss::Config{}.with_dtype(pluss::ScalarType::Float64).with_platform(pluss::pCUDA);
  const pluss::Series x = pluss::series::ones({3}, cfg);
  out.writeln("device index", x.device_index());
}
```

Output

```text
device index 0
```
<!-- /example -->

### Example 3

to moves a Series to another device, and a view shares the device of its values.

<!-- example: api/series/device_index_3.cpp -->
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
  // to moves a Series to another device, and a view shares the device of its values.
  const pluss::Config cfg = pluss::Config{}.with_dtype(pluss::ScalarType::Float64).with_platform(pluss::pCUDA);
  const pluss::Series x = pluss::series::ones({4}, cfg).to(pluss::pCUDA, 1);
  out.writeln("device index", x.device_index(), "view", x.slice(0, 1, 3).device_index());
}
```

Output

```text
device index 1 view 1
```
<!-- /example -->

## See Also

- [`to`](to.md)
- [`platform`](platform.md)
- [`current_device`](../cuda/current_device.md)
