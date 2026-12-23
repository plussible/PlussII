<!-- pluss-hand-authored -->

# `pluss::cuda::collective_error`

[Back to CUDA Devices API Reference](../../cuda_api_reference)

## Signature

```cpp
const char* pluss::cuda::collective_error() noexcept
```

## What It Does

Why [`collective_available`](collective_available.md) is `false`: the library that was not found, or the function it lacks. Show it to the user before falling back to copies over the peer link.

## Parameters

None.

## Returns

The reason as text, empty when the library loaded. The pointer stays valid for the life of the program.

## Errors

None.

## Practical Examples

### Example 1

When the library loads there is nothing to report: the text is empty.

<!-- example: api/cuda/collective_error_1.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;

int main() {
  OutputEngine out;
  // When the library loads there is nothing to report: the text is empty.
  out.writeln("available", pluss::cuda::collective_available());
  out.writeln("error text empty", std::string(pluss::cuda::collective_error()).empty());
}
```

Output

```text
available true
error text empty true
```
<!-- /example -->

### Example 2

One line that says what the machine can do, and why not when it cannot.

<!-- example: api/cuda/collective_error_2.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;

int main() {
  OutputEngine out;
  // One line that says what the machine can do, and why not when it cannot.
  out.writeln("collective:", pluss::cuda::collective_available() ? std::string("ready") : std::string(pluss::cuda::collective_error()));
}
```

Output

```text
collective: ready
```
<!-- /example -->

### Example 3

The reason is what a program shows its user before falling back.

<!-- example: api/cuda/collective_error_3.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;

int main() {
  OutputEngine out;
  // The reason is what a program shows its user before falling back.
  if (!pluss::cuda::collective_available()) out.writeln("falling back:", pluss::cuda::collective_error());
  else out.writeln("no fallback needed");
}
```

Output

```text
no fallback needed
```
<!-- /example -->

## See Also

- [`collective_available`](collective_available.md)
- [`all_reduce`](all_reduce.md)
