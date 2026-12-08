# wait

[Back to Parallel API Reference](parallel.md) · [Parallel guide](../manual/tils-parallel.md)

```cpp
template<class... Futures> void wait(const Futures&... futures);
template<class T> void wait(const std::vector<Future<T>>& futures);
```

Blocks until every task given is over. Name several futures, of any types, or give a vector of futures of one type.

`wait` is a meeting point and nothing more: it returns no values and raises no task errors. Call
[`get()`](parallel-future-get.md) afterwards for each result you need. Called from inside a task, `wait` runs a task
nobody has started on the waiting thread, so tasks can wait for tasks.

## Practical Examples

### Example 1: a vector of futures

After `wait`, every `get()` returns at once.

```cpp
#include <pluss/tils/kit/parallel.h>
#include <iostream>
#include <vector>

namespace tils = pluss::tils;

int main() {
  std::vector<tils::Future<int>> jobs;
  for (int i = 0; i < 5; ++i) jobs.push_back(tils::spawn([i] { return i * i; }));

  tils::wait(jobs);
  for (std::size_t i = 0; i < jobs.size(); ++i)
    std::cout << "task " << i << " -> " << jobs[i].get() << (jobs[i].ready() ? " (was ready)" : "") << '\n';
}
```

**Output**

```text
task 0 -> 0 (was ready)
task 1 -> 1 (was ready)
task 2 -> 4 (was ready)
task 3 -> 9 (was ready)
task 4 -> 16 (was ready)
```

### Example 2: futures of different types

Name them one after another.

```cpp
#include <pluss/tils/kit/parallel.h>
#include <iostream>
#include <string>

namespace tils = pluss::tils;

int main() {
  auto count = tils::spawn([] { return 3; });
  auto name = tils::spawn([] { return std::string("models"); });
  auto ratio = tils::spawn([] { return 0.75; });

  tils::wait(count, name, ratio);
  std::cout << count.get() << ' ' << name.get() << ", ratio " << ratio.get() << '\n';
}
```

**Output**

```text
3 models, ratio 0.75
```

### Example 3: waiting does not report errors

The failure is silent until `get()` is called.

```cpp
#include <pluss/tils/kit/parallel.h>
#include <iostream>

namespace tils = pluss::tils;

int main() {
  auto job = tils::spawn([]() -> int { PLUSS_FAIL("disk full"); });
  tils::wait(job);
  std::cout << "wait returned\n";
  try {
    job.get();
  } catch (const pluss::Error& e) {
    std::cout << e.message() << '\n';
  }
}
```

**Output**

```text
wait returned
spawn: the task failed: disk full
```

### Example 4: waiting inside a task

A task starts two more and waits for them. This works even with one thread.

```cpp
#include <pluss/tils/kit/parallel.h>
#include <iostream>

namespace tils = pluss::tils;

int main() {
  tils::threads(1);
  auto report = tils::spawn([] {
    auto left = tils::spawn([] { return 20; });
    auto right = tils::spawn([] { return 22; });
    tils::wait(left, right);
    return left.get() + right.get();
  });
  std::cout << report.get() << '\n';
}
```

**Output**

```text
42
```

## See also

[`next`](parallel-next.md) · [`get`](parallel-future-get.md)
