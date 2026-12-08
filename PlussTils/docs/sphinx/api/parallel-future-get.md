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

The second call does not run anything again.

```cpp
#include <pluss/tils/kit/parallel.h>
#include <iostream>

namespace tils = pluss::tils;

int main() {
  auto answer = tils::spawn([] { return 6 * 7; });
  std::cout << "first:  " << answer.get() << '\n';
  std::cout << "second: " << answer.get() << '\n';
}
```

**Output**

```text
first:  42
second: 42
```

### Example 2: the error of a failed task

The error is raised where the value is asked for, not where the task was started.

```cpp
#include <pluss/tils/kit/parallel.h>
#include <iostream>

namespace tils = pluss::tils;

int main() {
  auto reading = tils::spawn([]() -> double { PLUSS_FAIL("sensor 3 did not answer"); });
  std::cout << "the task was started\n";
  try {
    std::cout << reading.get() << '\n';
  } catch (const pluss::Error& e) {
    std::cout << e.message() << '\n';
  }
}
```

**Output**

```text
the task was started
spawn: the task failed: sensor 3 did not answer
```

### Example 3: one result per task, good or bad

Ask each future separately, so one failure does not hide the other results.

```cpp
#include <pluss/tils/kit/parallel.h>
#include <iostream>
#include <string>
#include <vector>

namespace tils = pluss::tils;

int main() {
  std::vector<tils::Future<int>> jobs;
  for (int divisor : {5, 0, 4}) {
    jobs.push_back(tils::spawn([divisor] {
      PLUSS_CHECK(divisor != 0, "cannot divide by zero");
      return 100 / divisor;
    }));
  }
  for (std::size_t i = 0; i < jobs.size(); ++i) {
    try {
      std::cout << "task " << i << " -> " << jobs[i].get() << '\n';
    } catch (const pluss::Error& e) {
      std::cout << "task " << i << " -> " << e.message() << '\n';
    }
  }
}
```

**Output**

```text
task 0 -> 20
task 1 -> task 1 -> spawn: the task failed: cannot divide by zero
task 2 -> 25
```

### Example 4: a task that was cancelled

Cancelling happens before the task starts, here made certain by keeping the only thread busy.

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
  auto busy = tils::spawn([&gate] { gate.wait(); });
  auto queued = tils::spawn([] { return 1; });
  queued.cancel();
  try {
    queued.get();
  } catch (const pluss::Error& e) {
    std::cout << e.message() << '\n';
  }
  gate.open();
  busy.get();
}
```

**Output**

```text
Future::get: the task was cancelled before it ran
```

## See also

[`ready`](parallel-future-ready.md) · [`wait_for`](parallel-future-wait-for.md) · [`wait`](parallel-wait.md)
