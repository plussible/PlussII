# Future

[Back to Parallel API Reference](parallel.md) · [Parallel guide](../manual/tils-parallel.md)

A `Future<T>` is the handle [`spawn`](parallel-spawn.md) returns: the value of type `T` that a task will produce.
Copies of a future are handles on the same task, so a future can be stored in a vector, passed to a function or kept in
a class.

A task is in one of four states: waiting for a thread, running, finished (with a value or with an error), or cancelled.

| Method | What it does | Page |
|---|---|---|
| `T get() const` | the value, waiting for it; raises the task's error | [get](parallel-future-get.md) |
| `bool ready() const` | whether the task is over, without waiting | [ready](parallel-future-ready.md) |
| `bool wait_for(double seconds) const` | waits at most that long | [wait_for](parallel-future-wait-for.md) |
| `bool cancel() const` | stops a task that has not started | [cancel](parallel-future-cancel.md) |
| `bool valid() const` | whether this handle has a task at all | [valid](parallel-future-valid.md) |

To wait for several at once use [`wait`](parallel-wait.md); to take them as they finish use [`next`](parallel-next.md).

## Practical Examples

### Example 1: a future in a class

A class can start its work when it is made and hand out the result when asked.

```cpp
#include <pluss/tils/kit/parallel.h>
#include <iostream>
#include <string>
#include <utility>

namespace tils = pluss::tils;

class Greeting {
 public:
  explicit Greeting(std::string name)
      : text_(tils::spawn([name = std::move(name)] { return "hello, " + name; })) {}
  std::string text() const { return text_.get(); }

 private:
  tils::Future<std::string> text_;
};

int main() {
  const Greeting greeting("Ama");
  std::cout << greeting.text() << '\n';
}
```

**Output**

```text
hello, Ama
```

### Example 2: copies share one task

The task runs once however many handles look at it.

```cpp
#include <pluss/tils/kit/parallel.h>
#include <atomic>
#include <iostream>

namespace tils = pluss::tils;

int main() {
  std::atomic<int> runs{0};
  auto first = tils::spawn([&runs] { ++runs; return 99; });
  auto copy = first;

  std::cout << first.get() << ' ' << copy.get() << '\n';
  std::cout << "times the task ran: " << runs.load() << '\n';
}
```

**Output**

```text
99 99
times the task ran: 1
```

### Example 3: passing futures around

A function can take futures as it would take values, and decide when to wait.

```cpp
#include <pluss/tils/kit/parallel.h>
#include <iostream>
#include <vector>

namespace tils = pluss::tils;

int total(const std::vector<tils::Future<int>>& parts) {
  int sum = 0;
  for (const auto& part : parts) sum += part.get();
  return sum;
}

int main() {
  std::vector<tils::Future<int>> parts;
  for (int i = 1; i <= 4; ++i) parts.push_back(tils::spawn([i] { return i * 10; }));
  std::cout << "total: " << total(parts) << '\n';
}
```

**Output**

```text
total: 100
```

## See also

[`spawn`](parallel-spawn.md) · [`wait`](parallel-wait.md) · [`next`](parallel-next.md)

```{toctree}
:maxdepth: 1
:hidden:

parallel-future-get
parallel-future-ready
parallel-future-wait-for
parallel-future-cancel
parallel-future-valid
```
