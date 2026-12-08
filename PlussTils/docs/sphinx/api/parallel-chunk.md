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

With a chunk of three, indices 0 to 2 run on one thread, 3 to 5 on one thread, and so on.

```cpp
#include <pluss/tils/kit/parallel.h>
#include <iostream>
#include <thread>
#include <vector>

namespace tils = pluss::tils;

int main() {
  std::vector<std::thread::id> who(12);
  tils::parfor(12, [&](std::int64_t i) { who[i] = std::this_thread::get_id(); }, {.chunk = 3});

  for (std::size_t first = 0; first < who.size(); first += 3) {
    const bool together = who[first] == who[first + 1] && who[first] == who[first + 2];
    std::cout << "iterations " << first << "-" << first + 2 << ": " << (together ? "one thread" : "split") << '\n';
  }
}
```

**Output**

```text
iterations 0-2: one thread
iterations 3-5: one thread
iterations 6-8: one thread
iterations 9-11: one thread
```

### Example 2: uneven work with a chunk of one

The last iterations are far heavier than the first; taking one at a time keeps every thread busy.

```cpp
#include <pluss/tils/kit/parallel.h>
#include <iostream>
#include <vector>

namespace tils = pluss::tils;

std::int64_t divisors(std::int64_t n) {
  std::int64_t count = 0;
  for (std::int64_t d = 1; d <= n; ++d) count += (n % d == 0);
  return count;
}

int main() {
  std::vector<std::int64_t> counts(8);
  tils::parfor(8, [&](std::int64_t i) { counts[i] = divisors(1000LL << i); }, {.chunk = 1});

  for (std::size_t i = 0; i < counts.size(); ++i)
    std::cout << "iteration " << i << ": " << (1000LL << i) << " has " << counts[i] << " divisors\n";
}
```

**Output**

```text
iteration 0: 1000 has 16 divisors
iteration 1: 2000 has 20 divisors
iteration 2: 4000 has 24 divisors
iteration 3: 8000 has 28 divisors
iteration 4: 16000 has 32 divisors
iteration 5: 32000 has 36 divisors
iteration 6: 64000 has 40 divisors
iteration 7: 128000 has 44 divisors
```

### Example 3: a large chunk for many small iterations

A million quick iterations handed out fifty thousand at a time.

```cpp
#include <pluss/tils/kit/parallel.h>
#include <iostream>
#include <numeric>
#include <vector>

namespace tils = pluss::tils;

int main() {
  std::vector<std::int64_t> parity(1000000);
  tils::parfor(1000000, [&](std::int64_t i) { parity[i] = i & 1; }, {.chunk = 50000});
  std::cout << "odd numbers: " << std::accumulate(parity.begin(), parity.end(), std::int64_t{0}) << '\n';
}
```

**Output**

```text
odd numbers: 500000
```

### Example 4: a negative number

Refused before the loop starts.

```cpp
#include <pluss/tils/kit/parallel.h>
#include <iostream>

namespace tils = pluss::tils;

int main() {
  try {
    tils::parfor(3, [](std::int64_t) {}, {.chunk = -4});
  } catch (const pluss::Error& e) {
    std::cout << e.message() << '\n';
  }
}
```

**Output**

```text
parfor: chunk must be 0 (chosen for you) or more, got -4
```

## See also

[`workers`](parallel-workers.md) · [`parfor`](parallel-parfor.md)
