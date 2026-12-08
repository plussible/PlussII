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

Wait for all of them, then read them in order.

```cpp
#include <pluss/pluss.h>
#include <pluss/tils.h>
#include <vector>

namespace tils = pluss::tils;

int main() {
  const auto lengths = pluss::make_series({10.0, 100.0, 1000.0});
  std::vector<tils::Future<double>> jobs;
  for (const double n : lengths.items<double>()) {
    jobs.push_back(tils::spawn([n] {
      return pluss::series::arange(1, static_cast<std::int64_t>(n) + 1, 1, pluss::ScalarType::Float64).mean().item<double>();
    }));
  }
  tils::wait(jobs);

  for (std::size_t i = 0; i < jobs.size(); ++i) tils::println("job {} -> mean {}", i, jobs[i].get());
}
```

**Output**

```text
job 0 -> mean 5.5
job 1 -> mean 50.5
job 2 -> mean 500.5
```

### Example 2: futures of different types

Name them one after another.

```cpp
#include <pluss/pluss.h>
#include <pluss/tils.h>
#include <iostream>

namespace tils = pluss::tils;

int main() {
  auto names = tils::spawn([] { return pluss::make_note({"gold", "oil"}); });
  auto prices = tils::spawn([] { return pluss::make_series({2331.5, 78.2}); });
  tils::wait(names, prices);

  pluss::table::DataFrame({{"asset", names.get()}, {"price", prices.get()}}).show(std::cout);
}
```

**Output**

```text
====================
     | asset  price
--------------------
0    | gold   2331.5
1    | oil    78.2
--------------------
[2 cs x 2 feat]
```

### Example 3: waiting does not report errors

`wait` only waits. The error appears at `get()`.

```cpp
#include <pluss/tils/kit/parallel.h>
#include <iostream>

namespace tils = pluss::tils;

int main() {
  auto broken = tils::spawn([]() -> int { PLUSS_FAIL("the file is missing"); });
  tils::wait(broken);
  std::cout << "wait returned\n";

  try {
    std::cout << broken.get() << '\n';
  } catch (const pluss::Error& e) {
    std::cout << e.message() << '\n';
  }
}
```

**Output**

```text
wait returned
spawn: the task failed: the file is missing
```

## See also

[`next`](parallel-next.md) · [`get`](parallel-future-get.md)
