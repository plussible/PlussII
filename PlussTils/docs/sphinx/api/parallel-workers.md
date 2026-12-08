# workers

[Back to Parallel API Reference](parallel.md) · [Parallel guide](../manual/tils-parallel.md)

`workers` is the option of [`parfor`](parallel-parfor.md) and [`parmap`](parallel-parmap.md) that limits how many
threads work on **that loop** at once.

| Value | Meaning |
|---|---|
| `0` (default) | all of [`threads()`](parallel-threads.md) |
| `1` | the iterations run one after another, in index order, on the calling thread |
| `k` | at most `k` threads; more than `threads()` counts as `threads()` |

Limit a loop when each iteration needs much memory, or talks to something that accepts only a few callers. A negative
value is an error. Write it as `{.workers = 2}`.

## Practical Examples

### Example 1: how many run together

Each iteration notes how many others are running while it is.

```cpp
#include <pluss/tils/kit/parallel.h>
#include <algorithm>
#include <atomic>
#include <chrono>
#include <iostream>
#include <thread>

namespace tils = pluss::tils;

int main() {
  tils::threads(4);
  for (int workers : {1, 2, 4}) {
    std::atomic<int> running{0}, most{0};
    tils::parfor(8, [&](std::int64_t) {
      const int now = ++running;
      int seen = most.load();
      while (now > seen && !most.compare_exchange_weak(seen, now)) {}
      std::this_thread::sleep_for(std::chrono::milliseconds(60));
      --running;
    }, {.workers = workers, .chunk = 1});
    std::cout << "workers = " << workers << ": at most " << most.load() << " at once\n";
  }
}
```

**Output**

```text
workers = 1: at most 1 at once
workers = 2: at most 2 at once
workers = 4: at most 4 at once
```

### Example 2: one worker keeps the order

With a single worker the loop is an ordinary loop, which is handy when looking for a fault.

```cpp
#include <pluss/tils/kit/parallel.h>
#include <iostream>

namespace tils = pluss::tils;

int main() {
  tils::parfor(5, [](std::int64_t i) { std::cout << "running iteration " << i << '\n'; }, {.workers = 1});
}
```

**Output**

```text
running iteration 0
running iteration 1
running iteration 2
running iteration 3
running iteration 4
```

### Example 3: a limit does not change results

The seeds and the results are the same with one worker or many.

```cpp
#include <pluss/pluss.h>
#include <pluss/tils.h>
#include <iostream>

namespace tils = pluss::tils;

int main() {
  const auto draw = [](std::int64_t workers) {
    return tils::parmap(5, [](std::int64_t, std::uint64_t seed) { return static_cast<double>(seed % 100); },
                        {.workers = workers, .seed = 1});
  };
  std::cout << draw(1) << '\n' << draw(3) << '\n';
}
```

**Output**

```text
pluss::Series(shape=[5], strides=[1], dtype=float64, platform=cpu, numel=5, contiguous=true)
data=[58, 15, 27, 75, 35]
pluss::Series(shape=[5], strides=[1], dtype=float64, platform=cpu, numel=5, contiguous=true)
data=[58, 15, 27, 75, 35]
```

### Example 4: a negative number

The check is made before any iteration runs.

```cpp
#include <pluss/tils/kit/parallel.h>
#include <iostream>

namespace tils = pluss::tils;

int main() {
  try {
    tils::parfor(3, [](std::int64_t) {}, {.workers = -1});
  } catch (const pluss::Error& e) {
    std::cout << e.message() << '\n';
  }
}
```

**Output**

```text
parfor: workers must be 0 (all threads) or more, got -1
```

## See also

[`threads`](parallel-threads.md) · [`chunk`](parallel-chunk.md) · [`seed`](parallel-seed.md)
