# next

[Back to Parallel API Reference](parallel.md) · [Parallel guide](../manual/tils-parallel.md)

```cpp
template<class T> std::size_t next(std::vector<Future<T>>& futures);
```

Returns the position of a task that is over and that `next` has not returned before, waiting for one if there is none
yet. Use it to handle results as they arrive instead of in the order the tasks were started.

- Each position is returned once. Calling `next` more times than there are futures raises a `pluss::Error`.
- A failed or cancelled task counts as over. `get()` on that element tells you which.
- When several are over at the moment you ask, the one earliest in the vector is returned.

## Practical Examples

### Example 1: in the order they finish

The tasks take different times; each is reported as soon as it is done.

```cpp
#include <pluss/tils/kit/parallel.h>
#include <chrono>
#include <iostream>
#include <string>
#include <thread>
#include <vector>

namespace tils = pluss::tils;

int main() {
  tils::threads(4);
  const std::vector<std::pair<std::string, int>> orders = {{"stew", 600}, {"salad", 100}, {"rice", 350}};
  std::vector<tils::Future<std::string>> kitchen;
  for (const auto& [dish, ms] : orders) {
    kitchen.push_back(tils::spawn([dish = dish, ms = ms] {
      std::this_thread::sleep_for(std::chrono::milliseconds(ms));
      return dish;
    }));
  }
  for (std::size_t served = 0; served < kitchen.size(); ++served) {
    const std::size_t i = tils::next(kitchen);
    std::cout << "order " << i << " is ready: " << kitchen[i].get() << '\n';
  }
}
```

**Output**

```text
order 1 is ready: salad
order 2 is ready: rice
order 0 is ready: stew
```

### Example 2: stopping at the first good answer

Several ways of looking for the same thing; take whichever succeeds first and cancel the rest.

```cpp
#include <pluss/tils/kit/parallel.h>
#include <chrono>
#include <iostream>
#include <thread>
#include <vector>

namespace tils = pluss::tils;

int main() {
  tils::threads(2);
  std::vector<tils::Future<int>> attempts;
  for (int start = 0; start < 6; ++start) {
    attempts.push_back(tils::spawn([start] {
      std::this_thread::sleep_for(std::chrono::milliseconds(start == 0 ? 400 : 50));
      PLUSS_CHECK(start != 0, "start 0 leads nowhere");
      return start * 111;
    }));
  }
  for (std::size_t seen = 0; seen < attempts.size(); ++seen) {
    const std::size_t i = tils::next(attempts);
    try {
      std::cout << "first answer, from start " << i << ": " << attempts[i].get() << '\n';
      break;
    } catch (const pluss::Error& e) {
      std::cout << e.message() << '\n';
    }
  }
  for (const auto& attempt : attempts) attempt.cancel();
}
```

**Output from one run**

```text
first answer, from start 1: 111
```

### Example 3: a total that does not depend on the order

Add results as they come; the sum is the same whatever the order.

```cpp
#include <pluss/tils/kit/parallel.h>
#include <iostream>
#include <vector>

namespace tils = pluss::tils;

int main() {
  std::vector<tils::Future<int>> jobs;
  for (int i = 1; i <= 6; ++i) jobs.push_back(tils::spawn([i] { return i; }));

  int total = 0;
  for (std::size_t k = 0; k < jobs.size(); ++k) total += jobs[tils::next(jobs)].get();
  std::cout << "total: " << total << '\n';
}
```

**Output**

```text
total: 21
```

### Example 4: nothing left

Asking once more than there are tasks is an error.

```cpp
#include <pluss/tils/kit/parallel.h>
#include <iostream>
#include <vector>

namespace tils = pluss::tils;

int main() {
  std::vector<tils::Future<int>> jobs = {tils::spawn([] { return 1; })};
  std::cout << "position " << tils::next(jobs) << '\n';
  try {
    tils::next(jobs);
  } catch (const pluss::Error& e) {
    std::cout << e.message() << '\n';
  }
}
```

**Output**

```text
position 0
next: every future has already been given; there is nothing left to wait for
```

## See also

[`wait`](parallel-wait.md) · [`spawn`](parallel-spawn.md)
