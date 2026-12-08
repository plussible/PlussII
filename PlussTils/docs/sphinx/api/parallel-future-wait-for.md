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

The first wait gives up because the gate is shut.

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
  auto sum = tils::spawn([&] {
    gate.wait();
    return pluss::make_series({2.0, 3.0, 5.0}).sum().item<double>();
  });

  tils::println("over within 0.05 s: {}", sum.wait_for(0.05));
  gate.open();
  tils::println("over within a minute: {}", sum.wait_for(60.0));
  tils::println("value: {}", sum.get());
}
```

**Output**

```text
over within 0.05 s: false
over within a minute: true
value: 10
```

### Example 2: zero seconds is a look

`wait_for(0)` returns at once with the current state.

```cpp
#include <pluss/pluss.h>
#include <pluss/tils.h>
#include <iostream>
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
  auto model = tils::spawn([&] {
    gate.wait();
    return pluss::series::linspace(0.0, 1.0, 5, pluss::ScalarType::Float64);
  });

  tils::println("now: {}", model.wait_for(0.0));
  gate.open();
  std::cout << model.get() << '\n';
}
```

**Output**

```text
now: false
pluss::Series(shape=[5], strides=[1], dtype=float64, platform=cpu, numel=5, contiguous=true)
data=[0, 0.25, 0.5, 0.75, 1]
```

### Example 3: showing that something is happening

Wait in short steps and report between them. How many dots appear depends on the machine.

```cpp
#include <pluss/tils/kit/parallel.h>
#include <chrono>
#include <iostream>
#include <thread>

namespace tils = pluss::tils;

int main() {
  auto job = tils::spawn([] {
    std::this_thread::sleep_for(std::chrono::milliseconds(120));
    return 42;
  });

  while (!job.wait_for(0.05)) std::cout << '.' << std::flush;
  std::cout << " done: " << job.get() << '\n';
}
```

**Output from one run**

```text
.. done: 42
```

## See also

[`ready`](parallel-future-ready.md) · [`cancel`](parallel-future-cancel.md)
