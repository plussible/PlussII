# threads

[Back to Parallel API Reference](parallel.md) · [Parallel guide](../manual/tils-parallel.md)

```cpp
std::int64_t threads();
void threads(std::int64_t count);
```

The number of threads that run parallel work. By default it is the number of cores the machine reports. `threads(count)`
changes it for the whole program, for every later loop and task; work already queued is kept.

Set it once, near the start of the program. It must be at least 1, and it cannot be changed from inside a `parfor` or a
spawned task. To limit **one** loop only, use [`workers`](parallel-workers.md).

## Practical Examples

### Example 1: read and set

The number applies to every later loop and task.

```cpp
#include <pluss/pluss.h>
#include <pluss/tils.h>
#include <iostream>

namespace tils = pluss::tils;

int main() {
  tils::threads(4);
  tils::println("threads: {}", tils::threads());

  const auto cubes = tils::parfor(pluss::make_series({1.0, 2.0, 3.0}), [](double x) { return x * x * x; });
  std::cout << cubes << '\n';
}
```

**Output**

```text
threads: 4
pluss::Series(shape=[3], strides=[1], dtype=float64, platform=cpu, numel=3, contiguous=true)
data=[1, 8, 27]
```

### Example 2: the answer does not depend on it

A seeded loop gives the same `Series` with one thread and with six.

```cpp
#include <pluss/pluss.h>
#include <pluss/tils.h>

namespace tils = pluss::tils;

int main() {
  const auto draw = [](std::int64_t, std::uint64_t seed) {
    return pluss::series::randn({5000}, pluss::ScalarType::Float64, seed).sum().item<double>();
  };
  tils::threads(1);
  const auto one = tils::parfor(20, draw, {.seed = 1});
  tils::threads(6);
  const auto six = tils::parfor(20, draw, {.seed = 1});

  tils::println("identical: {}", (one == six).all().item<bool>());
}
```

**Output**

```text
identical: true
```

### Example 3: numbers that are refused

At least one thread is needed.

```cpp
#include <pluss/tils/kit/parallel.h>
#include <iostream>

namespace tils = pluss::tils;

int main() {
  try {
    tils::threads(0);
  } catch (const pluss::Error& e) {
    std::cout << e.message() << '\n';
  }
}
```

**Output**

```text
threads: the number of threads must be at least 1, got 0
```

## See also

[`workers`](parallel-workers.md) · [`parfor`](parallel-parfor.md)
