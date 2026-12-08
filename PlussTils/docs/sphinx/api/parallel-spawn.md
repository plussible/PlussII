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

Each `spawn` returns at once. `get()` waits for the value.

```cpp
#include <pluss/pluss.h>
#include <pluss/tils.h>

namespace tils = pluss::tils;

int main() {
  const auto x = pluss::series::randn({400, 400}, pluss::ScalarType::Float64, 3);

  auto gram = tils::spawn([x] { return x.matmul(x.transpose(0, 1)).diagonal().mean().item<double>(); });
  auto spread = tils::spawn([x] { return x.std().item<double>(); });

  tils::println("mean diagonal of x x': {:.3f}", gram.get());
  tils::println("standard deviation:    {:.4f}", spread.get());
}
```

**Output**

```text
mean diagonal of x x': 401.330
standard deviation:    1.0017
```

### Example 2: a table per task

Tasks may return different types, including tables.

```cpp
#include <pluss/pluss.h>
#include <pluss/tils.h>
#include <pluss/tils/kit/datastore.h>
#include <iostream>

namespace tils = pluss::tils;

int main() {
  auto sales = tils::spawn([] { return pluss::loader::datastore("sales").frame().head(3); });
  auto count = tils::spawn([] { return pluss::loader::datastore("sales").frame().ncases(); });

  sales.get().show(std::cout);
  tils::println("cases in all: {}", count.get());
}
```

**Output**

```text
===============================================
     | city    month    units  revenue  returns
-----------------------------------------------
0    | Accra   2024-01  116    27.84    3
1    | Tema    2024-01  90     19.8     2
2    | Kumasi  2024-01  144    33.84    4
-----------------------------------------------
[3 cs x 5 feat]
cases in all: 24
```

### Example 3: methods of a class

Capture the object by reference when it outlives the tasks, and call its `const` methods.

```cpp
#include <pluss/pluss.h>
#include <pluss/tils.h>
#include <cmath>
#include <utility>

namespace tils = pluss::tils;

class Returns {
 public:
  explicit Returns(pluss::Series x) : x_(std::move(x)) {}
  double mean() const { return x_.mean().item<double>(); }
  double volatility() const { return x_.std().item<double>() * std::sqrt(252.0); }
  double worst() const { return x_.min().item<double>(); }

 private:
  pluss::Series x_;
};

int main() {
  const Returns book(pluss::series::randn({2000}, pluss::ScalarType::Float64, 8) * 0.01);

  auto mean = tils::spawn([&] { return book.mean(); });
  auto vol = tils::spawn([&] { return book.volatility(); });
  auto worst = tils::spawn([&] { return book.worst(); });

  tils::println("daily mean {:.5f}, yearly volatility {:.4f}, worst day {:.4f}", mean.get(), vol.get(), worst.get());
}
```

**Output**

```text
daily mean 0.00026, yearly volatility 0.1565, worst day -0.0418
```

### Example 4: the caller keeps working

While the task runs, the program does something else, then collects.

```cpp
#include <pluss/pluss.h>
#include <pluss/tils.h>

namespace tils = pluss::tils;

int main() {
  auto slow = tils::spawn([] {
    const auto x = pluss::series::randn({2000000}, pluss::ScalarType::Float64, 4);
    return x.abs().mean().item<double>();
  });

  tils::println("meanwhile: 1 + ... + 100 = {:.0f}", pluss::series::arange(1, 101, 1, pluss::ScalarType::Float64).sum().item<double>());
  tils::println("from the task: {:.4f}", slow.get());
}
```

**Output**

```text
meanwhile: 1 + ... + 100 = 5050
from the task: 0.7976
```

### Example 5: tasks that spawn tasks

A task may start tasks and wait for them.

```cpp
#include <pluss/tils/kit/parallel.h>
#include <iostream>

namespace tils = pluss::tils;

long long fibonacci(int n) {
  if (n < 20) return n < 2 ? n : fibonacci(n - 1) + fibonacci(n - 2);
  auto left = tils::spawn([n] { return fibonacci(n - 1); });
  const long long right = fibonacci(n - 2);
  return left.get() + right;
}

int main() { std::cout << "fibonacci(27) = " << fibonacci(27) << '\n'; }
```

**Output**

```text
fibonacci(27) = 196418
```

## See also

[`Future`](parallel-future.md) · [`wait`](parallel-wait.md) · [`next`](parallel-next.md) ·
[`parmap`](parallel-parmap.md)
