# parfor

[Back to Parallel API Reference](parallel.md) · [Parallel guide](../manual/tils-parallel.md)

`parfor` is a `for` loop whose iterations run on several cores at the same time. Write it when the iterations do not
depend on one another: the paths of a simulation, the rows of a parameter grid, the files of a folder, the models of a
sweep. The loop returns when every iteration has run.

```cpp
#include <pluss/tils/kit/parallel.h>   // or <pluss/tils.h>, which includes it
```

## Signatures

```cpp
template<class Body> void parfor(std::int64_t n, Body body, const ParforOptions& options = {});
template<class Body> void parfor(std::int64_t begin, std::int64_t end, Body body, const ParforOptions& options = {});
```

| Parameter | Meaning |
|---|---|
| `n` | the loop runs the indices `0, 1, ..., n - 1` |
| `begin`, `end` | the loop runs `begin, ..., end - 1`, and the body receives these values unchanged |
| `body` | anything callable as `body(index)` or `body(index, seed)`: a lambda, a function, an object with `operator()` |
| `options` | [`workers`](parallel-workers.md), [`chunk`](parallel-chunk.md) and [`seed`](parallel-seed.md) |

The index is a `std::int64_t` and the seed a `std::uint64_t`. The body returns nothing: it writes its result
somewhere, or you use [`parmap`](parallel-parmap.md), which collects what each iteration returns.

## How a loop runs

- **One pool of threads.** All parallel work shares [`threads()`](parallel-threads.md) threads, by default one per
  core. The thread that calls `parfor` takes iterations too.
- **Chunks.** A thread takes a few consecutive indices at a time and comes back for more, so a thread that drew quick
  iterations does more of them.
- **No order.** Iterations run in no particular order. Index 7 may finish before index 0. Anything that must be in
  order is done after the loop, from what the iterations wrote.
- **It waits.** When `parfor` returns, every iteration it started has finished. A local variable the body writes to is
  safe to read on the next line.
- **Series inside the loop.** A `Series` operation called from an iteration runs on that iteration's thread, so the
  iterations do not compete for the cores.
- **Loops inside loops.** A `parfor` started inside parallel work runs its iterations one after another, where it is.

## The one rule: each iteration writes its own place

Two iterations that change the same variable at the same time corrupt it. The usual pattern needs no locking: make
the container before the loop, and let iteration `i` write element `i` only.

| Safe | Not safe |
|---|---|
| `out[i] = f(i);` with `out` sized before the loop | `out.push_back(f(i));` |
| reading data that no iteration changes | `total += f(i);` on a plain variable |
| a `std::atomic` counter, or a change made under a `std::mutex` | printing from the body without a lock |

## Errors

If an iteration throws, the iterations that have not started are skipped, and `parfor` raises a `pluss::Error` that
names the index and repeats the error's own message. Iterations already running finish, so treat the results of a
failed loop as incomplete. A negative `workers` or `chunk` is refused. A range with `end <= begin` runs nothing.

## Practical Examples

### Example 1: a lambda, with every iteration's result

Each iteration writes one element. After the loop the elements are in index order, whatever order they were computed
in.

```cpp
#include <pluss/tils/kit/parallel.h>
#include <iostream>
#include <vector>

namespace tils = pluss::tils;

int main() {
  std::vector<std::int64_t> squares(8);

  tils::parfor(8, [&](std::int64_t i) {
    squares[i] = i * i;                     // iteration i writes element i, and nothing else
  });

  for (std::size_t i = 0; i < squares.size(); ++i)
    std::cout << "iteration " << i << " -> " << squares[i] << '\n';
}
```

**Output**

```text
iteration 0 -> 0
iteration 1 -> 1
iteration 2 -> 4
iteration 3 -> 9
iteration 4 -> 16
iteration 5 -> 25
iteration 6 -> 36
iteration 7 -> 49
```

### Example 2: a function of your own

The work lives in an ordinary function that knows nothing about threads. The lambda is only the glue that gives each
iteration its input and its place. Here the work of each iteration is very uneven, and the loop shares it out on its
own.

```cpp
#include <pluss/tils/kit/parallel.h>
#include <iostream>
#include <vector>

namespace tils = pluss::tils;

// How many steps the 3n + 1 rule takes to reach 1, starting from n.
int collatz_steps(std::int64_t n) {
  int steps = 0;
  while (n != 1) {
    n = (n % 2 == 0) ? n / 2 : 3 * n + 1;
    ++steps;
  }
  return steps;
}

int main() {
  const std::vector<std::int64_t> starts = {7, 27, 97, 871, 6171, 77031};
  std::vector<int> steps(starts.size());

  tils::parfor(static_cast<std::int64_t>(starts.size()), [&](std::int64_t i) {
    steps[i] = collatz_steps(starts[i]);
  });

  for (std::size_t i = 0; i < starts.size(); ++i)
    std::cout << "iteration " << i << ": start " << starts[i] << " -> " << steps[i] << " steps\n";
}
```

**Output**

```text
iteration 0: start 7 -> 16 steps
iteration 1: start 27 -> 111 steps
iteration 2: start 97 -> 118 steps
iteration 3: start 871 -> 178 steps
iteration 4: start 6171 -> 261 steps
iteration 5: start 77031 -> 350 steps
```

### Example 3: passing a function itself

A function whose parameters are the index, or the index and the seed, can be handed to `parfor` by name. With nothing
to capture, it writes to storage it can reach on its own.

```cpp
#include <pluss/tils/kit/parallel.h>
#include <array>
#include <iostream>

namespace tils = pluss::tils;

std::array<double, 6> kelvin{};

void to_kelvin(std::int64_t i) {
  const double celsius = -40.0 + 20.0 * static_cast<double>(i);
  kelvin[i] = celsius + 273.15;
}

int main() {
  tils::parfor(6, to_kelvin);

  for (std::size_t i = 0; i < kelvin.size(); ++i)
    std::cout << "iteration " << i << " -> " << kelvin[i] << " K\n";
}
```

**Output**

```text
iteration 0 -> 233.15 K
iteration 1 -> 253.15 K
iteration 2 -> 273.15 K
iteration 3 -> 293.15 K
iteration 4 -> 313.15 K
iteration 5 -> 333.15 K
```

### Example 4: an object with operator()

A class can be the body. `parfor` takes the body by value, so pass `std::ref(object)` when the object itself should
receive the results.

```cpp
#include <pluss/tils/kit/parallel.h>
#include <functional>
#include <iostream>
#include <vector>

namespace tils = pluss::tils;

class CompoundInterest {
 public:
  CompoundInterest(double principal, double rate, int terms)
      : principal_(principal), rate_(rate), values_(terms) {}

  // One iteration: the value after i + 1 years.
  void operator()(std::int64_t i) {
    double value = principal_;
    for (std::int64_t year = 0; year <= i; ++year) value *= 1.0 + rate_;
    values_[i] = value;
  }

  const std::vector<double>& values() const { return values_; }

 private:
  double principal_;
  double rate_;
  std::vector<double> values_;
};

int main() {
  CompoundInterest account(1000.0, 0.05, 5);

  tils::parfor(5, std::ref(account));

  for (std::size_t i = 0; i < account.values().size(); ++i)
    std::cout << "iteration " << i << ": year " << i + 1 << " -> " << account.values()[i] << '\n';
}
```

**Output**

```text
iteration 0: year 1 -> 1050
iteration 1: year 2 -> 1102.5
iteration 2: year 3 -> 1157.62
iteration 3: year 4 -> 1215.51
iteration 4: year 5 -> 1276.28
```

### Example 5: calling a method of a class

Many objects, or many calls on one object. A `const` method that only reads the object's members is safe to call from
every iteration at once.

```cpp
#include <pluss/tils/kit/parallel.h>
#include <iomanip>
#include <iostream>
#include <string>
#include <utility>
#include <vector>

namespace tils = pluss::tils;

class Loan {
 public:
  Loan(std::string name, double principal, double yearly_rate, int months)
      : name_(std::move(name)), principal_(principal), rate_(yearly_rate / 12.0), months_(months) {}

  // Reads the members and changes nothing, so any number of threads may call it.
  double monthly_payment() const {
    double discount = 1.0;
    for (int m = 0; m < months_; ++m) discount /= 1.0 + rate_;
    return principal_ * rate_ / (1.0 - discount);
  }

  const std::string& name() const { return name_; }

 private:
  std::string name_;
  double principal_;
  double rate_;
  int months_;
};

int main() {
  const std::vector<Loan> loans = {
      {"car", 18000, 0.07, 60}, {"home", 250000, 0.055, 360}, {"study", 30000, 0.045, 120}, {"phone", 900, 0.12, 12}};
  std::vector<double> payments(loans.size());

  tils::parfor(static_cast<std::int64_t>(loans.size()), [&](std::int64_t i) {
    payments[i] = loans[i].monthly_payment();
  });

  std::cout << std::fixed << std::setprecision(2);
  for (std::size_t i = 0; i < loans.size(); ++i)
    std::cout << "iteration " << i << ": " << loans[i].name() << " pays " << payments[i] << " a month\n";
}
```

**Output**

```text
iteration 0: car pays 356.42 a month
iteration 1: home pays 1419.47 a month
iteration 2: study pays 310.92 a month
iteration 3: phone pays 79.96 a month
```

### Example 6: a class that runs its own loop

The loop can live inside a method. The body captures `this`, and each iteration writes one element of a member that
was sized before the loop.

```cpp
#include <pluss/pluss.h>
#include <pluss/tils.h>
#include <iomanip>
#include <iostream>
#include <vector>

namespace tils = pluss::tils;

class RandomWalks {
 public:
  RandomWalks(std::int64_t walks, std::int64_t steps) : steps_(steps), endpoints_(walks) {}

  void run(std::uint64_t base_seed) {
    tils::parfor(static_cast<std::int64_t>(endpoints_.size()), [this](std::int64_t i, std::uint64_t seed) {
      const auto moves = pluss::series::randn({steps_}, pluss::ScalarType::Float64, seed);
      endpoints_[i] = moves.sum().item<double>();
    }, {.seed = base_seed});
  }

  const std::vector<double>& endpoints() const { return endpoints_; }

 private:
  std::int64_t steps_;
  std::vector<double> endpoints_;
};

int main() {
  RandomWalks walks(6, 1000);
  walks.run(11);

  std::cout << std::fixed << std::setprecision(3);
  for (std::size_t i = 0; i < walks.endpoints().size(); ++i)
    std::cout << "walk " << i << " ends at " << walks.endpoints()[i] << '\n';
}
```

**Output**

```text
walk 0 ends at 32.185
walk 1 ends at -37.940
walk 2 ends at -31.393
walk 3 ends at 65.086
walk 4 ends at -22.110
walk 5 ends at 23.460
```

### Example 7: Monte Carlo pricing, iteration by iteration

A European call option is worth the discounted average of its payoff over many possible final prices. Under the
Black-Scholes model each final price is drawn independently of the others:

```{math}
S_T = S_0 \exp\!\left(\left(r - \tfrac{1}{2}\sigma^2\right)T + \sigma\sqrt{T}\,Z\right), \qquad
C \approx e^{-rT}\,\frac{1}{N}\sum_{k=1}^{N}\max(S_T^{(k)} - K,\ 0)
```

The iterations of the loop are batches of paths. A batch is a `Series` computation, which is both quicker and clearer
than one path per iteration, and each batch keeps its own estimate so you can watch the average settle.

```cpp
#include <pluss/pluss.h>
#include <pluss/tils.h>
#include <cmath>
#include <iomanip>
#include <iostream>
#include <vector>

namespace tils = pluss::tils;

struct Option {
  double spot = 100.0, strike = 105.0, rate = 0.03, vol = 0.2, years = 1.0;
};

// The average discounted payoff of one batch of paths.
double price_batch(const Option& o, std::int64_t paths, std::uint64_t seed) {
  const auto z = pluss::series::randn({paths}, pluss::ScalarType::Float64, seed);
  const auto terminal = o.spot * (z * (o.vol * std::sqrt(o.years)) + (o.rate - 0.5 * o.vol * o.vol) * o.years).exp();
  const auto payoff = (terminal - o.strike).clamp_min(0.0);
  return std::exp(-o.rate * o.years) * payoff.mean().item<double>();
}

// The closed-form price, to compare against.
double black_scholes_call(const Option& o) {
  const auto cdf = [](double x) { return 0.5 * std::erfc(-x / std::sqrt(2.0)); };
  const double d1 = (std::log(o.spot / o.strike) + (o.rate + 0.5 * o.vol * o.vol) * o.years) /
                    (o.vol * std::sqrt(o.years));
  const double d2 = d1 - o.vol * std::sqrt(o.years);
  return o.spot * cdf(d1) - o.strike * std::exp(-o.rate * o.years) * cdf(d2);
}

int main() {
  const Option option;
  const std::int64_t batches = 10, paths = 100000;
  std::vector<double> estimates(batches);

  tils::parfor(batches, [&](std::int64_t i, std::uint64_t seed) {
    estimates[i] = price_batch(option, paths, seed);
  }, {.seed = 2026});

  std::cout << std::fixed << std::setprecision(4);
  std::cout << "batch   estimate   average so far\n";
  double sum = 0.0;
  for (std::int64_t i = 0; i < batches; ++i) {
    sum += estimates[i];
    std::cout << std::setw(5) << i << std::setw(11) << estimates[i] << std::setw(17) << sum / double(i + 1) << '\n';
  }
  std::cout << "paths:        " << batches * paths << '\n';
  std::cout << "Monte Carlo:  " << sum / double(batches) << '\n';
  std::cout << "closed form:  " << black_scholes_call(option) << '\n';
}
```

**Output**

```text
batch   estimate   average so far
    0     7.2126           7.2126
    1     7.1243           7.1684
    2     7.0975           7.1448
    3     7.1720           7.1516
    4     7.1945           7.1602
    5     7.0901           7.1485
    6     7.1548           7.1494
    7     7.1085           7.1443
    8     7.1015           7.1395
    9     7.1203           7.1376
paths:        1000000
Monte Carlo:  7.1376
closed form:  7.1281
```

Run it again, or on a machine with another number of cores, and every batch gives the same estimate: its random numbers
come from its own seed, not from whichever thread happened to run it.

### Example 8: a range that does not start at zero

With two bounds the body receives the indices themselves, so positions you already have stay meaningful. Elements
outside the range are untouched.

```cpp
#include <pluss/tils/kit/parallel.h>
#include <iostream>
#include <vector>

namespace tils = pluss::tils;

int main() {
  std::vector<std::int64_t> factorial(13, -1);
  factorial[0] = factorial[1] = 1;

  tils::parfor(5, 10, [&](std::int64_t i) {
    std::int64_t value = 1;
    for (std::int64_t k = 2; k <= i; ++k) value *= k;
    factorial[i] = value;
  });

  for (std::size_t i = 0; i < factorial.size(); ++i)
    std::cout << "element " << i << " -> " << factorial[i] << '\n';
}
```

**Output**

```text
element 0 -> 1
element 1 -> 1
element 2 -> -1
element 3 -> -1
element 4 -> -1
element 5 -> 120
element 6 -> 720
element 7 -> 5040
element 8 -> 40320
element 9 -> 362880
element 10 -> -1
element 11 -> -1
element 12 -> -1
```

### Example 9: combining results after the loop

A total, a minimum or a count is made after the loop from what the iterations wrote. This is simple, exact and the
same on every run.

```cpp
#include <pluss/tils/kit/parallel.h>
#include <algorithm>
#include <iostream>
#include <numeric>
#include <vector>

namespace tils = pluss::tils;

bool is_prime(std::int64_t n) {
  if (n < 2) return false;
  for (std::int64_t d = 2; d * d <= n; ++d)
    if (n % d == 0) return false;
  return true;
}

int main() {
  const std::int64_t blocks = 8, width = 25000;
  std::vector<std::int64_t> found(blocks);

  tils::parfor(blocks, [&](std::int64_t b) {
    std::int64_t count = 0;                       // local to the iteration, so no sharing while counting
    for (std::int64_t n = b * width; n < (b + 1) * width; ++n) count += is_prime(n);
    found[b] = count;
  });

  for (std::int64_t b = 0; b < blocks; ++b)
    std::cout << "block " << b << " [" << b * width << ", " << (b + 1) * width << "): " << found[b] << " primes\n";
  std::cout << "total: " << std::accumulate(found.begin(), found.end(), std::int64_t{0}) << '\n';
  std::cout << "fewest in a block: " << *std::min_element(found.begin(), found.end()) << '\n';
}
```

**Output**

```text
block 0 [0, 25000): 2762 primes
block 1 [25000, 50000): 2371 primes
block 2 [50000, 75000): 2260 primes
block 3 [75000, 100000): 2199 primes
block 4 [100000, 125000): 2142 primes
block 5 [125000, 150000): 2114 primes
block 6 [150000, 175000): 2068 primes
block 7 [175000, 200000): 2068 primes
total: 17984
fewest in a block: 2068
```

### Example 10: shared state, protected

When the iterations really must share something, protect it. A `std::atomic` is enough for a counter; use a
`std::mutex` when several things change together.

```cpp
#include <pluss/tils/kit/parallel.h>
#include <atomic>
#include <iostream>
#include <mutex>

namespace tils = pluss::tils;

int main() {
  std::atomic<std::int64_t> even{0};
  std::mutex best_mutex;
  std::int64_t best_index = -1, best_value = -1;

  tils::parfor(10000, [&](std::int64_t i) {
    const std::int64_t value = (i * 7919) % 10007;
    if (value % 2 == 0) ++even;

    std::lock_guard<std::mutex> lock(best_mutex);   // the pair changes together
    if (value > best_value || (value == best_value && i < best_index)) {
      best_value = value;
      best_index = i;
    }
  });

  std::cout << "even values: " << even.load() << '\n';
  std::cout << "largest value " << best_value << " at iteration " << best_index << '\n';
}
```

**Output**

```text
even values: 5000
largest value 10006 at iteration 1040
```

### Example 11: watching the order iterations run in

Printing from the body shows the real order, which changes from run to run. The lock keeps each line whole. Four
threads and a chunk of one make the sharing easy to see.

```cpp
#include <pluss/tils/kit/parallel.h>
#include <chrono>
#include <iostream>
#include <mutex>
#include <thread>

namespace tils = pluss::tils;

int main() {
  tils::threads(4);
  std::mutex out;

  tils::parfor(8, [&](std::int64_t i) {
    std::this_thread::sleep_for(std::chrono::milliseconds(20 * (8 - i)));   // stands in for uneven work
    std::lock_guard<std::mutex> lock(out);
    std::cout << "finished iteration " << i << '\n';
  }, {.chunk = 1});

  std::cout << "the loop has returned: all 8 are done\n";
}
```

**Output from one run**

```text
finished iteration 3
finished iteration 2
finished iteration 1
finished iteration 0
finished iteration 7
finished iteration 6
finished iteration 4
finished iteration 5
the loop has returned: all 8 are done
```

### Example 12: when an iteration fails

The error comes out of `parfor` with the index that raised it.

```cpp
#include <pluss/tils/kit/parallel.h>
#include <cmath>
#include <iostream>
#include <vector>

namespace tils = pluss::tils;

int main() {
  const std::vector<double> inputs = {4.0, 9.0, -1.0, 16.0};
  std::vector<double> roots(inputs.size());

  try {
    tils::parfor(static_cast<std::int64_t>(inputs.size()), [&](std::int64_t i) {
      PLUSS_CHECK(inputs[i] >= 0.0, "no real square root of " + std::to_string(inputs[i]));
      roots[i] = std::sqrt(inputs[i]);
    });
  } catch (const pluss::Error& e) {
    std::cout << e.message() << '\n';
  }
}
```

**Output**

```text
parfor: iteration 2 failed: no real square root of -1.000000
```

### Example 13: keeping every outcome

To let the loop finish even when some iterations fail, catch inside the body and record what happened to each one.

```cpp
#include <pluss/tils/kit/parallel.h>
#include <cmath>
#include <iostream>
#include <string>
#include <vector>

namespace tils = pluss::tils;

double checked_log(double x) {
  PLUSS_CHECK(x > 0.0, "log needs a positive number");
  return std::log(x);
}

int main() {
  const std::vector<double> inputs = {1.0, 0.0, 10.0, -5.0, 100.0};
  std::vector<std::string> outcome(inputs.size());

  tils::parfor(static_cast<std::int64_t>(inputs.size()), [&](std::int64_t i) {
    try {
      outcome[i] = "ok, " + std::to_string(checked_log(inputs[i]));
    } catch (const pluss::Error& e) {
      outcome[i] = "failed: " + e.message();
    }
  });

  for (std::size_t i = 0; i < inputs.size(); ++i)
    std::cout << "iteration " << i << " (" << inputs[i] << "): " << outcome[i] << '\n';
}
```

**Output**

```text
iteration 0 (1): ok, 0.000000
iteration 1 (0): failed: log needs a positive number
iteration 2 (10): ok, 2.302585
iteration 3 (-5): failed: log needs a positive number
iteration 4 (100): ok, 4.605170
```

### Example 14: a grid

For two indices, loop over the cells of the grid with one `parfor` and work the row and column out from the index. All
the cells are then shared among the threads.

```cpp
#include <pluss/tils/kit/parallel.h>
#include <iomanip>
#include <iostream>
#include <vector>

namespace tils = pluss::tils;

int main() {
  const std::vector<double> rates = {0.02, 0.05, 0.08};
  const std::vector<int> years = {5, 10, 20, 30};
  const auto columns = static_cast<std::int64_t>(years.size());
  std::vector<double> grid(rates.size() * years.size());

  tils::parfor(static_cast<std::int64_t>(grid.size()), [&](std::int64_t cell) {
    const auto row = cell / columns, column = cell % columns;
    double value = 1.0;
    for (int y = 0; y < years[column]; ++y) value *= 1.0 + rates[row];
    grid[cell] = value;
  });

  std::cout << std::fixed << std::setprecision(2) << "rate ";
  for (int y : years) std::cout << std::setw(7) << y << 'y';
  std::cout << '\n';
  for (std::size_t r = 0; r < rates.size(); ++r) {
    std::cout << std::setw(4) << rates[r] << ' ';
    for (std::int64_t c = 0; c < columns; ++c) std::cout << std::setw(8) << grid[r * columns + c];
    std::cout << '\n';
  }
}
```

**Output**

```text
rate       5y     10y     20y     30y
0.02     1.10    1.22    1.49    1.81
0.05     1.28    1.63    2.65    4.32
0.08     1.47    2.16    4.66   10.06
```

## When not to use it

- **One vectorized operation.** `x.exp()` or `a.matmul(b)` already uses the cores. Wrapping it adds scheduling and
  nothing else.
- **Tiny iterations.** Handing work to another thread has a cost. A loop whose iterations each add two numbers is
  better as a plain loop, or as one `Series` operation.
- **Iterations that depend on each other.** A running total, a recursion where step `i` needs step `i - 1`, or a
  time-stepping scheme must run in order.

## See also

[`parmap`](parallel-parmap.md) · [`spawn`](parallel-spawn.md) · [`workers`](parallel-workers.md) ·
[`chunk`](parallel-chunk.md) · [`seed`](parallel-seed.md) · [`threads`](parallel-threads.md)
