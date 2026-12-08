# spawn

[Back to Parallel API Reference](parallel.md) · [Parallel guide](../manual/tils-parallel.md)

`spawn` starts one piece of work in the background and returns at once. What you get back is a
[`Future`](parallel-future.md): a handle you ask for the value later. Use it when the pieces of work are different
from one another, or when the caller has something else to do in the meantime. For the same work over many indices,
[`parfor`](parallel-parfor.md) and [`parmap`](parallel-parmap.md) are simpler.

```cpp
#include <pluss/tils/kit/parallel.h>   // or <pluss/tils.h>, which includes it
```

## Signature

```cpp
template<class Fn> Future<T> spawn(Fn fn);      // T is what fn() returns
```

`fn` takes no arguments. Give it its inputs by capturing them. It runs on the same pool of
[`threads()`](parallel-threads.md) threads as the loops; if all are busy it waits its turn.

## What to capture

The task may run after the line that spawned it, so capture **by value** (`[x]`) anything that might change or go out
of scope. Capture by reference (`[&data]`) only what stays alive and unchanged until you have called `get()` or
[`wait`](parallel-wait.md).

A `Future` does not wait when it is destroyed. A program that ends while tasks are still queued does not run them, so
call `get()` or `wait` for the work you need.

## Errors

An error inside the task does not appear where the task was spawned. It is kept, and raised as a `pluss::Error` when
you call [`get()`](parallel-future-get.md): the message begins `spawn: the task failed:`.

## Practical Examples

### Example 1: two different jobs at once

The jobs return different types, and each future remembers its own.

```cpp
#include <pluss/pluss.h>
#include <pluss/tils.h>
#include <iostream>
#include <string>

namespace tils = pluss::tils;

int main() {
  auto total = tils::spawn([] { return pluss::series::arange(1, 1001).sum().item<std::int64_t>(); });
  auto banner = tils::spawn([] { return std::string(12, '='); });

  std::cout << banner.get() << '\n';
  std::cout << "sum of 1..1000: " << total.get() << '\n';
}
```

**Output**

```text
============
sum of 1..1000: 500500
```

### Example 2: a function with arguments

Wrap the call in a lambda that captures the arguments by value. Each task in the loop gets its own `from` and `to`.

```cpp
#include <pluss/tils/kit/parallel.h>
#include <iostream>
#include <vector>

namespace tils = pluss::tils;

std::int64_t sum_of_squares(std::int64_t from, std::int64_t to) {
  std::int64_t total = 0;
  for (std::int64_t n = from; n < to; ++n) total += n * n;
  return total;
}

int main() {
  std::vector<tils::Future<std::int64_t>> parts;
  for (std::int64_t from = 0; from < 4000; from += 1000)
    parts.push_back(tils::spawn([from] { return sum_of_squares(from, from + 1000); }));

  std::int64_t total = 0;
  for (std::size_t k = 0; k < parts.size(); ++k) {
    const auto part = parts[k].get();
    total += part;
    std::cout << "task " << k << " -> " << part << '\n';
  }
  std::cout << "total: " << total << '\n';
}
```

**Output**

```text
task 0 -> 332833500
task 1 -> 2331833500
task 2 -> 6330833500
task 3 -> 12329833500
total: 21325334000
```

### Example 3: methods of a class

Two methods of one object that only read it can run at the same time. The object must outlive the tasks.

```cpp
#include <pluss/pluss.h>
#include <pluss/tils.h>
#include <iostream>
#include <utility>

namespace tils = pluss::tils;

class Report {
 public:
  explicit Report(pluss::Series values) : values_(std::move(values)) {}
  double mean() const { return values_.mean().item<double>(); }
  double spread() const { return values_.max().item<double>() - values_.min().item<double>(); }

 private:
  pluss::Series values_;
};

int main() {
  const Report report(pluss::make_series({4.0, 8.0, 15.0, 16.0, 23.0, 42.0}));

  auto mean = tils::spawn([&report] { return report.mean(); });
  auto spread = tils::spawn([&report] { return report.spread(); });

  std::cout << "mean:   " << mean.get() << '\n';
  std::cout << "spread: " << spread.get() << '\n';
}
```

**Output**

```text
mean:   18
spread: 38
```

### Example 4: work that returns nothing

A task may only do something. Its future is a `Future<void>`, and `get()` waits for it to finish.

```cpp
#include <pluss/tils/kit/parallel.h>
#include <algorithm>
#include <iostream>
#include <vector>

namespace tils = pluss::tils;

int main() {
  std::vector<int> evens = {8, 2, 6, 4}, odds = {9, 3, 7, 1};

  auto first = tils::spawn([&evens] { std::sort(evens.begin(), evens.end()); });
  auto second = tils::spawn([&odds] { std::sort(odds.begin(), odds.end()); });
  first.get();
  second.get();

  for (int v : evens) std::cout << v << ' ';
  std::cout << '\n';
  for (int v : odds) std::cout << v << ' ';
  std::cout << '\n';
}
```

**Output**

```text
2 4 6 8
1 3 7 9
```

### Example 5: tasks that spawn tasks

A task may spawn others and ask for their values. `get()` runs a task nobody has started yet on the calling thread,
so this never waits for a free thread, even when the pool has only one.

```cpp
#include <pluss/tils/kit/parallel.h>
#include <iostream>
#include <numeric>
#include <vector>

namespace tils = pluss::tils;

// Adds a range by splitting it in two until the pieces are small.
std::int64_t add(const std::vector<std::int64_t>& values, std::size_t from, std::size_t to) {
  if (to - from <= 1000)
    return std::accumulate(values.begin() + from, values.begin() + to, std::int64_t{0});
  const std::size_t middle = from + (to - from) / 2;
  auto left = tils::spawn([&values, from, middle] { return add(values, from, middle); });
  const std::int64_t right = add(values, middle, to);
  return left.get() + right;
}

int main() {
  std::vector<std::int64_t> values(20000);
  std::iota(values.begin(), values.end(), 1);

  std::cout << "on all cores: " << add(values, 0, values.size()) << '\n';
  tils::threads(1);
  std::cout << "on one thread: " << add(values, 0, values.size()) << '\n';
}
```

**Output**

```text
on all cores: 200010000
on one thread: 200010000
```

### Example 6: the caller keeps working

`spawn` returns immediately. Whatever the caller does next overlaps with the task.

```cpp
#include <pluss/tils/kit/parallel.h>
#include <chrono>
#include <iostream>
#include <thread>

namespace tils = pluss::tils;

int main() {
  auto load = tils::spawn([] {
    std::this_thread::sleep_for(std::chrono::milliseconds(200));   // stands in for reading a large file
    return 1000;
  });

  int ticks = 0;
  while (!load.ready()) {
    std::cout << "still loading, tick " << ++ticks << '\n';
    std::this_thread::sleep_for(std::chrono::milliseconds(60));
  }
  std::cout << "loaded " << load.get() << " rows\n";
}
```

**Output from one run**

```text
still loading, tick 1
still loading, tick 2
still loading, tick 3
still loading, tick 4
loaded 1000 rows
```

## See also

[`Future`](parallel-future.md) · [`wait`](parallel-wait.md) · [`next`](parallel-next.md) ·
[`parmap`](parallel-parmap.md)
