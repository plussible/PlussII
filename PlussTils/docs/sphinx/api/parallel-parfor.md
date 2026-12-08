# parfor

[Back to Parallel API Reference](parallel.md) · [Parallel guide](../manual/tils-parallel.md)

`parfor` is a loop whose iterations run on several cores at the same time. You write it as one call: say what to loop
over and what to do for each, and it hands back what the iterations returned. Use it when the iterations do not depend
on one another: the paths of a simulation, the strikes of an option chain, the groups of a table, the settings of a
sweep.

```cpp
#include <pluss/tils.h>                // or <pluss/tils/kit/parallel.h> on its own
```

## What you can write

| You write | The loop runs over | The body receives |
|---|---|---|
| `parfor(n, body)` | `0, ..., n - 1` | the index |
| `parfor(begin, end, body)` | `begin, ..., end - 1` | the index |
| `parfor(series, body)` | the first dimension of a `Series` | a number, or a `Series` per row |
| `parfor(note, body)` | the texts of a `Note` | each text |
| `parfor(vector, body)` | a vector or other sequence | each element, which it may change |
| `parfor({a, b, c}, body)` | a list written in place | each value |

Any of these takes a last argument: a number of workers (`parfor(n, body, 4)`) or the options
(`parfor(n, body, {.seed = 7})`). See [`workers`](parallel-workers.md), [`chunk`](parallel-chunk.md) and
[`seed`](parallel-seed.md). The option `ordered` is described under [Printing](#printing).

The body is anything callable: a lambda, a function, an object with `operator()`. It takes the index or element, and
may take a second parameter, a `std::uint64_t` seed that belongs to that iteration. The object you pass is the one that
runs, so whatever it stores is there when the loop returns.

## What comes back

| The body returns | `parfor` returns |
|---|---|
| nothing | nothing |
| a number | a `Series`, one element per iteration, in order |
| a `Series`, all of one shape | one `Series` with the results stacked along a new first dimension |
| `bool`, text, an object of your class | a `std::vector` of them, in order |

A total across iterations is therefore the loop's result, summed: `parfor(n, body).sum()`. Series of different shapes
cannot be stacked, and the error says which iteration differed.

## Printing

Print from the body as you would in any loop, with `std::cout`, `pluss::tils::println`, or by printing a `Series` or a
table. The text of an iteration comes out whole and in iteration order, even though the iterations run in another
order. The earliest iteration still running prints as it goes; later ones are shown as soon as those before them are
done.

- `std::cerr`, `printf` and files you open yourself are not reordered.
- The number settings of `std::cout` (`std::fixed`, `std::setprecision`) are shared by all iterations. Set them before
  the loop, or format each line with `pluss::tils::println`.
- `{.ordered = false}` turns the reordering off.

## How a loop runs

- **One pool of threads.** All parallel work shares [`threads()`](parallel-threads.md) threads, by default one per
  core. The thread that calls `parfor` takes iterations too.
- **Chunks.** A thread takes a few consecutive indices at a time and comes back for more, so a thread that drew quick
  iterations does more of them.
- **It waits.** When `parfor` returns, every iteration it started has finished.
- **Series inside the loop.** A `Series` operation called from an iteration runs on that iteration's thread, so the
  iterations do not compete for the cores.
- **Loops inside loops.** A `parfor` started inside parallel work runs its iterations one after another, where it is.

## The one rule: do not change the same thing from two iterations

Return the result, or let iteration `i` write place `i` only.

| Safe | Not safe |
|---|---|
| `return value;` and use what `parfor` hands back | `total += value;` on a plain variable |
| `out[i] = value;` with `out` sized before the loop | `out.push_back(value);` |
| reading data that no iteration changes | writing into one shared `Series` from many iterations |
| a `std::atomic` counter, or a change made under a `std::mutex` | |

## Errors

If an iteration throws, the iterations that have not started are skipped, and `parfor` raises a `pluss::Error` that
names the index and repeats the error's own message. Iterations already running finish. A negative `workers` or `chunk`
is refused. A range with `end <= begin` runs nothing.

## Practical Examples

### Example 1: an option chain, priced as the loop goes

Loop over the strikes themselves. Each iteration prints its line and returns its price, so the lines appear in strike order and the prices come back as a `Series`.

```cpp
#include <pluss/pluss.h>
#include <pluss/tils.h>
#include <cmath>

namespace tils = pluss::tils;

// A European call by simulation: every path is walked step by step.
double call_price(double spot, double strike, double r, double vol, double years,
                  std::int64_t paths = 10000, std::int64_t steps = 252) {
  const double dt = years / static_cast<double>(steps);
  const auto z = pluss::series::randn({paths, steps}, pluss::ScalarType::Float64, 2024);
  const auto log_path = (z * (vol * std::sqrt(dt)) + (r - 0.5 * vol * vol) * dt).cumsum(1);
  const auto payoff = (spot * log_path.select(1, -1).exp() - strike).relu();
  return std::exp(-r * years) * payoff.mean().item<double>();
}

int main() {
  const auto strikes = pluss::make_series({80.0, 90.0, 100.0, 110.0, 120.0});

  const auto prices = tils::parfor(strikes, [](double strike) {
    const double price = call_price(100.0, strike, 0.05, 0.2, 1.0);
    tils::println("strike {:>3.0f} -> {:.4f}", strike, price);
    return price;
  });

  tils::println("cheapest: {:.4f}", prices.min().item<double>());
  tils::println("dearest:  {:.4f}", prices.max().item<double>());
}
```

**Output**

```text
strike  80 -> 24.4690
strike  90 -> 16.5627
strike 100 -> 10.3254
strike 110 -> 5.9491
strike 120 -> 3.1831
cheapest: 3.1831
dearest:  24.4690
```

### Example 2: a total, straight from the loop

Iterations never add into a shared variable. Return each part and sum what comes back.

```cpp
#include <pluss/pluss.h>
#include <pluss/tils.h>

namespace tils = pluss::tils;

int main() {
  const std::int64_t batches = 8, paths = 250000;

  const auto inside = tils::parfor(batches, [&](std::int64_t i, std::uint64_t seed) {
    const auto x = pluss::series::rand({paths}, pluss::ScalarType::Float64, seed);
    const auto y = pluss::series::rand({paths}, pluss::ScalarType::Float64, seed + 1);
    const double hits = ((x * x + y * y) <= 1.0).to(pluss::ScalarType::Float64).sum().item<double>();
    tils::println("batch {}: {} points inside the quarter circle", i, static_cast<std::int64_t>(hits));
    return hits;
  }, {.seed = 11});

  tils::println("pi is about {:.5f}", 4.0 * inside.sum().item<double>() / static_cast<double>(batches * paths));
}
```

**Output**

```text
batch 0: 196442 points inside the quarter circle
batch 1: 196452 points inside the quarter circle
batch 2: 196284 points inside the quarter circle
batch 3: 196191 points inside the quarter circle
batch 4: 196081 points inside the quarter circle
batch 5: 196354 points inside the quarter circle
batch 6: 196596 points inside the quarter circle
batch 7: 196499 points inside the quarter circle
pi is about 3.14180
```

### Example 3: the rows of a Series

A body that takes a `Series` gets one row at a time. Here each row is the daily returns of one asset.

```cpp
#include <pluss/pluss.h>
#include <pluss/tils.h>
#include <cmath>
#include <iostream>

namespace tils = pluss::tils;

int main() {
  const auto names = pluss::make_note({"bonds", "stocks", "gold", "oil"});
  const auto scale = pluss::make_series({0.003, 0.012, 0.009, 0.021}).reshape({4, 1});
  const auto returns = pluss::series::randn({4, 750}, pluss::ScalarType::Float64, 5) * scale;

  const auto vols = tils::parfor(returns, [](const pluss::Series& row) {
    return row.std().item<double>() * std::sqrt(252.0);
  });

  const auto table = pluss::table::DataFrame({{"asset", names}, {"annual_vol", vols}});
  table.show(std::cout);
}
```

**Output**

```text
============================
     | asset   annual_vol
----------------------------
0    | bonds   0.04682476223
1    | stocks  0.188789757
2    | gold    0.1404346457
3    | oil     0.3347763396
----------------------------
[4 cs x 2 feat]
```

### Example 4: the groups of a table

Loop over the names in a `Note`. Each iteration picks out its own rows and returns one number.

```cpp
#include <pluss/pluss.h>
#include <pluss/tils.h>
#include <pluss/tils/kit/datastore.h>
#include <iostream>
#include <string_view>

namespace tils = pluss::tils;

int main() {
  const auto sales = pluss::loader::datastore("sales").frame();
  const auto city = sales.get("city")->as_note();
  const auto revenue = sales.get("revenue")->as_series();
  const auto cities = pluss::make_note({"Accra", "Tema", "Kumasi", "Takoradi"});

  const auto totals = tils::parfor(cities, [&](std::string_view name) {
    double total = 0.0;
    std::int64_t months = 0;
    for (std::int64_t row = 0; row < city.numel(); ++row) {
      if (city.at(row) != name) continue;
      total += revenue.select(0, row).item<double>();
      ++months;
    }
    tils::println("{}: {} months, {:.2f}", name, months, total);
    return total;
  });

  pluss::table::DataFrame({{"city", cities}, {"revenue", totals}}).show(std::cout);
}
```

**Output**

```text
Accra: 6 months, 186.96
Tema: 6 months, 144.76
Kumasi: 6 months, 219.96
Takoradi: 6 months, 116.16
========================
     | city      revenue
------------------------
0    | Accra     186.96
1    | Tema      144.76
2    | Kumasi    219.96
3    | Takoradi  116.16
------------------------
[4 cs x 2 feat]
```

### Example 5: a table from every iteration, printed in order

Printing a table inside the body works as it does anywhere. Each one comes out whole.

```cpp
#include <pluss/pluss.h>
#include <pluss/tils.h>
#include <iostream>

namespace tils = pluss::tils;

int main() {
  tils::parfor({"North", "South", "East"}, [](const char* region, std::uint64_t seed) {
    const auto units = (pluss::series::rand({3}, pluss::ScalarType::Float64, seed) * 90.0 + 10.0).floor();
    tils::println("{}", region);
    pluss::table::DataFrame({{"units", units}, {"revenue", units * 2.5}}).show(std::cout);
  }, {.seed = 4});
}
```

**Output**

```text
North
=====================
     | units  revenue
---------------------
0    | 50     125
1    | 26     65
2    | 96     240
---------------------
[3 cs x 2 feat]
South
=====================
     | units  revenue
---------------------
0    | 21     52.5
1    | 19     47.5
2    | 82     205
---------------------
[3 cs x 2 feat]
East
=====================
     | units  revenue
---------------------
0    | 38     95
1    | 28     70
2    | 19     47.5
---------------------
[3 cs x 2 feat]
```

### Example 6: a Series from every iteration

When each iteration returns a `Series` of the same length, the loop returns them stacked: here one row per drift, one column per month.

```cpp
#include <pluss/pluss.h>
#include <pluss/tils.h>
#include <iostream>

namespace tils = pluss::tils;

int main() {
  const auto drifts = pluss::make_series({0.00, 0.05, 0.10});

  const auto paths = tils::parfor(drifts, [](double drift) {
    const auto months = pluss::series::arange(1, 7, 1, pluss::ScalarType::Float64);
    return 100.0 * (months * (drift / 12.0)).exp();
  });

  tils::println("shape: {} drifts by {} months", paths.size(0), paths.size(1));
  std::cout << paths << '\n';
  std::cout << "last month:\n" << paths.select(1, -1) << '\n';
}
```

**Output**

```text
shape: 3 drifts by 6 months
pluss::Series(shape=[3,6], strides=[6,1], dtype=float64, platform=cpu, numel=18, contiguous=true)
data=[[100, 100, ... , 100],
  [100.41754, 100.83682, ... , 102.53151],
  [100.83682, 101.68063, ... , 105.12711]]
last month:
pluss::Series(shape=[3], strides=[6], dtype=float64, platform=cpu, numel=3, contiguous=false)
data=[100, 102.53151, 105.12711]
```

### Example 7: an object as the body

The object you pass is the one that runs. This one keeps a running record under a lock, and `main()` reads it after the loop.

```cpp
#include <pluss/pluss.h>
#include <pluss/tils.h>
#include <mutex>

namespace tils = pluss::tils;

// Remembers the largest drawdown seen over many simulated price paths.
class Worst {
 public:
  void operator()(std::int64_t i, std::uint64_t seed) {
    const auto steps = pluss::series::randn({250}, pluss::ScalarType::Float64, seed) * 0.01;
    const auto price = steps.cumsum(0).exp();
    const auto drawdown = (price / price.cummax(0) - 1.0).min().item<double>();
    std::lock_guard<std::mutex> lock(mutex_);
    if (drawdown < drawdown_) {
      drawdown_ = drawdown;
      path_ = i;
    }
  }
  void report() const { tils::println("worst drawdown {:.2f}% on path {}", 100.0 * drawdown_, path_); }

 private:
  std::mutex mutex_;
  double drawdown_ = 0.0;
  std::int64_t path_ = -1;
};

int main() {
  Worst worst;
  tils::parfor(2000, worst, {.seed = 3});
  worst.report();
}
```

**Output**

```text
worst drawdown -40.85% on path 271
```

### Example 8: a method of a class

A lambda connects a loop to a method. The object holds what the iterations share and only reads it.

```cpp
#include <pluss/pluss.h>
#include <pluss/tils.h>
#include <utility>

namespace tils = pluss::tils;

// A bootstrap of the mean of a sample.
class Bootstrap {
 public:
  explicit Bootstrap(pluss::Series sample) : sample_(std::move(sample)) {}

  double resample_mean(std::uint64_t seed) const {
    const auto n = sample_.numel();
    const auto uniform = pluss::series::rand({n}, pluss::ScalarType::Float64, seed);
    return sample_.take((uniform * static_cast<double>(n)).to(pluss::ScalarType::Int64)).mean().item<double>();
  }

  pluss::Series run(std::int64_t times) const {
    return tils::parfor(times, [this](std::int64_t, std::uint64_t seed) { return resample_mean(seed); }, {.seed = 5});
  }

 private:
  pluss::Series sample_;
};

int main() {
  const Bootstrap bootstrap(pluss::make_series({12.1, 9.8, 11.4, 10.2, 13.0, 8.9, 10.7, 11.9}));
  const auto means = bootstrap.run(2000);

  tils::println("resamples:      {}", means.numel());
  tils::println("mean of means:  {:.4f}", means.mean().item<double>());
  tils::println("standard error: {:.4f}", means.std().item<double>());
}
```

**Output**

```text
resamples:      2000
mean of means:  11.0016
standard error: 0.4408
```

### Example 9: a grid, with a range

Number the cells of a grid and work out the row and column from the index. `parfor(begin, end, body)` hands the body the values as they are.

```cpp
#include <pluss/pluss.h>
#include <pluss/tils.h>
#include <cmath>
#include <iostream>

namespace tils = pluss::tils;

int main() {
  const auto rates = pluss::make_series({0.02, 0.05, 0.08});
  const auto years = pluss::make_series({5.0, 10.0, 20.0, 30.0});
  const std::int64_t cols = years.numel();

  const auto flat = tils::parfor(0, rates.numel() * cols, [&](std::int64_t cell) {
    const double r = rates.select(0, cell / cols).item<double>();
    const double n = years.select(0, cell % cols).item<double>();
    return 1000.0 * r / (1.0 - std::pow(1.0 + r, -n));   // yearly payment on a loan of 1000
  });

  std::cout << flat.reshape({rates.numel(), cols}) << '\n';
}
```

**Output**

```text
pluss::Series(shape=[3,4], strides=[4,1], dtype=float64, platform=cpu, numel=12, contiguous=true)
data=[[212.15839, 111.32653, 61.156718, 44.649922],
  [230.9748, 129.50457, 80.242587, 65.051435],
  [250.45645, 149.02949, 101.85221, 88.827433]]
```

### Example 10: changing the elements of a vector

A body that takes its element by reference changes it in place. Each iteration touches only its own.

```cpp
#include <pluss/pluss.h>
#include <pluss/tils.h>
#include <iostream>
#include <vector>

namespace tils = pluss::tils;

int main() {
  std::vector<pluss::Series> features = {pluss::make_series({160.0, 172.0, 181.0}),
                                         pluss::make_series({55.0, 70.0, 91.0}),
                                         pluss::make_series({23.0, 41.0, 35.0})};

  tils::parfor(features, [](pluss::Series& column) {
    column = (column - column.mean()) / column.std();
  });

  for (const auto& column : features) std::cout << column << '\n';
}
```

**Output**

```text
pluss::Series(shape=[3], strides=[1], dtype=float64, platform=cpu, numel=3, contiguous=true)
data=[-1.0440738, 0.0949158, 0.949158]
pluss::Series(shape=[3], strides=[1], dtype=float64, platform=cpu, numel=3, contiguous=true)
data=[-0.94010215, -0.11060025, 1.0507024]
pluss::Series(shape=[3], strides=[1], dtype=float64, platform=cpu, numel=3, contiguous=true)
data=[-1.0910895, 0.87287156, 0.21821789]
```

### Example 11: when an iteration fails

The error names the iteration. Nothing is returned from a failed loop.

```cpp
#include <pluss/pluss.h>
#include <pluss/tils.h>
#include <cmath>
#include <iostream>
#include <string>

namespace tils = pluss::tils;

int main() {
  const auto prices = pluss::make_series({101.5, 99.0, -4.0, 102.2});

  try {
    const auto logs = tils::parfor(prices, [](double price) {
      PLUSS_CHECK(price > 0.0, "a price must be positive, got " + std::to_string(price));
      return std::log(price);
    });
    std::cout << logs << '\n';
  } catch (const pluss::Error& e) {
    tils::println("{}", e.message());
  }
}
```

**Output**

```text
parfor: iteration 2 failed: a price must be positive, got -4.000000
```

### Example 12: a plain function and a plain total

Nothing about `parfor` needs a `Series` going in. A function that takes the index can be passed by name; its integer results come back as a `Series` all the same.

```cpp
#include <pluss/pluss.h>
#include <pluss/tils.h>

namespace tils = pluss::tils;

// How many steps the "halve or triple plus one" rule takes to bring i + 1 down to 1.
std::int64_t steps_to_one(std::int64_t i) {
  std::int64_t x = i + 1, steps = 0;
  while (x != 1) {
    x = x % 2 == 0 ? x / 2 : 3 * x + 1;
    ++steps;
  }
  return steps;
}

int main() {
  const auto steps = tils::parfor(100000, steps_to_one);
  const auto longest = steps.argmax().item<std::int64_t>();
  tils::println("starting at {} takes {} steps", longest + 1, steps.max().item<std::int64_t>());
}
```

**Output**

```text
starting at 77031 takes 350 steps
```

### Example 13: ordinary C++ objects

Your own types work too: the results come back as a `std::vector` of them.

```cpp
#include <pluss/tils/kit/parallel.h>
#include <iostream>
#include <string>
#include <vector>

namespace tils = pluss::tils;

struct Check {
  std::string word;
  bool palindrome;
};

int main() {
  const std::vector<std::string> words = {"level", "pluss", "rotor", "noon"};

  const auto checks = tils::parfor(words, [](const std::string& w) {
    return Check{w, w == std::string(w.rbegin(), w.rend())};
  });

  for (const auto& c : checks) std::cout << c.word << (c.palindrome ? " is" : " is not") << " a palindrome\n";
}
```

**Output**

```text
level is a palindrome
pluss is not a palindrome
rotor is a palindrome
noon is a palindrome
```

### Example 14: a shared counter

When the iterations really must share something, protect it. A `std::atomic` is enough for a count.

```cpp
#include <pluss/tils/kit/parallel.h>
#include <atomic>
#include <iostream>

namespace tils = pluss::tils;

int main() {
  std::atomic<int> primes{0};

  tils::parfor(2, 20000, [&](std::int64_t n) {
    for (std::int64_t d = 2; d * d <= n; ++d)
      if (n % d == 0) return;
    ++primes;
  });

  std::cout << "primes below 20000: " << primes.load() << '\n';
}
```

**Output**

```text
primes below 20000: 2262
```

## See also

[`parmap`](parallel-parmap.md) · [`seed`](parallel-seed.md) · [`spawn`](parallel-spawn.md)
