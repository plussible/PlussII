# parmap

[Back to Parallel API Reference](parallel.md) · [Parallel guide](../manual/tils-parallel.md)

`parmap` is [`parfor`](parallel-parfor.md) for iterations that each produce a value: it calls your function once for
every index and hands back all the values, **in index order**. There is no container to size, no element to write and
nothing shared between iterations.

```cpp
#include <pluss/tils/kit/parallel.h>   // or <pluss/tils.h>, which includes it
```

## Signature

```cpp
template<class Fn> auto parmap(std::int64_t n, Fn fn, const ParforOptions& options = {});
```

| Parameter | Meaning |
|---|---|
| `n` | how many calls to make, with the indices `0, ..., n - 1`; `0` gives an empty result, a negative number is an error |
| `fn` | anything callable as `fn(index)` or `fn(index, seed)` that returns a value |
| `options` | [`workers`](parallel-workers.md), [`chunk`](parallel-chunk.md) and [`seed`](parallel-seed.md), as for `parfor` |

## What comes back

The kind of result is decided by what `fn` returns:

| `fn` returns | `parmap` returns |
|---|---|
| a number (`double`, `float`, an integer) | a `pluss::Series` of `n` elements, ready for `mean()`, `sort(0)` and the rest |
| `bool` | a `std::vector<bool>` |
| anything else: text, a `Series`, an object of your class | a `std::vector` of it |

A function that returns nothing is refused when the program is compiled; that is what `parfor` is for. Everything said
about [how a loop runs](parallel-parfor.md) holds here too, including the error that names the failing index.

## Practical Examples

### Example 1: numbers become a Series

Each call returns one number. Together they are a `Series`, so the summary needs no loop of its own.

```cpp
#include <pluss/pluss.h>
#include <pluss/tils.h>
#include <iostream>

namespace tils = pluss::tils;

int main() {
  const auto cubes = tils::parmap(8, [](std::int64_t i) { return static_cast<double>(i * i * i); });

  const auto values = cubes.items<double>();
  for (std::size_t i = 0; i < values.size(); ++i)
    std::cout << "iteration " << i << " -> " << values[i] << '\n';
  std::cout << "sum:  " << cubes.sum().item<double>() << '\n';
  std::cout << "mean: " << cubes.mean().item<double>() << '\n';
}
```

**Output**

```text
iteration 0 -> 0
iteration 1 -> 1
iteration 2 -> 8
iteration 3 -> 27
iteration 4 -> 64
iteration 5 -> 125
iteration 6 -> 216
iteration 7 -> 343
sum:  784
mean: 98
```

### Example 2: a function of your own, by name

A function whose parameter is the index can be passed as it is. Here an integer result gives an integer `Series`.

```cpp
#include <pluss/pluss.h>
#include <pluss/tils.h>
#include <iostream>

namespace tils = pluss::tils;

// The number of ways to climb i steps taking one or two at a time.
std::int64_t stair_ways(std::int64_t i) {
  std::int64_t before = 1, now = 1;
  for (std::int64_t step = 2; step <= i; ++step) {
    const std::int64_t next = before + now;
    before = now;
    now = next;
  }
  return now;
}

int main() {
  const auto ways = tils::parmap(10, stair_ways);

  const auto values = ways.items<std::int64_t>();
  for (std::size_t i = 0; i < values.size(); ++i)
    std::cout << i << " steps -> " << values[i] << " ways\n";
  std::cout << "largest: " << ways.max().item<std::int64_t>() << '\n';
}
```

**Output**

```text
0 steps -> 1 ways
1 steps -> 1 ways
2 steps -> 2 ways
3 steps -> 3 ways
4 steps -> 5 ways
5 steps -> 8 ways
6 steps -> 13 ways
7 steps -> 21 ways
8 steps -> 34 ways
9 steps -> 55 ways
largest: 55
```

### Example 3: returning objects of your own class

Return whatever describes one run. The results come back as a `std::vector` in index order, so run `i` is element
`i`.

```cpp
#include <pluss/tils/kit/parallel.h>
#include <cmath>
#include <iomanip>
#include <iostream>
#include <vector>

namespace tils = pluss::tils;

// What one run of the search found.
class Root {
 public:
  Root(double of, double value, int steps) : of_(of), value_(value), steps_(steps) {}
  double of() const { return of_; }
  double value() const { return value_; }
  int steps() const { return steps_; }

 private:
  double of_;
  double value_;
  int steps_;
};

// Newton's method for the square root of a.
Root square_root(double a) {
  double x = a;
  int steps = 0;
  while (std::abs(x * x - a) > 1e-12 * a) {
    x = 0.5 * (x + a / x);
    ++steps;
  }
  return Root(a, x, steps);
}

int main() {
  const std::vector<double> inputs = {2.0, 10.0, 1000.0, 1e6};

  const auto roots = tils::parmap(static_cast<std::int64_t>(inputs.size()),
                                  [&](std::int64_t i) { return square_root(inputs[i]); });

  std::cout << std::setprecision(10);
  for (std::size_t i = 0; i < roots.size(); ++i)
    std::cout << "iteration " << i << ": sqrt(" << roots[i].of() << ") = " << roots[i].value() << " in "
              << roots[i].steps() << " steps\n";
}
```

**Output**

```text
iteration 0: sqrt(2) = 1.414213562 in 5 steps
iteration 1: sqrt(10) = 3.16227766 in 6 steps
iteration 2: sqrt(1000) = 31.6227766 in 9 steps
iteration 3: sqrt(1000000) = 1000 in 14 steps
```

### Example 4: the method of an object

The object holds what every run shares and its `const` method does one run. A lambda connects the two.

```cpp
#include <pluss/pluss.h>
#include <pluss/tils.h>
#include <iomanip>
#include <iostream>
#include <utility>

namespace tils = pluss::tils;

// A bootstrap: how much does the mean move when the sample is drawn again?
class Bootstrap {
 public:
  explicit Bootstrap(pluss::Series sample) : sample_(std::move(sample)) {}

  // The mean of one resample, drawn with replacement.
  double resample_mean(std::uint64_t seed) const {
    const auto n = sample_.numel();
    const auto uniform = pluss::series::rand({n}, pluss::ScalarType::Float64, seed);
    const auto picks = (uniform * static_cast<double>(n)).to(pluss::ScalarType::Int64);
    return sample_.take(picks).mean().item<double>();
  }

 private:
  pluss::Series sample_;
};

int main() {
  const Bootstrap bootstrap(pluss::make_series({12.1, 9.8, 11.4, 10.2, 13.0, 8.9, 10.7, 11.9}));

  const auto means = tils::parmap(2000, [&](std::int64_t, std::uint64_t seed) {
    return bootstrap.resample_mean(seed);
  }, {.seed = 5});

  std::cout << std::fixed << std::setprecision(4);
  const auto first = means.items<double>();
  for (int i = 0; i < 5; ++i) std::cout << "resample " << i << " -> " << first[i] << '\n';
  std::cout << "...\n";
  std::cout << "resamples:         " << means.numel() << '\n';
  std::cout << "average of means:  " << means.mean().item<double>() << '\n';
  std::cout << "standard error:    " << means.std().item<double>() << '\n';
}
```

**Output**

```text
resample 0 -> 10.6500
resample 1 -> 11.3750
resample 2 -> 11.3125
resample 3 -> 11.8625
resample 4 -> 10.7500
...
resamples:         2000
average of means:  11.0016
standard error:    0.4408
```

### Example 5: a Series from every iteration

Each call can return a whole `Series`. The results are a `std::vector<pluss::Series>`, in index order, ready to become
the columns of a table.

```cpp
#include <pluss/pluss.h>
#include <pluss/tils.h>
#include <iostream>

namespace tils = pluss::tils;

int main() {
  // Column i holds the first five multiples of i + 1.
  const auto rows = tils::parmap(4, [](std::int64_t i) {
    return pluss::series::arange(1, 6, 1, pluss::ScalarType::Float64) * static_cast<double>(i + 1);
  });

  for (std::size_t i = 0; i < rows.size(); ++i)
    std::cout << "iteration " << i << " sums to " << rows[i].sum().item<double>() << '\n';

  const auto table = pluss::table::DataFrame({{"times_1", rows[0]}, {"times_2", rows[1]}, {"times_3", rows[2]}, {"times_4", rows[3]}});
  table.show(std::cout);
}
```

**Output**

```text
iteration 0 sums to 15
iteration 1 sums to 30
iteration 2 sums to 45
iteration 3 sums to 60
=========================================
     | times_1  times_2  times_3  times_4
-----------------------------------------
0    | 1        2        3        4
1    | 2        4        6        8
2    | 3        6        9        12
3    | 4        8        12       16
4    | 5        10       15       20
-----------------------------------------
[5 cs x 4 feat]
```

### Example 6: a parameter sweep into a table

Run one model per setting and collect the scores as columns of a `DataFrame`.

```cpp
#include <pluss/pluss.h>
#include <pluss/tils.h>
#include <iostream>
#include <vector>

namespace tils = pluss::tils;

// Fit a straight line through noisy points by gradient descent, and return the final error.
double final_error(double learning_rate) {
  const auto x = pluss::series::linspace(0.0, 1.0, 50, pluss::ScalarType::Float64);
  const auto y = x * 3.0 + 1.0;
  double slope = 0.0, intercept = 0.0;
  for (int step = 0; step < 500; ++step) {
    const auto residual = x * slope + intercept - y;
    slope -= learning_rate * 2.0 * (residual * x).mean().item<double>();
    intercept -= learning_rate * 2.0 * residual.mean().item<double>();
  }
  return (x * slope + intercept - y).pow(2.0).mean().item<double>();
}

int main() {
  const std::vector<double> rates = {0.01, 0.05, 0.1, 0.3, 0.5};

  const auto errors = tils::parmap(static_cast<std::int64_t>(rates.size()),
                                   [&](std::int64_t i) { return final_error(rates[i]); });

  const auto table = pluss::table::DataFrame({{"learning_rate", pluss::make_series(rates)}, {"error", errors}});
  table.show(std::cout);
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

### Example 7: yes or no answers

A `bool` result gives a `std::vector<bool>`, one answer per index.

```cpp
#include <pluss/tils/kit/parallel.h>
#include <iostream>
#include <string>
#include <vector>

namespace tils = pluss::tils;

bool is_palindrome(const std::string& word) {
  return word == std::string(word.rbegin(), word.rend());
}

int main() {
  const std::vector<std::string> words = {"level", "pluss", "rotor", "series", "noon"};

  const auto answers = tils::parmap(static_cast<std::int64_t>(words.size()),
                                    [&](std::int64_t i) { return is_palindrome(words[i]); });

  for (std::size_t i = 0; i < words.size(); ++i)
    std::cout << "iteration " << i << ": " << words[i] << (answers[i] ? " is" : " is not") << " a palindrome\n";
}
```

**Output**

```text
iteration 0: level is a palindrome
iteration 1: pluss is not a palindrome
iteration 2: rotor is a palindrome
iteration 3: series is not a palindrome
iteration 4: noon is a palindrome
```

### Example 8: an error, and nothing to clean up

If a call fails, `parmap` raises it with the index, and returns no partial result. The message is worded as
[`parfor`](parallel-parfor.md)'s, which runs the calls.

```cpp
#include <pluss/tils/kit/parallel.h>
#include <iostream>
#include <string>
#include <vector>

namespace tils = pluss::tils;

int main() {
  const std::vector<std::string> readings = {"21.5", "19.0", "n/a", "22.4"};

  try {
    const auto numbers = tils::parmap(static_cast<std::int64_t>(readings.size()), [&](std::int64_t i) {
      PLUSS_CHECK(readings[i] != "n/a", "reading '" + readings[i] + "' is not a number");
      return std::stod(readings[i]);
    });
    std::cout << numbers << '\n';
  } catch (const pluss::Error& e) {
    std::cout << e.message() << '\n';
  }
}
```

**Output**

```text
parfor: iteration 2 failed: reading 'n/a' is not a number
```

## See also

[`parfor`](parallel-parfor.md) · [`spawn`](parallel-spawn.md) · [`seed`](parallel-seed.md)
