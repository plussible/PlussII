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

The class starts its calculation when it is built and gives the answer when asked.

```cpp
#include <pluss/pluss.h>
#include <pluss/tils.h>
#include <iostream>

namespace tils = pluss::tils;

class Covariance {
 public:
  explicit Covariance(pluss::Series returns)
      : result_(tils::spawn([returns] {
          const auto centred = returns - returns.mean(0);
          return pluss::Series(centred.transpose(0, 1).matmul(centred) / static_cast<double>(returns.size(0) - 1));
        })) {}

  pluss::Series matrix() const { return result_.get(); }

 private:
  tils::Future<pluss::Series> result_;
};

int main() {
  const Covariance covariance(pluss::series::randn({1000, 3}, pluss::ScalarType::Float64, 2));
  std::cout << covariance.matrix() << '\n';
}
```

**Output**

```text
pluss::Series(shape=[3,3], strides=[3,1], dtype=float64, platform=cpu, numel=9, contiguous=true)
data=[[0.99184369, -0.038084181, 0.033827511],
  [-0.038084181, 1.0363504, -0.035515241],
  [0.033827511, -0.035515241, 1.0135843]]
```

### Example 2: copies share one task

Copying a future copies the handle. The work happens once.

```cpp
#include <pluss/pluss.h>
#include <pluss/tils.h>
#include <atomic>

namespace tils = pluss::tils;

int main() {
  std::atomic<int> runs{0};
  const auto first = tils::spawn([&] {
    ++runs;
    return pluss::series::arange(1, 6, 1, pluss::ScalarType::Float64).prod().item<double>();
  });
  const auto copy = first;

  tils::println("first: {:.0f}, copy: {:.0f}, times run: {}", first.get(), copy.get(), runs.load());
}
```

**Output**

```text
first: 120, copy: 120, times run: 1
```

### Example 3: passing futures around

A function can take futures and wait for them where it needs the values.

```cpp
#include <pluss/tils/kit/parallel.h>
#include <iostream>

namespace tils = pluss::tils;

int add(const tils::Future<int>& a, const tils::Future<int>& b) { return a.get() + b.get(); }

int main() {
  const auto a = tils::spawn([] { return 40; });
  const auto b = tils::spawn([] { return 2; });
  std::cout << "sum: " << add(a, b) << '\n';
}
```

**Output**

```text
sum: 42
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
