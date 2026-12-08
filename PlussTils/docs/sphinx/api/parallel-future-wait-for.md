# Future::wait_for

[Back to Parallel API Reference](parallel.md) · [Parallel guide](../manual/tils-parallel.md)

```cpp
bool Future<T>::wait_for(double seconds) const;
```

Waits until the task is over, but no longer than `seconds` (a fraction such as `0.25` is fine). It returns `true` if
the task is over and `false` if the time ran out. Running out of time changes nothing: the task carries on, and you may
wait again.

## Practical Examples

### Example 1: time runs out, then it does not

The first wait cannot succeed, because the task is waiting for the program.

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
  Gate gate;
  auto job = tils::spawn([&gate] { gate.wait(); return 8; });

  std::cout << std::boolalpha << "within 0.05 s: " << job.wait_for(0.05) << '\n';
  gate.open();
  std::cout << "within 5 s:    " << job.wait_for(5.0) << '\n';
  std::cout << "value:         " << job.get() << '\n';
}
```

**Output**

```text
within 0.05 s: false
within 5 s:    true
value:         8
```

### Example 2: zero seconds is a look

`wait_for(0.0)` answers immediately, like `ready()`.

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
  Gate gate;
  auto job = tils::spawn([&gate] { gate.wait(); });
  std::cout << std::boolalpha << job.wait_for(0.0) << '\n';
  gate.open();
  job.get();
  std::cout << job.wait_for(0.0) << '\n';
}
```

**Output**

```text
false
true
```

### Example 3: showing that something is happening

Wait a little, report, and wait again.

```cpp
#include <pluss/tils/kit/parallel.h>
#include <chrono>
#include <iostream>
#include <thread>

namespace tils = pluss::tils;

int main() {
  auto fit = tils::spawn([] {
    std::this_thread::sleep_for(std::chrono::milliseconds(350));   // stands in for fitting a model
    return 0.93;
  });

  while (!fit.wait_for(0.1)) std::cout << "fitting...\n";
  std::cout << "score: " << fit.get() << '\n';
}
```

**Output from one run**

```text
fitting...
fitting...
fitting...
score: 0.93
```

## See also

[`ready`](parallel-future-ready.md) · [`cancel`](parallel-future-cancel.md)
