<!-- pluss-hand-authored -->

# `pluss::cuda::peer_access`

[Back to CUDA Devices API Reference](../../cuda_api_reference)

## Signature

```cpp
bool pluss::cuda::peer_access(std::int32_t to, std::int32_t from) noexcept
```

## What It Does

Whether device `to` can read the memory of device `from` directly. A copy from one device to another ([`Series::to`](../series/to.md) with a device) needs the link in both directions, and when it is missing the copy is an error: values are never staged through host memory. A device always reaches itself.

## Parameters

**to** (`std::int32_t`): the device that would read. **from** (`std::int32_t`): the device whose memory would be read.

## Returns

`true` when the link exists (or `to == from` and the device exists).

## Errors

None: a missing device is `false`.

## Practical Examples

### Example 1

A device always reaches itself.

<!-- example: api/cuda/peer_access_1.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;

int main() {
  OutputEngine out;
  // A device always reaches itself.
  out.writeln("device 0 reaches device 0", pluss::cuda::peer_access(0, 0));
}
```

Output

```text
device 0 reaches device 0 true
```
<!-- /example -->

### Example 2

Whether devices 0 and 1 can read each other's memory directly, which a copy between them needs.

<!-- example: api/cuda/peer_access_2.cpp -->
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
  // Whether devices 0 and 1 can read each other's memory directly, which a copy between them needs.
  out.writeln("0 reaches 1", pluss::cuda::peer_access(0, 1), "1 reaches 0", pluss::cuda::peer_access(1, 0));
}
```

Output

```text
0 reaches 1 true 1 reaches 0 true
```
<!-- /example -->

### Example 3

A device number outside the range reaches nothing.

<!-- example: api/cuda/peer_access_3.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;

int main() {
  OutputEngine out;
  // A device number outside the range reaches nothing.
  out.writeln("reaches device out of range", pluss::cuda::peer_access(0, pluss::cuda::device_count()));
}
```

Output

```text
reaches device out of range false
```
<!-- /example -->

## See Also

- [`device_count`](device_count.md)
- [`all_reduce`](all_reduce.md)
