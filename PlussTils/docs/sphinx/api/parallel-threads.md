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

The first number printed depends on the machine.

```cpp
#include <pluss/tils/kit/parallel.h>
#include <iostream>

namespace tils = pluss::tils;

int main() {
  std::cout << "by default: " << tils::threads() << '\n';
  tils::threads(3);
  std::cout << "now:        " << tils::threads() << '\n';
}
```

**Output from one run**

```text
by default: 10
now:        3
```

### Example 2: the answer does not depend on it

Seeds belong to iterations, not threads, so one thread and eight give the same numbers.

```cpp
#include <pluss/pluss.h>
#include <pluss/tils.h>
#include <iomanip>
#include <iostream>

namespace tils = pluss::tils;

int main() {
  const auto average = [] {
    return tils::parmap(64, [](std::int64_t, std::uint64_t seed) {
             return pluss::series::randn({1000}, pluss::ScalarType::Float64, seed).mean().item<double>();
           }, {.seed = 3})
        .mean()
        .item<double>();
  };
  std::cout << std::setprecision(15);
  for (int count : {1, 2, 8}) {
    tils::threads(count);
    std::cout << count << " thread(s): " << average() << '\n';
  }
}
```

**Output**

```text
1 thread(s): 0.00102395056062963
2 thread(s): 0.00102395056062963
8 thread(s): 0.00102395056062963
```

### Example 3: numbers that are refused

Less than one thread is an error, and so is a change from inside parallel work.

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
  try {
    tils::spawn([] { tils::threads(2); }).get();
  } catch (const pluss::Error& e) {
    std::cout << e.message() << '\n';
  }
}
```

**Output**

```text
threads: the number of threads must be at least 1, got 0
spawn: the task failed: threads: set the number of threads outside parallel work, not inside a parfor or a spawned task
```

## See also

[`workers`](parallel-workers.md) · [`parfor`](parallel-parfor.md)
