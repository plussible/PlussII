# seed

[Back to Parallel API Reference](parallel.md) · [Parallel guide](../manual/tils-parallel.md)

`seed` is the option of [`parfor`](parallel-parfor.md) and [`parmap`](parallel-parmap.md) that fixes the random numbers
of a loop. A body that takes two parameters, `(index, seed)`, receives a seed of its own for each index.

The seed of an iteration is `pluss::tils::derive_seed(base, index)`, where `base` is the option, or
`pluss::tils::rng_seed()` when the option is not set. It depends on those two numbers only. So:

- the same base gives the same results on every run, with any number of threads;
- one iteration can be run again on its own, to look at it closely;
- different indices get unrelated random numbers, and so do different bases: numbering runs 1, 2, 3 is safe.

Use the seed you are handed. A seed written into the body gives every iteration the same numbers, and a seed taken from
a counter the iterations share depends on which thread got there first.

## Practical Examples

### Example 1: the same base, the same results

A different base gives different numbers.

```cpp
#include <pluss/pluss.h>
#include <pluss/tils.h>
#include <iomanip>
#include <iostream>
#include <vector>

namespace tils = pluss::tils;

int main() {
  const auto roll = [](std::uint64_t base) {
    return tils::parmap(6, [](std::int64_t, std::uint64_t seed) {
      return pluss::series::randn({1}, pluss::ScalarType::Float64, seed).items<double>()[0];
    }, {.seed = base});
  };
  const auto a = roll(42).items<double>(), b = roll(42).items<double>(), c = roll(43).items<double>();

  std::cout << std::fixed << std::setprecision(4) << "iteration   base 42   base 42   base 43\n";
  for (std::size_t i = 0; i < a.size(); ++i)
    std::cout << std::setw(9) << i << std::setw(10) << a[i] << std::setw(10) << b[i] << std::setw(10) << c[i] << '\n';
}
```

**Output**

```text
iteration   base 42   base 42   base 43
        0    1.2130    1.2130   -0.9882
        1   -1.8660   -1.8660   -0.5548
        2    2.2316    2.2316    0.0448
        3    0.4460    0.4460   -1.6533
        4   -1.5808   -1.5808    0.3245
        5    0.2140    0.2140   -0.1914
```

### Example 2: running one iteration again

`derive_seed` gives the very seed the loop handed out, so iteration 3 can be reproduced without the other thousand.

```cpp
#include <pluss/pluss.h>
#include <pluss/tils.h>
#include <iomanip>
#include <iostream>

namespace tils = pluss::tils;

double worst_step(std::uint64_t seed) {
  return pluss::series::randn({250}, pluss::ScalarType::Float64, seed).min().item<double>();
}

int main() {
  const auto all = tils::parmap(1000, [](std::int64_t, std::uint64_t seed) { return worst_step(seed); }, {.seed = 7});

  std::cout << std::setprecision(10);
  std::cout << "in the loop:  " << all.items<double>()[3] << '\n';
  std::cout << "on its own:   " << worst_step(tils::derive_seed(7, 3)) << '\n';
}
```

**Output**

```text
in the loop:  -2.600245714
on its own:   -2.600245714
```

### Example 3: no seed option: the program-wide seed

`pluss::tils::rng_seed(value)` sets the base for every loop that does not name one.

```cpp
#include <pluss/tils/kit/parallel.h>
#include <iostream>
#include <vector>

namespace tils = pluss::tils;

std::vector<std::uint64_t> seeds() {
  std::vector<std::uint64_t> out(3);
  tils::parfor(3, [&](std::int64_t i, std::uint64_t seed) { out[i] = seed % 100000; });
  return out;
}

int main() {
  tils::rng_seed(1);
  const auto first = seeds();
  tils::rng_seed(2);
  const auto second = seeds();
  tils::rng_seed(1);
  const auto again = seeds();

  for (std::size_t i = 0; i < 3; ++i)
    std::cout << "iteration " << i << ": " << first[i] << "  " << second[i] << "  " << again[i] << '\n';
}
```

**Output**

```text
iteration 0: 24158  11636  24158
iteration 1: 90915  29605  90915
iteration 2: 81227  5324  81227
```

### Example 4: the seed follows the index

A loop over part of a range gives each index the same seed as a loop over all of it.

```cpp
#include <pluss/tils/kit/parallel.h>
#include <iostream>
#include <vector>

namespace tils = pluss::tils;

int main() {
  std::vector<std::uint64_t> whole(6), part(6, 0);
  tils::parfor(6, [&](std::int64_t i, std::uint64_t seed) { whole[i] = seed; }, {.seed = 5});
  tils::parfor(2, 4, [&](std::int64_t i, std::uint64_t seed) { part[i] = seed; }, {.seed = 5});

  std::cout << std::boolalpha;
  for (int i = 2; i < 4; ++i) std::cout << "index " << i << " has the same seed: " << (whole[i] == part[i]) << '\n';
}
```

**Output**

```text
index 2 has the same seed: true
index 3 has the same seed: true
```

## See also

[`parfor`](parallel-parfor.md) · [`parmap`](parallel-parmap.md)
