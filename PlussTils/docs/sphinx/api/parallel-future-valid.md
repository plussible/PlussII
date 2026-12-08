# Future::valid

[Back to Parallel API Reference](parallel.md) · [Parallel guide](../manual/tils-parallel.md)

```cpp
bool Future<T>::valid() const;
```

Says whether this handle has a task. A future made by [`spawn`](parallel-spawn.md) is valid; one that was only declared
is not, and asking it for anything else raises a `pluss::Error`.

## Practical Examples

### Example 1: declared and spawned

The same variable before and after it is given a task.

```cpp
#include <pluss/tils/kit/parallel.h>
#include <iostream>

namespace tils = pluss::tils;

int main() {
  tils::Future<int> job;
  std::cout << std::boolalpha << "declared: " << job.valid() << '\n';
  job = tils::spawn([] { return 4; });
  std::cout << "spawned:  " << job.valid() << '\n';
  std::cout << "value:    " << job.get() << '\n';
}
```

**Output**

```text
declared: false
spawned:  true
value:    4
```

### Example 2: work that is only sometimes started

A future left empty records that nothing was asked for.

```cpp
#include <pluss/tils/kit/parallel.h>
#include <iostream>

namespace tils = pluss::tils;

void run(bool with_check) {
  tils::Future<bool> check;
  if (with_check) check = tils::spawn([] { return true; });
  std::cout << "computing\n";
  if (check.valid()) std::cout << std::boolalpha << "check passed: " << check.get() << '\n';
  else std::cout << "no check asked for\n";
}

int main() {
  run(false);
  run(true);
}
```

**Output**

```text
computing
no check asked for
computing
check passed: true
```

### Example 3: asking an empty future

The error says where a future comes from.

```cpp
#include <pluss/tils/kit/parallel.h>
#include <iostream>

namespace tils = pluss::tils;

int main() {
  tils::Future<int> empty;
  try {
    empty.get();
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
