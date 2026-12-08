# Future::valid

[Back to Parallel API Reference](parallel.md) · [Parallel guide](../manual/tils-parallel.md)

```cpp
bool Future<T>::valid() const;
```

Says whether this handle has a task. A future made by [`spawn`](parallel-spawn.md) is valid; one that was only declared
is not, and asking it for anything else raises a `pluss::Error`.

## Practical Examples

### Example 1: declared and spawned

A future has a task once one is assigned to it.

```cpp
#include <pluss/pluss.h>
#include <pluss/tils.h>
#include <iostream>

namespace tils = pluss::tils;

int main() {
  tils::Future<pluss::Series> squares;
  tils::println("declared: {}", squares.valid());

  squares = tils::spawn([] { return pluss::series::arange(1, 5, 1, pluss::ScalarType::Float64).pow(2.0); });
  tils::println("spawned: {}", squares.valid());
  std::cout << squares.get() << '\n';
}
```

**Output**

```text
declared: false
spawned: true
pluss::Series(shape=[4], strides=[1], dtype=float64, platform=cpu, numel=4, contiguous=true)
data=[1, 4, 9, 16]
```

### Example 2: work that is only sometimes started

Check `valid()` before collecting something that may never have been started.

```cpp
#include <pluss/pluss.h>
#include <pluss/tils.h>

namespace tils = pluss::tils;

int main() {
  const auto returns = pluss::make_series({0.01, -0.07, 0.02, 0.004});
  tils::Future<double> stress;
  if (returns.min().item<double>() < -0.05) {
    stress = tils::spawn([returns] { return (returns * 3.0).min().item<double>(); });
  }

  if (stress.valid()) tils::println("stressed worst day: {:.2f}", stress.get());
  else tils::println("no stress test needed");
}
```

**Output**

```text
stressed worst day: -0.21
```

### Example 3: asking an empty future

Using a future with no task raises an error.

```cpp
#include <pluss/tils/kit/parallel.h>
#include <iostream>

namespace tils = pluss::tils;

int main() {
  const tils::Future<int> nothing;
  try {
    std::cout << nothing.get() << '\n';
  } catch (const pluss::Error& e) {
    std::cout << e.message() << '\n';
  }
}
```

**Output**

```text
Future: this future has no task; get one from spawn(...)
```

## See also

[`Future`](parallel-future.md) · [`spawn`](parallel-spawn.md)
