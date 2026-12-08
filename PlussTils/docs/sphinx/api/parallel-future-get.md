# Future::get

[Back to Parallel API Reference](parallel.md) · [Parallel guide](../manual/tils-parallel.md)

```cpp
T Future<T>::get() const;
```

Waits until the task has finished and returns its value. For a `Future<void>` it only waits.

- A task that **has not started** runs at once on the thread that asks. A task can therefore wait for another task
  without ever standing in line behind it.
- A task that **failed** raises a `pluss::Error` beginning `spawn: the task failed:`.
- A task that was **cancelled** raises a `pluss::Error`, since there is no value.
- `get()` may be called as often as you like. Each call returns a copy of the value, or raises the same error.

## Practical Examples

### Example 1: the value, twice

`get()` can be called again; the work is not repeated.

```cpp
#include <pluss/pluss.h>
#include <pluss/tils.h>
#include <iostream>

namespace tils = pluss::tils;

int main() {
  auto total = tils::spawn([] { return pluss::series::arange(1, 1001, 1, pluss::ScalarType::Float64).sum(); });

  std::cout << total.get() << '\n';
  tils::println("again: {:.0f}", total.get().item<double>());
}
```

**Output**

```text
pluss::Series(shape=[], strides=[], dtype=float64, platform=cpu, numel=1, contiguous=true)
data=500500
again: 500500
```

### Example 2: one result per task, good or bad

A failed task raises at `get()`, so each can be handled by itself.

```cpp
#include <pluss/pluss.h>
#include <pluss/tils.h>
#include <cmath>
#include <string>
#include <vector>

namespace tils = pluss::tils;

int main() {
  std::vector<tils::Future<double>> logs;
  for (const double price : pluss::make_series({101.0, -3.0, 99.5}).items<double>()) {
    logs.push_back(tils::spawn([price] {
      PLUSS_CHECK(price > 0.0, "price " + std::to_string(price) + " is not positive");
      return std::log(price);
    }));
  }

  for (const auto& value : logs) {
    try {
      tils::println("log price {:.4f}", value.get());
    } catch (const pluss::Error& e) {
      tils::println("{}", e.message());
    }
  }
}
```

**Output**

```text
log price 4.6151
spawn: the task failed: price -3.000000 is not positive
log price 4.6002
```

### Example 3: a task that was cancelled

There is no value to give, so `get()` says so. The first task holds the only thread, so the second cannot have started.

```cpp
#include <pluss/tils/kit/parallel.h>
#include <condition_variable>
#include <mutex>
#include <iostream>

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
  tils::threads(1);
  Gate gate;
  auto first = tils::spawn([&] { gate.wait(); });
  auto second = tils::spawn([] { return 2; });
  second.cancel();
  gate.open();
  first.get();

  try {
    std::cout << second.get() << '\n';
  } catch (const pluss::Error& e) {
    std::cout << e.message() << '\n';
  }
}
```

**Output**

```text
Future::get: the task was cancelled before it ran
```

## See also

[`ready`](parallel-future-ready.md) · [`wait_for`](parallel-future-wait-for.md) · [`wait`](parallel-wait.md)
