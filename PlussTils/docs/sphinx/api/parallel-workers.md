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

### Example 1: a limit does not change results

The same seeded simulation with all threads, two, and one. The number can be given on its own, as the last argument.

```cpp
#include <pluss/pluss.h>
#include <pluss/tils.h>

namespace tils = pluss::tils;

int main() {
  const auto draw = [](std::int64_t, std::uint64_t seed) {
    return pluss::series::randn({10000}, pluss::ScalarType::Float64, seed).mean().item<double>();
  };
  const auto all = tils::parfor(32, draw, {.seed = 9});
  const auto two = tils::parfor(32, draw, {.workers = 2, .seed = 9});
  tils::threads(1);
  const auto one = tils::parfor(32, draw, {.seed = 9});

  tils::println("two workers match: {}", (all == two).all().item<bool>());
  tils::println("one thread matches: {}", (all == one).all().item<bool>());
}
```

**Output**

```text
two workers match: true
one thread matches: true
```

### Example 2: a number as the last argument

`parfor(items, body, 2)` is short for `{.workers = 2}`. Use it when each iteration needs a lot of memory, as with large matrices.

```cpp
#include <pluss/pluss.h>
#include <pluss/tils.h>
#include <iostream>

namespace tils = pluss::tils;

int main() {
  const auto sizes = pluss::make_series({100.0, 200.0, 400.0});

  const auto traces = tils::parfor(sizes, [](double size) {
    const auto n = static_cast<std::int64_t>(size);
    const auto x = pluss::series::randn({n, n}, pluss::ScalarType::Float64, 1);
    return x.matmul(x.transpose(0, 1)).diagonal().sum().item<double>() / (size * size);
  }, 2);

  pluss::table::DataFrame({{"size", sizes}, {"mean_square", traces}}).show(std::cout);
}
```

**Output**

```text
=========================
     | size  mean_square
-------------------------
0    | 100   1.025825365
1    | 200   1.013123983
2    | 400   0.9976293432
-------------------------
[3 cs x 2 feat]
```

### Example 3: one worker runs in place, in order

With one worker the iterations run one after another on the calling thread, so a running total needs no protection.

```cpp
#include <pluss/pluss.h>
#include <pluss/tils.h>
#include <iostream>

namespace tils = pluss::tils;

int main() {
  const auto flows = pluss::make_series({120.0, -45.0, 80.0, -200.0, 95.0});
  double balance = 100.0;

  const auto balances = tils::parfor(flows, [&](double flow) {
    balance += flow;
    return balance;
  }, 1);

  pluss::table::DataFrame({{"flow", flows}, {"balance", balances}}).show(std::cout);
}
```

**Output**

```text
====================
     | flow  balance
--------------------
0    |  120  220
1    | -45   175
2    |  80   255
3    | -200  55
4    |  95   150
--------------------
[5 cs x 2 feat]
```

### Example 4: how many run together

The loop records how many iterations were running at once. It never exceeds the limit.

```cpp
#include <pluss/tils/kit/parallel.h>
#include <atomic>
#include <chrono>
#include <iostream>
#include <thread>

namespace tils = pluss::tils;

int main() {
  std::atomic<int> running{0}, most{0};

  tils::parfor(40, [&](std::int64_t) {
    const int now = ++running;
    int seen = most.load();
    while (now > seen && !most.compare_exchange_weak(seen, now)) {}
    std::this_thread::sleep_for(std::chrono::milliseconds(2));
    --running;
  }, 3);

  std::cout << "never more than three: " << (most.load() <= 3 ? "yes" : "no") << '\n';
}
```

**Output**

```text
never more than three: yes
```

## See also

[`threads`](parallel-threads.md) · [`chunk`](parallel-chunk.md) · [`seed`](parallel-seed.md)
