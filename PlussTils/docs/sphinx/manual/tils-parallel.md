# Parallel work: parfor, parmap and tasks

```{raw} html
<meta name="pluss-doc-kind" content="guide">
```

[Back to PlussTils](../index.md) · [PlussTils Core Manual](core.md) · [Parallel API Reference](../api/parallel.md)

A simulation of a million price paths, a model fitted for each of forty settings, a statistic computed on two thousand
resamples: in each, one piece of work does not need the result of another, yet an ordinary `for` loop does them one at
a time and leaves most of the processor idle. This guide shows how to hand such work to all the cores, and how to get
the same answers every time you do.

```cpp
#include <pluss/tils/kit/parallel.h>   // or <pluss/tils.h>, which includes it
```

## The four tools

| Tool | Use it when | You get |
|---|---|---|
| [`parfor`](../api/parallel-parfor.md) | the same work runs over many indices or many pieces of data | whatever the body returns, in order |
| [`parmap`](../api/parallel-parmap.md) | the same, where a result is required | all the values, in order |
| [`spawn`](../api/parallel-spawn.md) | a few different jobs should overlap, or the caller has other things to do | a [`Future`](../api/parallel-future.md) for each job |
| [`wait`](../api/parallel-wait.md) and [`next`](../api/parallel-next.md) | spawned jobs must all finish, or should be handled as they finish | a meeting point, or one finished job at a time |

Series operations already spread their own work over the cores, so `x.exp().sum()` needs none of this. These tools are
for the **outer** level: many independent computations, each of which may itself use `Series`.

## From a loop to a parallel loop

Take the pricing of a European call by simulation. Each path draws one random number, turns it into a final price and
keeps the payoff. Path 1 does not depend on path 2, which does not depend on path 3.

### Step 1: the plain loop

Written as a loop, the work is cut into batches, each with a seed of its own taken from its position.

```cpp
#include <pluss/pluss.h>
#include <pluss/tils.h>
#include <cmath>
#include <iomanip>
#include <iostream>
#include <vector>

namespace tils = pluss::tils;

// The average discounted payoff of one batch: spot 100, strike 105, rate 3%, volatility 20%, one year.
double price_batch(std::int64_t paths, std::uint64_t seed) {
  const auto z = pluss::series::randn({paths}, pluss::ScalarType::Float64, seed);
  const auto terminal = 100.0 * (z * 0.2 + (0.03 - 0.5 * 0.04)).exp();
  return std::exp(-0.03) * (terminal - 105.0).clamp_min(0.0).mean().item<double>();
}

int main() {
  const std::int64_t batches = 8;
  std::vector<double> estimates(batches);

  for (std::int64_t i = 0; i < batches; ++i) {                       // one batch after another
    estimates[i] = price_batch(250000, tils::derive_seed(2026, i));
  }

  std::cout << std::fixed << std::setprecision(5);
  for (std::int64_t i = 0; i < batches; ++i) std::cout << "batch " << i << " -> " << estimates[i] << '\n';
  std::cout << "price: " << pluss::make_series(estimates).mean().item<double>() << '\n';
}
```

**Output**

```text
batch 0 -> 7.16913
batch 1 -> 7.09964
batch 2 -> 7.11106
batch 3 -> 7.15632
batch 4 -> 7.14343
batch 5 -> 7.07874
batch 6 -> 7.13171
batch 7 -> 7.14818
price: 7.12978
```

### Step 2: the same loop on every core

`parfor` is the whole loop. The body returns the batch's estimate, and the loop returns all of them as a `Series`. It
hands each iteration the seed the plain loop built by hand, and what the body prints comes out in order.

```cpp
#include <pluss/pluss.h>
#include <pluss/tils.h>
#include <cmath>

namespace tils = pluss::tils;

double price_batch(std::int64_t paths, std::uint64_t seed) {
  const auto z = pluss::series::randn({paths}, pluss::ScalarType::Float64, seed);
  const auto terminal = 100.0 * (z * 0.2 + (0.03 - 0.5 * 0.04)).exp();
  return std::exp(-0.03) * (terminal - 105.0).clamp_min(0.0).mean().item<double>();
}

int main() {
  const auto estimates = tils::parfor(8, [](std::int64_t i, std::uint64_t seed) {   // many batches at once
    const double estimate = price_batch(250000, seed);
    tils::println("batch {} -> {:.5f}", i, estimate);
    return estimate;
  }, {.seed = 2026});

  tils::println("price: {:.5f}", estimates.mean().item<double>());
}
```

**Output**

```text
batch 0 -> 7.16913
batch 1 -> 7.09964
batch 2 -> 7.11106
batch 3 -> 7.15632
batch 4 -> 7.14343
batch 5 -> 7.07874
batch 6 -> 7.13171
batch 7 -> 7.14818
price: 7.12978
```

The numbers are the plain loop's, batch for batch. That is worth relying on: write and check a computation as a plain
loop, then make it parallel without changing a number.

### Step 3: use what comes back

The result is a `Series`, so everything a `Series` can do is available on the next line.

```cpp
#include <pluss/pluss.h>
#include <pluss/tils.h>
#include <cmath>

namespace tils = pluss::tils;

double price_batch(std::int64_t paths, std::uint64_t seed) {
  const auto z = pluss::series::randn({paths}, pluss::ScalarType::Float64, seed);
  const auto terminal = 100.0 * (z * 0.2 + (0.03 - 0.5 * 0.04)).exp();
  return std::exp(-0.03) * (terminal - 105.0).clamp_min(0.0).mean().item<double>();
}

int main() {
  const auto estimates = tils::parfor(40, [](std::int64_t, std::uint64_t seed) {
    return price_batch(50000, seed);
  }, {.seed = 2026});

  const double price = estimates.mean().item<double>();
  const double error = estimates.std().item<double>() / std::sqrt(static_cast<double>(estimates.numel()));
  tils::println("price:          {:.4f}", price);
  tils::println("standard error: {:.4f}", error);
  tils::println("95% interval:   [{:.4f}, {:.4f}]", price - 1.96 * error, price + 1.96 * error);
}
```

**Output**

```text
price:          7.1233
standard error: 0.0085
95% interval:   [7.1067, 7.1399]
```

The batches are independent estimates of the same number, so their spread says how far the average can be trusted.

## Looping over data

Often the thing to loop over is already there: strikes in a `Series`, names in a `Note`, rows of a matrix. Hand it to
`parfor` and the body receives one entry at a time.

```cpp
#include <pluss/pluss.h>
#include <pluss/tils.h>
#include <cmath>
#include <iostream>
#include <string_view>

namespace tils = pluss::tils;

int main() {
  const auto assets = pluss::make_note({"bonds", "stocks", "gold"});
  const auto daily = pluss::make_series({0.003, 0.012, 0.009});

  const auto yearly = tils::parfor(daily, [](double vol) { return vol * std::sqrt(252.0); });

  tils::parfor(assets, [&](std::string_view name) {
    tils::println("found {}", name);
  });
  pluss::table::DataFrame({{"asset", assets}, {"yearly_vol", yearly}}).show(std::cout);
}
```

**Output**

```text
found bonds
found stocks
found gold
===========================
     | asset   yearly_vol
---------------------------
0    | bonds   0.0476235236
1    | stocks  0.1904940944
2    | gold    0.1428705708
---------------------------
[3 cs x 2 feat]
```

## Printing from the loop

Write `std::cout` or `tils::println` in the body as in any loop, or print a `Series` or a table. Each iteration's text
comes out whole and in iteration order. The details, including what is not reordered, are on the
[parfor page](../api/parallel-parfor.md#printing).

## Case studies

### Case study 1: a whole row of strikes, as a table

A class holds the market, and its method prices one strike. Every strike is simulated with the **same** seed here, on
purpose: using common random numbers makes the prices comparable with one another.

```cpp
#include <pluss/pluss.h>
#include <pluss/tils.h>
#include <cmath>
#include <iostream>

namespace tils = pluss::tils;

class Market {
 public:
  Market(double spot, double rate, double vol, double years) : spot_(spot), rate_(rate), vol_(vol), years_(years) {}

  double simulated_call(double strike, std::int64_t paths, std::uint64_t seed) const {
    const auto z = pluss::series::randn({paths}, pluss::ScalarType::Float64, seed);
    const auto terminal = spot_ * (z * (vol_ * std::sqrt(years_)) + (rate_ - 0.5 * vol_ * vol_) * years_).exp();
    return std::exp(-rate_ * years_) * (terminal - strike).clamp_min(0.0).mean().item<double>();
  }

  double closed_form_call(double strike) const {
    const auto cdf = [](double x) { return 0.5 * std::erfc(-x / std::sqrt(2.0)); };
    const double d1 = (std::log(spot_ / strike) + (rate_ + 0.5 * vol_ * vol_) * years_) / (vol_ * std::sqrt(years_));
    return spot_ * cdf(d1) - strike * std::exp(-rate_ * years_) * cdf(d1 - vol_ * std::sqrt(years_));
  }

 private:
  double spot_, rate_, vol_, years_;
};

int main() {
  const Market market(100.0, 0.03, 0.2, 1.0);
  const auto strikes = pluss::make_series({80.0, 90.0, 100.0, 110.0, 120.0});

  const auto simulated = tils::parfor(strikes, [&](double k) { return market.simulated_call(k, 400000, 11); });
  const auto exact = tils::parfor(strikes, [&](double k) { return market.closed_form_call(k); });

  const auto table = pluss::table::DataFrame(
      {{"strike", strikes}, {"simulated", simulated}, {"closed_form", exact},
       {"difference", simulated - exact}});
  table.show(std::cout);
}
```

**Output**

```text
=========================================================
     | strike  simulated    closed_form  difference
---------------------------------------------------------
0    | 80      23.23073289  23.22399129   0.006741595363
1    | 90      15.42977338  15.42922724   0.0005461399954
2    | 100     9.404738658  9.413403384  -0.008664726179
3    | 110     5.278772445  5.293398058  -0.0146256129
4    | 120     2.755228939  2.76655764   -0.01132870129
---------------------------------------------------------
[5 cs x 4 feat]
```

### Case study 2: a payoff that depends on the whole path

An Asian option pays on the average price over the year, so each path needs every step. One iteration simulates one
block of paths as a two-dimensional `Series`, steps along its second dimension.

```cpp
#include <pluss/pluss.h>
#include <pluss/tils.h>
#include <cmath>
#include <iomanip>
#include <iostream>

namespace tils = pluss::tils;

int main() {
  const std::int64_t blocks = 16, paths = 5000, steps = 252;
  const double dt = 1.0 / static_cast<double>(steps);

  const auto prices = tils::parfor(blocks, [&](std::int64_t, std::uint64_t seed) {
    const auto z = pluss::series::randn({paths, steps}, pluss::ScalarType::Float64, seed);
    const auto log_steps = z * (0.2 * std::sqrt(dt)) + (0.03 - 0.5 * 0.04) * dt;
    const auto path = 100.0 * log_steps.cumsum(1).exp();           // every price of every path
    const auto average = path.mean(1);                             // one average per path
    return std::exp(-0.03) * (average - 105.0).clamp_min(0.0).mean().item<double>();
  }, {.seed = 8});

  std::cout << std::fixed << std::setprecision(4);
  const auto each = prices.items<double>();
  for (std::size_t i = 0; i < each.size(); ++i) std::cout << "block " << std::setw(2) << i << " -> " << each[i] << '\n';
  std::cout << "Asian call: " << prices.mean().item<double>() << " from " << blocks * paths << " paths\n";
}
```

**Output**

```text
block  0 -> 3.2496
block  1 -> 3.0726
block  2 -> 3.1124
block  3 -> 3.1613
block  4 -> 3.0630
block  5 -> 3.0703
block  6 -> 3.2608
block  7 -> 3.3028
block  8 -> 3.1801
block  9 -> 3.0633
block 10 -> 3.1656
block 11 -> 3.1266
block 12 -> 3.2585
block 13 -> 3.2635
block 14 -> 3.1533
block 15 -> 3.1282
Asian call: 3.1645 from 80000 paths
```

### Case study 3: how sure are we of a median?

The bootstrap redraws a sample many times and looks at how the statistic moves. Every resample is independent.

```cpp
#include <pluss/pluss.h>
#include <pluss/tils.h>
#include <iomanip>
#include <iostream>

namespace tils = pluss::tils;

int main() {
  const auto delays = pluss::make_series({3.0, 7.0, 1.0, 12.0, 5.0, 4.0, 9.0, 2.0, 6.0, 31.0, 4.0, 8.0, 5.0});
  const auto n = delays.numel();

  const auto medians = tils::parfor(4000, [&](std::int64_t, std::uint64_t seed) {
    const auto picks = (pluss::series::rand({n}, pluss::ScalarType::Float64, seed) * static_cast<double>(n))
                           .to(pluss::ScalarType::Int64);
    const auto sorted = delays.take(picks).sort(0).items<double>();
    return sorted[sorted.size() / 2];
  }, {.seed = 21});

  const auto ordered = medians.sort(0).items<double>();
  std::cout << "observed median:  " << delays.sort(0).items<double>()[n / 2] << '\n';
  std::cout << "95% interval:     [" << ordered[ordered.size() * 25 / 1000] << ", "
            << ordered[ordered.size() * 975 / 1000] << "]\n";
  std::cout << "resamples:        " << medians.numel() << '\n';
}
```

**Output**

```text
observed median:  5
95% interval:     [4, 8]
resamples:        4000
```

### Case study 4: different jobs, handled as they finish

Summarising several datasets is not one loop body repeated: each is its own job with its own type, and the first to
finish can be shown while the others run. `spawn` starts them; `next` hands them back as they arrive. The order of the
three lines can differ from run to run.

```cpp
#include <pluss/pluss.h>
#include <pluss/tils.h>
#include <iostream>
#include <string>
#include <vector>

namespace tils = pluss::tils;

int main() {
  std::vector<tils::Future<std::string>> jobs;
  jobs.push_back(tils::spawn([] {
    const auto sales = pluss::loader::datastore("sales").frame();
    return "sales: " + std::to_string(sales.ncases()) + " cases";
  }));
  jobs.push_back(tils::spawn([] {
    const auto weather = pluss::loader::datastore("weather").catalog();
    return "weather: " + std::to_string(weather.nkeys()) + " keys";
  }));
  jobs.push_back(tils::spawn([] {
    const auto temperature = pluss::loader::datastore("temperature").shelf();
    return "temperature: " + std::to_string(temperature.ncases()) + " readings";
  }));

  for (std::size_t k = 0; k < jobs.size(); ++k) {
    const std::size_t i = tils::next(jobs);
    std::cout << "job " << i << " finished, " << jobs[i].get() << '\n';
  }
}
```

**Output from one run**

```text
job 0 finished, sales: 24 cases
job 1 finished, weather: 4 keys
job 2 finished, temperature: 48 readings
```

## Getting the same answer every time

A parallel program is only useful for research if its answer can be reproduced. Three habits give you that:

1. **Take random numbers from the iteration's seed.** The seed depends on the base and the index, never on the thread.
   See [`seed`](../api/parallel-seed.md).
2. **Return results and combine what comes back**, which is in index order. A sum of floating-point numbers added in a different order can
   differ in its last digits.
3. **Write down the base seed** beside the result.

With those, one thread and sixty-four give the same output, and a single suspicious iteration can be rerun by itself
with `pluss::tils::derive_seed(base, index)`.

## Choosing how much work an iteration does

Handing an iteration to a thread costs a little. Make an iteration large enough to be worth it: a batch of ten
thousand paths rather than one path, a whole model rather than one step of it. Inside the batch, write the arithmetic
as `Series` operations. For loops of very many small iterations, [`chunk`](../api/parallel-chunk.md) hands them out in
larger groups, and [`workers`](../api/parallel-workers.md) limits a loop whose iterations need a lot of memory.

## Pitfalls

### One seed for every iteration

A seed written into the body gives every iteration the same random numbers, and a thousand batches are then one batch
counted a thousand times. Nothing fails, which is why it is easy to miss.

```cpp
#include <pluss/pluss.h>
#include <pluss/tils.h>
#include <iomanip>
#include <iostream>

namespace tils = pluss::tils;

int main() {
  const auto draw = [](std::uint64_t seed) {
    return pluss::series::randn({1000}, pluss::ScalarType::Float64, seed).mean().item<double>();
  };
  const auto wrong = tils::parfor(4, [&](std::int64_t) { return draw(7); });
  const auto right = tils::parfor(4, [&](std::int64_t, std::uint64_t seed) { return draw(seed); }, {.seed = 7});

  std::cout << std::fixed << std::setprecision(5);
  std::cout << "one seed:        " << wrong.std().item<double>() << " spread\n";
  std::cout << "a seed per item: " << right.std().item<double>() << " spread\n";
}
```

**Output**

```text
one seed:        0.00000 spread
a seed per item: 0.04007 spread
```

### Counting on the order the work happens in

Printed text comes out in iteration order, but the iterations do not **run** in that order. A body that appends to a
shared list, writes to a file or adds to a plain total does so in whatever order the threads arrive, and may corrupt
it. Return the value instead, and use what the loop gives back.

### Taking `wait` for a check

[`wait`](../api/parallel-wait.md) returns when tasks are over, including those that failed. Only
[`get`](../api/parallel-future-get.md) raises a task's error.

## Where to go next

Each tool has a page with its signature, behaviour and further complete programs:
[parfor](../api/parallel-parfor.md), [parmap](../api/parallel-parmap.md), [spawn](../api/parallel-spawn.md),
[Future](../api/parallel-future.md), [wait](../api/parallel-wait.md), [next](../api/parallel-next.md),
[threads](../api/parallel-threads.md), [workers](../api/parallel-workers.md), [chunk](../api/parallel-chunk.md),
[seed](../api/parallel-seed.md). To run several programs side by side, rather than several pieces of one program, see
[`pluss run --parallel`](../api/cli-run.md).
