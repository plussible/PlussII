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

With the only thread busy, the second task is certainly still waiting its turn.

```cpp
#include <pluss/tils/kit/parallel.h>
#include <condition_variable>
#include <iostream>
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
  auto first = tils::spawn([&gate] { gate.wait(); return 1; });
  bool second_ran = false;
  auto second = tils::spawn([&second_ran] { second_ran = true; });

  std::cout << std::boolalpha << "cancelled: " << second.cancel() << '\n';
  gate.open();
  std::cout << "first:     " << first.get() << '\n';
  std::cout << "second ran: " << second_ran << '\n';
}
```

**Output**

```text
cancelled: true
first:     1
second ran: false
```

### Example 2: too late

A finished task cannot be cancelled, and neither can the same task twice.

```cpp
#include <pluss/tils/kit/parallel.h>
#include <condition_variable>
#include <iostream>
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
  auto done = tils::spawn([] { return 3; });
  done.get();
  std::cout << std::boolalpha << "a finished task: " << done.cancel() << '\n';

  tils::threads(1);
  Gate gate;
  auto busy = tils::spawn([&gate] { gate.wait(); });
  auto queued = tils::spawn([] {});
  std::cout << "a queued task:   " << queued.cancel() << '\n';
  std::cout << "the same again:  " << queued.cancel() << '\n';
  gate.open();
  busy.get();
}
```

**Output**

```text
a finished task: false
a queued task:   true
the same again:  false
```

### Example 3: stopping a running task with a flag

The task checks a flag between steps; the program raises it.

```cpp
#include <pluss/tils/kit/parallel.h>
#include <atomic>
#include <chrono>
#include <iostream>
#include <thread>

namespace tils = pluss::tils;

int main() {
  std::atomic<bool> stop{false};
  std::atomic<int> steps{0};
  auto search = tils::spawn([&] {
    while (!stop) {
      ++steps;
      std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }
    return std::string("stopped when asked");
  });

  while (steps < 10) std::this_thread::sleep_for(std::chrono::milliseconds(1));
  std::cout << std::boolalpha << "cancel() on a running task: " << search.cancel() << '\n';
  stop = true;
  std::cout << search.get() << '\n';
}
```

**Output**

```text
cancel() on a running task: false
stopped when asked
```

## See also

[`ready`](parallel-future-ready.md) · [`get`](parallel-future-get.md)
