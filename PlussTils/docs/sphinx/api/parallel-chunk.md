# chunk

[Back to Parallel API Reference](parallel.md) · [Parallel guide](../manual/tils-parallel.md)

`chunk` is the option of [`parfor`](parallel-parfor.md) and [`parmap`](parallel-parmap.md) that sets how many
consecutive iterations a thread takes at a time.

| Value | Meaning |
|---|---|
| `0` (default) | chosen for you: about eight chunks per thread over the whole loop |
| `k` | `k` iterations at a time |

A **small** chunk shares uneven work well, because no thread is left holding a long run of slow iterations. A **large**
chunk costs less when there are very many quick iterations. The default suits most loops. `chunk` never changes what an
iteration computes. A negative value is an error.

## Practical Examples

### Example 1: a chunk stays on one thread

With `{.chunk = 4}` a thread takes four iterations in a row. The thread number of each is noted and shown four to a row.

```cpp
#include <pluss/pluss.h>
#include <pluss/tils.h>
#include <iostream>
#include <thread>
#include <vector>

namespace tils = pluss::tils;

int main() {
  std::vector<std::thread::id> by(16);
  tils::parfor(16, [&](std::int64_t i) { by[i] = std::this_thread::get_id(); }, {.chunk = 4});

  const auto same = tils::parfor(4, [&](std::int64_t row) {
    bool one = true;
    for (int k = 1; k < 4; ++k) one = one && by[row * 4 + k] == by[row * 4];
    return one ? 1 : 0;
  });
  std::cout << "chunks that stayed on one thread:\n" << same << '\n';
}
```

**Output**

```text
chunks that stayed on one thread:
pluss::Series(shape=[4], strides=[1], dtype=int32, platform=cpu, numel=4, contiguous=true)
data=[1, 1, 1, 1]
```

### Example 2: uneven work with a chunk of one

Here the iterations get longer as the index grows. Handing them out one at a time lets quick threads take more. The results are the same with any chunk.

```cpp
#include <pluss/pluss.h>
#include <pluss/tils.h>

namespace tils = pluss::tils;

int main() {
  const auto estimates = tils::parfor(12, [](std::int64_t i, std::uint64_t seed) {
    const std::int64_t draws = 1000 * (i + 1) * (i + 1);
    return pluss::series::randn({draws}, pluss::ScalarType::Float64, seed).std().item<double>();
  }, {.chunk = 1, .seed = 6});

  for (std::int64_t i = 0; i < 12; i += 3)
    tils::println("draws {:>6} -> standard deviation {:.4f}", 1000 * (i + 1) * (i + 1), estimates.select(0, i).item<double>());
}
```

**Output**

```text
draws   1000 -> standard deviation 1.0025
draws  16000 -> standard deviation 0.9962
draws  49000 -> standard deviation 0.9948
draws 100000 -> standard deviation 0.9991
```

### Example 3: a large chunk for many small iterations

A hundred thousand tiny iterations go out two thousand at a time.

```cpp
#include <pluss/pluss.h>
#include <pluss/tils.h>

namespace tils = pluss::tils;

int main() {
  const auto squares = tils::parfor(100000, [](std::int64_t i) {
    const double r = i % 100;
    return r * r;
  },
                                    {.chunk = 2000});
  tils::println("total: {:.0f}", squares.sum().item<double>());
}
```

**Output**

```text
total: 328350000
```

### Example 4: a negative number

A negative chunk is refused before anything runs.

```cpp
#include <pluss/tils/kit/parallel.h>
#include <iostream>

namespace tils = pluss::tils;

int main() {
  try {
    tils::parfor(10, [](std::int64_t) {}, {.chunk = -1});
  } catch (const pluss::Error& e) {
    std::cout << e.message() << '\n';
  }
}
```

**Output**

```text
parfor: chunk must be 0 (chosen for you) or more, got -1
```

## See also

[`workers`](parallel-workers.md) · [`parfor`](parallel-parfor.md)
