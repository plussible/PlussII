# Future::cancel

[Back to Parallel API Reference](parallel.md) · [Parallel guide](../manual/tils-parallel.md)

```cpp
bool Future<T>::cancel() const;
```

Stops a task that **has not started**, and returns `true` if it did. A task that is running or finished is left alone
and `cancel()` returns `false`. It cannot interrupt work in progress; a long task that should be stoppable needs a flag
of its own that it looks at.

## Practical Examples

### Example 1: a queued task

One thread, held by the first task: the second is still waiting and can be cancelled.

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
  tils::threads(1);
  Gate gate;
  auto first = tils::spawn([&] {
    gate.wait();
    return pluss::make_series({1.0, 2.0}).sum().item<double>();
  });
  auto second = tils::spawn([] { return pluss::series::randn({1000}).mean().item<double>(); });

  tils::println("cancelled: {}", second.cancel());
  gate.open();
  tils::println("the first still gives {}", first.get());
}
```

**Output**

```text
cancelled: true
the first still gives 3
```

### Example 2: too late

A finished task cannot be cancelled, and keeps its value.

```cpp
#include <pluss/pluss.h>
#include <pluss/tils.h>

namespace tils = pluss::tils;

int main() {
  auto top = tils::spawn([] { return pluss::make_series({4.0, 9.0, 1.0}).max().item<double>(); });
  top.get();

  tils::println("cancelled: {}", top.cancel());
  tils::println("value: {}", top.get());
}
```

**Output**

```text
cancelled: false
value: 9
```

### Example 3: stopping a running task with a flag

`cancel()` does not interrupt work. A long task looks at a flag of its own between steps.

```cpp
#include <pluss/tils/kit/parallel.h>
#include <atomic>
#include <chrono>
#include <iostream>
#include <thread>

namespace tils = pluss::tils;

int main() {
  std::atomic<bool> stop{false};
  auto search = tils::spawn([&] {
    long long steps = 0;
    while (!stop.load()) ++steps;
    return steps > 0;
  });

  std::this_thread::sleep_for(std::chrono::milliseconds(20));
  stop = true;
  std::cout << "stopped after doing some work: " << (search.get() ? "yes" : "no") << '\n';
}
```

**Output**

```text
stopped after doing some work: yes
```

## See also

[`ready`](parallel-future-ready.md) · [`get`](parallel-future-get.md)
