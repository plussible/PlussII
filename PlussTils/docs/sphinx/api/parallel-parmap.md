# parmap

[Back to Parallel API Reference](parallel.md) · [Parallel guide](../manual/tils-parallel.md)

`parmap` is [`parfor`](parallel-parfor.md) for work that must give a value back. The two run the same way and collect
results the same way; `parmap` also refuses, when the program is compiled, a function that returns nothing. Write it
when the result is the point of the loop and you want the compiler to hold you to that.

```cpp
#include <pluss/tils.h>                // or <pluss/tils/kit/parallel.h> on its own
```

## What you can write

| You write | The function receives |
|---|---|
| `parmap(n, fn)` | the index `0, ..., n - 1` |
| `parmap(data, fn)` | each entry of a `Series`, `Note`, vector or other sequence |
| `parmap({a, b, c}, fn)` | each value of a list written in place |

Each takes a last argument as `parfor` does: a number of workers, or the options. The function may take the iteration's
seed as a second parameter.

## What comes back

| `fn` returns | `parmap` returns |
|---|---|
| a number | a `Series`, one element per call, in order |
| a `Series`, all of one shape | one `Series`, stacked along a new first dimension |
| `bool`, text, an object of your class | a `std::vector` of them, in order |

With `n == 0` the result is empty; a negative `n` is an error. Everything said about
[printing](parallel-parfor.md#printing), [how a loop runs](parallel-parfor.md#how-a-loop-runs) and errors holds here.

## Practical Examples

### Example 1: one number per setting, into a table

Fit a line by gradient descent at several learning rates and keep the final error of each.

```cpp
#include <pluss/pluss.h>
#include <pluss/tils.h>
#include <iostream>

namespace tils = pluss::tils;

double final_error(double rate) {
  const auto x = pluss::series::linspace(0.0, 1.0, 50, pluss::ScalarType::Float64);
  const auto y = x * 3.0 + 1.0;
  double slope = 0.0, intercept = 0.0;
  for (int step = 0; step < 500; ++step) {
    const auto residual = x * slope + intercept - y;
    slope -= rate * 2.0 * (residual * x).mean().item<double>();
    intercept -= rate * 2.0 * residual.mean().item<double>();
  }
  return (x * slope + intercept - y).pow(2.0).mean().item<double>();
}

int main() {
  const auto rates = pluss::make_series({0.01, 0.05, 0.1, 0.3, 0.5});
  const auto errors = tils::parmap(rates, final_error);
  pluss::table::DataFrame({{"learning_rate", rates}, {"error", errors}}).show(std::cout);
}
```

**Output**

```text
=====================================
     | learning_rate  error
-------------------------------------
0    | 0.01           0.08197363058
1    | 0.05           0.00033727326
2    | 0.1            3.367583844e-07
3    | 0.3            2.055610214e-19
4    | 0.5            7.57306469e-31
-------------------------------------
[5 cs x 2 feat]
```

### Example 2: a matrix, one row per call

Each call returns the autocorrelations of one simulated series. Stacked, they form a matrix with one row for each persistence.

```cpp
#include <pluss/pluss.h>
#include <pluss/tils.h>
#include <iostream>
#include <vector>

namespace tils = pluss::tils;

pluss::Series autocorrelations(double phi) {
  const std::int64_t n = 4000;
  const auto shocks = pluss::series::randn({n}, pluss::ScalarType::Float64, 12).items<double>();
  std::vector<double> y(n, 0.0);
  for (std::int64_t t = 1; t < n; ++t) y[t] = phi * y[t - 1] + shocks[t];
  const auto centred = pluss::make_series(y) - pluss::make_series(y).mean();
  const double variance = (centred * centred).sum().item<double>();
  std::vector<double> out;
  for (std::int64_t lag = 1; lag <= 4; ++lag)
    out.push_back((centred.slice(0, lag, n) * centred.slice(0, 0, n - lag)).sum().item<double>() / variance);
  return pluss::make_series(out);
}

int main() {
  const auto table = tils::parmap({0.2, 0.5, 0.9}, autocorrelations);
  std::cout << table << '\n';
}
```

**Output**

```text
pluss::Series(shape=[3,4], strides=[4,1], dtype=float64, platform=cpu, numel=12, contiguous=true)
data=[[0.21100122, 0.044353642, -0.0012683277, 0.0028156331],
  [0.50835355, 0.25454734, 0.12150622, 0.065862552],
  [0.90603322, 0.81973374, 0.74167805, 0.67427213]]
```

### Example 3: the columns of a table

Loop over column names and summarise each one.

```cpp
#include <pluss/pluss.h>
#include <pluss/tils.h>
#include <pluss/tils/kit/datastore.h>
#include <iostream>
#include <string>

namespace tils = pluss::tils;

int main() {
  const auto sales = pluss::loader::datastore("sales").frame();
  const auto columns = pluss::make_note({"units", "revenue", "returns"});

  const auto summary = tils::parmap(columns, [&](const std::string& name) {
    const auto x = sales.get(name)->as_series().to(pluss::ScalarType::Float64);
    return pluss::make_series({x.min().item<double>(), x.mean().item<double>(), x.max().item<double>()});
  });

  pluss::table::DataFrame({{"column", columns},
                           {"min", summary.select(1, 0)},
                           {"mean", summary.select(1, 1)},
                           {"max", summary.select(1, 2)}}).show(std::cout);
}
```

**Output**

```text
=======================================
     | column   min   mean         max
---------------------------------------
0    | units    80    120.875      177
1    | revenue  17.6  27.82666667  41.6
2    | returns  0     2.041666667  4
---------------------------------------
[3 cs x 4 feat]
```

### Example 4: random trials with their own seeds

The second parameter is the seed of that call, so the same program gives the same answer every time.

```cpp
#include <pluss/pluss.h>
#include <pluss/tils.h>

namespace tils = pluss::tils;

int main() {
  // How often do 23 people include two with the same birthday?
  const auto shared = tils::parmap(20000, [](std::int64_t, std::uint64_t seed) {
    const auto days = (pluss::series::rand({23}, pluss::ScalarType::Float64, seed) * 365.0).floor();
    const auto sorted = days.sort(0);
    return (sorted.slice(0, 1, 23) == sorted.slice(0, 0, 22)).any().item<bool>() ? 1.0 : 0.0;
  }, {.seed = 23});

  tils::println("share of groups with a shared birthday: {:.4f}", shared.mean().item<double>());
}
```

**Output**

```text
share of groups with a shared birthday: 0.5100
```

### Example 5: text results

Anything that is not a number or a `Series` comes back as a `std::vector`, which `make_note` turns into a column.

```cpp
#include <pluss/pluss.h>
#include <pluss/tils.h>
#include <iostream>
#include <string>

namespace tils = pluss::tils;

int main() {
  const auto scores = pluss::make_series({91.0, 47.0, 68.0, 83.0});

  const auto grades = tils::parmap(scores, [](double s) -> std::string {
    return s >= 80 ? "distinction" : s >= 50 ? "pass" : "resit";
  });

  pluss::table::DataFrame({{"score", scores}, {"grade", pluss::make_note(grades)}}).show(std::cout);
}
```

**Output**

```text
=========================
     | score  grade
-------------------------
0    | 91     distinction
1    | 47     resit
2    | 68     pass
3    | 83     distinction
-------------------------
[4 cs x 2 feat]
```

### Example 6: an error, and no partial result

If a call fails, `parmap` raises it with the index. The message is worded as `parfor`'s, which runs the calls.

```cpp
#include <pluss/pluss.h>
#include <pluss/tils.h>
#include <iostream>
#include <string>

namespace tils = pluss::tils;

int main() {
  const auto readings = pluss::make_note({"21.5", "19.0", "n/a", "22.4"});

  try {
    const auto numbers = tils::parmap(readings, [](const std::string& text) {
      PLUSS_CHECK(text != "n/a", "reading '" + text + "' is not a number");
      return std::stod(text);
    });
    std::cout << numbers << '\n';
  } catch (const pluss::Error& e) {
    tils::println("{}", e.message());
  }
}
```

**Output**

```text
parfor: iteration 2 failed: reading 'n/a' is not a number
```

### Example 7: objects of your own class

Newton's method for several square roots, each returned as an object.

```cpp
#include <pluss/tils.h>
#include <cmath>
#include <vector>

namespace tils = pluss::tils;

struct Root {
  double of, value;
  int steps;
};

Root square_root(double a) {
  Root r{a, a, 0};
  while (std::abs(r.value * r.value - a) > 1e-12 * a) {
    r.value = 0.5 * (r.value + a / r.value);
    ++r.steps;
  }
  return r;
}

int main() {
  const std::vector<double> inputs = {2.0, 10.0, 1000.0};
  for (const auto& r : tils::parmap(inputs, square_root))
    tils::println("sqrt({}) = {:.9f} in {} steps", r.of, r.value, r.steps);
}
```

**Output**

```text
sqrt(2) = 1.414213562 in 5 steps
sqrt(10) = 3.162277660 in 6 steps
sqrt(1000) = 31.622776602 in 9 steps
```

### Example 8: yes or no answers

A `bool` result gives a `std::vector<bool>`.

```cpp
#include <pluss/tils/kit/parallel.h>
#include <iostream>
#include <vector>

namespace tils = pluss::tils;

bool is_leap(int year) { return year % 4 == 0 && (year % 100 != 0 || year % 400 == 0); }

int main() {
  const std::vector<int> years = {1900, 2000, 2024, 2027};
  const auto answers = tils::parmap(years, is_leap);
  for (std::size_t i = 0; i < years.size(); ++i)
    std::cout << years[i] << (answers[i] ? " is" : " is not") << " a leap year\n";
}
```

**Output**

```text
1900 is not a leap year
2000 is a leap year
2024 is a leap year
2027 is not a leap year
```

## See also

[`parfor`](parallel-parfor.md) · [`spawn`](parallel-spawn.md) · [`seed`](parallel-seed.md)
