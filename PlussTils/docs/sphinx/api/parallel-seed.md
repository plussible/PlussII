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

Two runs with one base agree exactly; another base gives other numbers.

```cpp
#include <pluss/pluss.h>
#include <pluss/tils.h>
#include <iostream>

namespace tils = pluss::tils;

int main() {
  const auto walk = [](std::int64_t, std::uint64_t seed) {
    return pluss::series::randn({252}, pluss::ScalarType::Float64, seed).sum().item<double>();
  };
  const auto first = tils::parfor(5, walk, {.seed = 101});
  const auto again = tils::parfor(5, walk, {.seed = 101});
  const auto other = tils::parfor(5, walk, {.seed = 102});

  pluss::table::DataFrame({{"seed_101", first}, {"again", again}, {"seed_102", other}}).show(std::cout);
}
```

**Output**

```text
===============================================
     | seed_101      again         seed_102
-----------------------------------------------
0    | -30.6189764   -30.6189764   -10.64968958
1    | -4.121804325  -4.121804325  -2.572925091
2    |  19.30272044   19.30272044  -5.330773989
3    |  21.86463056   21.86463056   12.16547397
4    |  4.578906381   4.578906381  -19.84726679
-----------------------------------------------
[5 cs x 3 feat]
```

### Example 2: running one iteration again

Find the iteration that stands out, then rebuild its random numbers on their own with `derive_seed`.

```cpp
#include <pluss/pluss.h>
#include <pluss/tils.h>

namespace tils = pluss::tils;

int main() {
  const std::uint64_t base = 77;
  const auto worst_day = tils::parfor(500, [](std::int64_t, std::uint64_t seed) {
    return pluss::series::randn({250}, pluss::ScalarType::Float64, seed).min().item<double>();
  }, {.seed = base});

  const auto i = worst_day.argmin().item<std::int64_t>();
  const auto days = pluss::series::randn({250}, pluss::ScalarType::Float64, tils::derive_seed(base, i));

  tils::println("path {} had the worst day: {:.4f}", i, worst_day.min().item<double>());
  tils::println("rebuilt alone:            {:.4f}, on day {}", days.min().item<double>(), days.argmin().item<std::int64_t>());
}
```

**Output**

```text
path 22 had the worst day: -4.3179
rebuilt alone:            -4.3179, on day 210
```

### Example 3: data loops have seeds too

A loop over data hands each element the seed of its position.

```cpp
#include <pluss/pluss.h>
#include <pluss/tils.h>
#include <iostream>
#include <string_view>

namespace tils = pluss::tils;

int main() {
  const auto regions = pluss::make_note({"North", "South", "East", "West"});

  const auto demand = tils::parfor(regions, [](std::string_view, std::uint64_t seed) {
    return (pluss::series::rand({30}, pluss::ScalarType::Float64, seed) * 50.0).floor().sum().item<double>();
  }, {.seed = 12});

  pluss::table::DataFrame({{"region", regions}, {"units", demand}}).show(std::cout);
}
```

**Output**

```text
====================
     | region  units
--------------------
0    | North   806
1    | South   764
2    | East    767
3    | West    679
--------------------
[4 cs x 2 feat]
```

### Example 4: no seed option: the program-wide seed

Without `{.seed = ...}` the base is `pluss::tils::rng_seed()`.

```cpp
#include <pluss/tils/kit/parallel.h>
#include <iostream>

namespace tils = pluss::tils;

int main() {
  tils::parfor(3, [](std::int64_t i, std::uint64_t seed) {
    const bool same = seed == tils::derive_seed(tils::rng_seed(), static_cast<std::uint64_t>(i));
    std::cout << "iteration " << i << " uses the program seed: " << (same ? "yes" : "no") << '\n';
  });
}
```

**Output**

```text
iteration 0 uses the program seed: yes
iteration 1 uses the program seed: yes
iteration 2 uses the program seed: yes
```

## See also

[`parfor`](parallel-parfor.md) · [`parmap`](parallel-parmap.md)
