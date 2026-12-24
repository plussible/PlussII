# `reactor::max_slope_time`

[Back to Reactor paths](../reactor.md)

The time of the steepest rise of a sampled quantity, such as the temperature.

## Signature

```cpp
pluss::Series reactor::max_slope_time(
    const std::vector<double>& times,
    const pluss::Series& path);

pluss::Series reactor::max_slope_time(
    const pluss::Series& times,
    const pluss::Series& path);
```

## What It Does

Takes a path sampled at `times` and finds the interval over which it rises fastest, returning the middle of that interval. With the temperature path of `reactor::trajectory` this is the ignition delay by the maximum-slope definition; with the negated path it is the time of the steepest fall. The answer is only as fine as the sampling: it is the midpoint of the steepest interval, so a coarse grid gives a coarse time. Where two intervals tie, the mean of their midpoints is returned.

## Parameters

`times`
: The sample times, increasing, as a `std::vector<double>` or a rank-one `Series`; at least three.

`path`
: The sampled values, shaped `[len(times), ...]`; trailing axes are independent lanes.

## Returns

A `Series` shaped like `path` without its first axis, holding the time of the steepest rise of each lane.

## Errors

`pluss::Error` if there are fewer than three samples, if the first axis of `path` is not as long as `times`, or, in the `Series` form, if `times` is not rank one.

## Practical Examples

### Example 1

The steepest cooling of an adiabatic vessel, times as a vector.

<!-- example: natsci/reference/reactor/max_slope_time_1.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;
namespace rx = pluss::ma::natsci::chemistry::reactor;

static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  // a temperature that jumps from 1000 K to 2500 K around t = 0.48 ms, sampled every 0.1 ms; times as a std::vector<double>
  const std::vector<double> times{0.0, 1e-4, 2e-4, 3e-4, 4e-4, 5e-4, 6e-4, 7e-4, 8e-4, 9e-4, 1e-3};
  const auto temperature = vec(times).sub(4.8e-4).div(1e-4).neg().exp().add(1.0).reciprocal().mul(1500.0).add(1000.0);
  out.writeln("temperature (K)           ", temperature);
  out.writeln("steepest rise at (ms)     ", rx::max_slope_time(times, temperature).mul(1e3));
}
```

Output

```text
temperature (K)           [1012.2439, 1032.8219, 1085.9863, 1212.7766, 1465.0383, 1824.7510, 2152.7872, 2350.3743, 2441.2514, 2477.8390, 2491.7706]
steepest rise at (ms)     0.4500
```
<!-- /example -->

### Example 2

The same with the times as a Series.

<!-- example: natsci/reference/reactor/max_slope_time_2.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;
namespace rx = pluss::ma::natsci::chemistry::reactor;

static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  // the same path with the times as a Series: the same answer
  const auto times = vec({0.0, 1e-4, 2e-4, 3e-4, 4e-4, 5e-4, 6e-4, 7e-4, 8e-4, 9e-4, 1e-3});
  const auto temperature = times.sub(4.8e-4).div(1e-4).neg().exp().add(1.0).reciprocal().mul(1500.0).add(1000.0);
  out.writeln("steepest rise at (ms)     ", rx::max_slope_time(times, temperature).mul(1e3));
}
```

Output

```text
steepest rise at (ms)     0.4500
```
<!-- /example -->

### Example 3

Several vessels give one time each.

<!-- example: natsci/reference/reactor/max_slope_time_3.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;
namespace rx = pluss::ma::natsci::chemistry::reactor;

static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  // three vessels as lanes: the jump comes at 0.28, 0.48 and 0.68 ms; the answer is the middle of the sampled interval where the rise is steepest, and each lane gets its own time
  const auto times = vec({0.0, 1e-4, 2e-4, 3e-4, 4e-4, 5e-4, 6e-4, 7e-4, 8e-4, 9e-4, 1e-3});
  const auto centre = vec({2.8e-4, 4.8e-4, 6.8e-4});
  const auto temperature = times.unsqueeze(-1).sub(centre).div(1e-4).neg().exp().add(1.0).reciprocal().mul(1500.0).add(1000.0);   // [11, 3]
  out.writeln("jump centred at (ms)      ", centre.mul(1e3));
  out.writeln("steepest rise at (ms)     ", rx::max_slope_time(times, temperature).mul(1e3));
}
```

Output

```text
jump centred at (ms)      [0.2800, 0.4800, 0.6800]
steepest rise at (ms)     [0.2500, 0.4500, 0.6500]
```
<!-- /example -->

### Example 4

Too few samples are rejected.

<!-- example: natsci/reference/reactor/max_slope_time_4.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;
namespace rx = pluss::ma::natsci::chemistry::reactor;

static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  // a path needs at least three samples, and as many as there are times
  try { (void)rx::max_slope_time(vec({0.0, 1e-4}), vec({1000.0, 2500.0})); } catch (const pluss::Error &e) { out.writeln(e.message()); }
  try { (void)rx::max_slope_time(vec({0.0, 1e-4, 2e-4}), vec({1000.0, 2500.0})); } catch (const pluss::Error &e) { out.writeln(e.message()); }
  try { (void)rx::max_slope_time(pluss::series::make({{0.0, 1e-4}, {2e-4, 3e-4}}).to(pluss::ScalarType::Float64), vec({1000.0, 2500.0})); } catch (const pluss::Error &e) { out.writeln(e.message()); }
}
```

Output

```text
natsci: reactor: need a sampled temperature path
natsci: reactor: need a sampled temperature path
natsci: reactor::max_slope_time: times must be a rank-one Series
```
<!-- /example -->

## See Also

- [`reactor::trajectory`](trajectory.md)
