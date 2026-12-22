# `demo::quasi_extinction_probability`

[Back to Demography](../demography.md)

The probability that a simulated population has fallen to a threshold by each time.

## Signature

```cpp
pluss::Series demography::quasi_extinction_probability(
    const pluss::Series& paths,
    double threshold);
```

## What It Does

For each time `t`, returns the fraction of replicate paths whose total population was at or below `threshold` at some time up to `t`. The result is non-decreasing in `t` and reads as the cumulative risk of quasi-extinction. Pass the total-population paths `[R, steps + 1]` that `demography::simulate_paths` produces for an `Environment`, or any other set of replicate paths.

## Parameters

`paths`
: Total population per replicate, `[R, T + 1]`; the last axis is time.

`threshold`
: Quasi-extinction level. Raising it raises the risk.

## Returns

A `Series` of length `T + 1`: the cumulative risk at each time.

## Errors

None are raised.

## Practical Examples

### Example 1

Three hand-made paths: one falls to the threshold at time 2, one at time 1, one never does.

<!-- example: natsci/reference/demography/quasi_extinction_probability_1.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace demo = pluss::subsp::natsci::biology::population::demography;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const auto paths = pluss::make_series({5.0, 3.0, 1.0,   5.0, 2.0, 6.0,   5.0, 6.0, 7.0}).reshape({3, 3});
  out.writeln("risk by time =", demo::quasi_extinction_probability(paths, 2.0).items<double>());
}
```

Output

```text
risk by time = [0.0000, 0.3333, 0.6667]
```
<!-- /example -->

### Example 2

Simulated paths from a small starting population (total 7) in an environment that is bad 70 percent of the time: the risk grows with the threshold and, for a low threshold, slowly with time.

<!-- example: natsci/reference/demography/quasi_extinction_probability_2.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace demo = pluss::subsp::natsci::biology::population::demography;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const auto good = pluss::make_series({0.0, 1.8, 3.2,  0.5, 0.3, 0.0,  0.0, 0.6, 0.8});
  const auto bad = pluss::make_series({0.0, 0.6, 1.2,  0.3, 0.2, 0.0,  0.0, 0.4, 0.7});
  const auto matrices = pluss::series::pile({good.reshape({3, 3}), bad.reshape({3, 3})}, 0);
  const auto prob = pluss::make_series({0.3, 0.7});
  const demo::Environment env{.matrices = matrices, .prob = prob};
  const auto paths = demo::simulate_paths(env, pluss::make_series({4.0, 2.0, 1.0}), 20, 4000, 11);
  out.writeln("times     = 5, 10, 15, 20");
  for (double threshold : {4.0, 6.0, 8.0})
    out.writeln("threshold =", threshold, " risk =", demo::quasi_extinction_probability(paths, threshold).slice(0, 5, 21, 5).items<double>());
}
```

Output

```text
times     = 5, 10, 15, 20
threshold = 4.0000  risk = [0.0000, 0.0000, 0.0222, 0.0222]
threshold = 6.0000  risk = [0.7025, 0.7025, 0.7103, 0.7103]
threshold = 8.0000  risk = [1.0000, 1.0000, 1.0000, 1.0000]
```
<!-- /example -->

### Example 3

A threshold above every starting value gives risk 1 from the start.

<!-- example: natsci/reference/demography/quasi_extinction_probability_3.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace demo = pluss::subsp::natsci::biology::population::demography;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const auto paths = pluss::make_series({5.0, 6.0, 7.0,   8.0, 9.0, 10.0}).reshape({2, 3});
  out.writeln("risk =", demo::quasi_extinction_probability(paths, 100.0).items<double>());
}
```

Output

```text
risk = [1.0000, 1.0000, 1.0000]
```
<!-- /example -->

## See Also

- [`demography::simulate_growth`](simulate_growth.md) estimates the growth rate in the same environment.
- [`demography::tuljapurkar`](tuljapurkar.md) describes how noise lowers growth.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="simulate_growth.html">
    <span class="label">Previous</span>
    <span class="title">simulate_growth</span>
  </a>
  <a class="next-link" href="amplification.html">
    <span class="label">Next</span>
    <span class="title">amplification</span>
  </a>
</div>
<!-- apiref:nav:end -->
