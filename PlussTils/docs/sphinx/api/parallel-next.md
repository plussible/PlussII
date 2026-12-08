# next

[Back to Parallel API Reference](parallel.md) · [Parallel guide](../manual/tils-parallel.md)

```cpp
template<class T> std::size_t next(std::vector<Future<T>>& futures);
```

Returns the position of a task that is over and that `next` has not returned before, waiting for one if there is none
yet. Use it to handle results as they arrive instead of in the order the tasks were started.

- Each position is returned once. Calling `next` more times than there are futures raises a `pluss::Error`.
- A failed or cancelled task counts as over. `get()` on that element tells you which.
- When several are over at the moment you ask, the one earliest in the vector is returned.

## Practical Examples

### Example 1: in the order they finish

The second job cannot finish before the first has been collected, so the order is certain here.

```cpp
#include <pluss/pluss.h>
#include <pluss/tils.h>
#include <condition_variable>
#include <mutex>
#include <vector>

namespace tils = pluss::tils;

// A gate a task waits at until main() opens it, so "still running" is certain and not a matter of timing.
class Gate {
 public:
  void open() {
    {
      std::lock_guard<std::mutex> lock(mutex_);
      open_ = true;
    }
    opened_.notify_all();
  }
  void wait() {
    std::unique_lock<std::mutex> lock(mutex_);
    opened_.wait(lock, [this] { return open_; });
  }

 private:
  std::mutex mutex_;
  std::condition_variable opened_;
  bool open_ = false;
};

int main() {
  tils::threads(2);
  Gate gate;
  std::vector<tils::Future<double>> jobs;
  jobs.push_back(tils::spawn([&] {
    gate.wait();
    return pluss::make_series({1.0, 2.0}).sum().item<double>();
  }));
  jobs.push_back(tils::spawn([] { return pluss::make_series({10.0, 20.0}).sum().item<double>(); }));

  const auto first = tils::next(jobs);
  tils::println("job {} finished first with {}", first, jobs[first].get());
  gate.open();
  const auto second = tils::next(jobs);
  tils::println("then job {} with {}", second, jobs[second].get());
}
```

**Output**

```text
job 1 finished first with 30
then job 0 with 3
```

### Example 2: a total that does not depend on the order

Add results as they arrive. These are whole numbers, so any order gives one total.

```cpp
#include <pluss/pluss.h>
#include <pluss/tils.h>
#include <vector>

namespace tils = pluss::tils;

int main() {
  std::vector<tils::Future<double>> blocks;
  for (int b = 0; b < 8; ++b) {
    blocks.push_back(tils::spawn([b] {
      return pluss::series::arange(b * 1000, (b + 1) * 1000, 1, pluss::ScalarType::Float64).sum().item<double>();
    }));
  }

  double total = 0.0;
  for (std::size_t k = 0; k < blocks.size(); ++k) total += blocks[tils::next(blocks)].get();
  tils::println("total: {:.0f}", total);
}
```

**Output**

```text
total: 31996000
```

### Example 3: nothing left

Asking once more than there are futures is an error.

```cpp
#include <pluss/tils/kit/parallel.h>
#include <iostream>
#include <vector>

namespace tils = pluss::tils;

int main() {
  std::vector<tils::Future<int>> jobs{tils::spawn([] { return 1; })};
  tils::next(jobs);
  try {
    tils::next(jobs);
  } catch (const pluss::Error& e) {
    std::cout << e.message() << '\n';
  }
}
```

**Output**

```text
next: every future has already been given; there is nothing left to wait for
```

## See also

[`wait`](parallel-wait.md) · [`spawn`](parallel-spawn.md)
