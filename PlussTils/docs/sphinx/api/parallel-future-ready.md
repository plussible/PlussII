# Future::ready

[Back to Parallel API Reference](parallel.md) · [Parallel guide](../manual/tils-parallel.md)

```cpp
bool Future<T>::ready() const;
```

Says whether the task is over: finished, failed or cancelled. It never waits and never runs anything, so it is the way
to look at a task while doing something else. When it returns `true`, `get()` will not block.

## Practical Examples

### Example 1: before and after

The task cannot finish until the gate opens.

```cpp
#include <pluss/pluss.h>
#include <pluss/tils.h>
#include <condition_variable>
#include <mutex>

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
  Gate gate;
  auto mean = tils::spawn([&] {
    gate.wait();
    return pluss::series::arange(0, 11, 1, pluss::ScalarType::Float64).mean().item<double>();
  });

  tils::println("ready before: {}", mean.ready());
  gate.open();
  const double value = mean.get();
  tils::println("ready after: {}, value {}", mean.ready(), value);
}
```

**Output**

```text
ready before: false
ready after: true, value 5
```

### Example 2: finished, failed and cancelled are all ready

`ready()` says the task is over, not that it succeeded.

```cpp
#include <pluss/pluss.h>
#include <pluss/tils.h>
#include <condition_variable>
#include <mutex>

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
  auto good = tils::spawn([] { return pluss::make_series({1.0, 2.0}).sum().item<double>(); });
  auto bad = tils::spawn([]() -> double { PLUSS_FAIL("no data"); });
  tils::wait(good, bad);

  tils::threads(1);
  Gate gate;
  auto holds = tils::spawn([&] { gate.wait(); });
  auto dropped = tils::spawn([] { return 0.0; });
  dropped.cancel();

  tils::println("finished {}, failed {}, cancelled {}", good.ready(), bad.ready(), dropped.ready());
  gate.open();
  holds.get();
}
```

**Output**

```text
finished true, failed true, cancelled true
```

### Example 3: a progress count

Count how many of several tasks are over, here after waiting for them.

```cpp
#include <pluss/tils/kit/parallel.h>
#include <iostream>
#include <vector>

namespace tils = pluss::tils;

int main() {
  std::vector<tils::Future<double>> jobs;
  for (int k = 1; k <= 4; ++k) jobs.push_back(tils::spawn([k] { return static_cast<double>(k * k); }));
  tils::wait(jobs);

  int over = 0;
  for (const auto& job : jobs) over += job.ready() ? 1 : 0;
  std::cout << over << " of " << jobs.size() << " finished\n";
}
```

**Output**

```text
4 of 4 finished
```

## See also

[`wait_for`](parallel-future-wait-for.md) · [`next`](parallel-next.md)
