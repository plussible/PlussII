# Future::ready

[Back to Parallel API Reference](parallel.md) · [Parallel guide](../manual/tils-parallel.md)

```cpp
bool Future<T>::ready() const;
```

Says whether the task is over: finished, failed or cancelled. It never waits and never runs anything, so it is the way
to look at a task while doing something else. When it returns `true`, `get()` will not block.

## Practical Examples

### Example 1: before and after

The gate keeps the task running until the program lets it finish.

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
  auto job = tils::spawn([&gate] { gate.wait(); return 5; });

  std::cout << std::boolalpha << "ready while it waits: " << job.ready() << '\n';
  gate.open();
  std::cout << "value: " << job.get() << '\n';
  std::cout << "ready afterwards: " << job.ready() << '\n';
}
```

**Output**

```text
ready while it waits: false
value: 5
ready afterwards: true
```

### Example 2: finished, failed and cancelled are all ready

Ready means there is nothing more to wait for, not that there is a value.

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
  auto good = tils::spawn([] { return 1; });
  auto bad = tils::spawn([]() -> int { PLUSS_FAIL("no"); });
  tils::wait(good, bad);

  Gate gate;
  auto busy = tils::spawn([&gate] { gate.wait(); });
  auto dropped = tils::spawn([] { return 2; });
  dropped.cancel();

  std::cout << std::boolalpha;
  std::cout << "finished:  " << good.ready() << '\n';
  std::cout << "failed:    " << bad.ready() << '\n';
  std::cout << "cancelled: " << dropped.ready() << '\n';
  std::cout << "running:   " << busy.ready() << '\n';
  gate.open();
  busy.get();
}
```

**Output**

```text
finished:  true
failed:    true
cancelled: true
running:   false
```

### Example 3: a progress count

Count the tasks that are over while the rest carry on.

```cpp
#include <pluss/tils/kit/parallel.h>
#include <chrono>
#include <iostream>
#include <thread>
#include <vector>

namespace tils = pluss::tils;

int main() {
  tils::threads(4);
  std::vector<tils::Future<void>> jobs;
  for (int k = 1; k <= 4; ++k)
    jobs.push_back(tils::spawn([k] { std::this_thread::sleep_for(std::chrono::milliseconds(150 * k)); }));

  int last = -1, done = 0;
  while (done < 4) {
    done = 0;
    for (const auto& job : jobs) done += job.ready();
    if (done != last) std::cout << done << " of 4 finished\n";
    last = done;
    std::this_thread::sleep_for(std::chrono::milliseconds(20));
  }
}
```

**Output from one run**

```text
0 of 4 finished
1 of 4 finished
2 of 4 finished
3 of 4 finished
4 of 4 finished
```

## See also

[`wait_for`](parallel-future-wait-for.md) · [`next`](parallel-next.md)
