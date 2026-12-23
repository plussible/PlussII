<!-- pluss-hand-authored -->

# `pluss::cuda::collective_available`

[Back to CUDA Devices API Reference](../../cuda_api_reference)

## Signature

```cpp
bool pluss::cuda::collective_available() noexcept
```

## What It Does

Whether the device collective library can be loaded on this machine. It is loaded at run time, not linked, so a machine without it loses only [`all_reduce`](all_reduce.md) and the `Collective` setting of data-parallel training. The answer is found once and stays the same for the life of the program.

## Parameters

None.

## Returns

`true` when the library loaded.

## Errors

None.

## Practical Examples

### Example 1

Whether the device collective library can be loaded on this machine.

<!-- example: api/cuda/collective_available_1.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;

int main() {
  OutputEngine out;
  // Whether the device collective library can be loaded on this machine.
  out.writeln("collective available", pluss::cuda::collective_available());
}
```

Output

```text
collective available true
```
<!-- /example -->

### Example 2

Ask before choosing the all-reduce route in a program.

<!-- example: api/cuda/collective_available_2.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;

int main() {
  OutputEngine out;
  // Ask before choosing the all-reduce route in a program.
  if (pluss::cuda::collective_available()) out.writeln("all-reduce over the devices is possible");
  else out.writeln("copy over the peer link instead");
}
```

Output

```text
all-reduce over the devices is possible
```
<!-- /example -->

### Example 3

It answers the same however often it is asked.

<!-- example: api/cuda/collective_available_3.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;

int main() {
  OutputEngine out;
  // It answers the same however often it is asked.
  const bool first = pluss::cuda::collective_available();
  const bool second = pluss::cuda::collective_available();
  out.writeln("same answer", first == second);
}
```

Output

```text
same answer true
```
<!-- /example -->

## See Also

- [`collective_error`](collective_error.md)
- [`all_reduce`](all_reduce.md)
