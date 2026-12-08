<!-- generated from SimRequest.md.in by PlussMa/docs/tools/render_guide.py; edit the template -->

# `module::SimRequest`

What the `Field` asks of a [`CustomModel`](CustomModel.md)'s simulator on each call.

One request describes one run: the market, the time grid, how many paths, and the seed to draw from. Options that share the spot, rate, dividend yield and maturity share one request. With `Risk::All` further requests are made with the market moved, all with the same seed.

## Fields

### `spot`

`double`, set by the `Field`.

The price at time zero. Column 0 of the returned `asset` must equal it.

### `rate`

`double`, set by the `Field`.

The interest rate of this run.

### `dividend_yield`

`double`, set by the `Field`.

The dividend yield of this run.

### `times`

`std::span<const double>`, set by the `Field`.

The grid in years, strictly increasing, from 0 to the maturity. Bermudan exercise dates are in it exactly, so the steps may differ in length. It is borrowed for the call: copy it if you need it later.

### `paths`

`std::int64_t`, `controls.mc.paths`.

How many paths to return.

### `seed`

`std::uint64_t`, `controls.mc.seed`.

Draw all randomness from it. Every bumped run of one price receives the same seed, so the Greeks are not noise. When `controls.mc.seed` is 0, one seed is drawn for the call.

### `config`

`pluss::codem::Config`, `float64` unless the price call chose otherwise.

The dtype and platform to build the paths in.

### `vol`

`std::optional<double>`, empty unless `CustomModel::vol` is set.

The volatility level of this run: `custom.vol`, or a moved value while vega is computed.

## Practical Examples

### Example 1

Print a request: the market, the number of paths, the seed and the grid.

```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace fin = pluss::subsp::math::finance;
namespace mod = fin::module;
using namespace pluss::tils;

// Geometric Brownian motion on the grid the Field asks for.
mod::Paths gbm(const mod::SimRequest &req) {
  const double sigma = req.vol.value_or(0.2);
  std::vector<double> dt;
  for (std::size_t j = 1; j < req.times.size(); ++j) dt.push_back(req.times[j] - req.times[j - 1]);
  const auto widths = pluss::make_series(dt, {static_cast<std::int64_t>(dt.size())}, req.config);
  const auto z = pluss::series::randn({req.paths, widths.numel()}, req.config, req.seed);
  const auto log_steps = z * widths.sqrt() * sigma + widths * (req.rate - req.dividend_yield - 0.5 * sigma * sigma);
  const auto start = pluss::series::full({req.paths, 1}, req.spot, req.config);
  return mod::Paths{.asset = start.unite({log_steps.cumsum(1).exp() * req.spot}, 1)};
}

mod::Paths show(const mod::SimRequest &req) {
  OutputEngine out;
  out.writeln("spot", req.spot, " rate", req.rate, " yield", req.dividend_yield, " paths", req.paths, " seed", req.seed);
  out.writeln("times:", req.times.size(), "points from", req.times.front(), "to", req.times.back());
  return gbm(req);
}

mod::Field make_field(mod::CustomModel model) {
  mod::Field field{.instrument = fin::instrument::make(fin::pricing::Call, 100.0, 1.0),
                   .market = fin::market::make(100.0, 0.03, 0.01),
                   .controls = {.engine = mod::Engine::MonteCarlo, .risk = mod::Risk::PriceOnly}};
  field.controls.mc.paths = 20000;
  field.controls.mc.steps = 12;
  field.controls.mc.seed = 7;
  field.custom = std::move(model);
  return field;
}

int main() {
  auto field = make_field({.name = "show", .simulate = show});
  field.price();
}
```

Output

```text
spot 100  rate 0.03  yield 0.01  paths 20000  seed 7
times: 13 points from 0 to 1
```

### Example 2

A Bermudan option puts its exercise dates into the grid, so read the step lengths from `times`.

```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace fin = pluss::subsp::math::finance;
namespace mod = fin::module;
using namespace pluss::tils;

// Geometric Brownian motion on the grid the Field asks for.
mod::Paths gbm(const mod::SimRequest &req) {
  const double sigma = req.vol.value_or(0.2);
  std::vector<double> dt;
  for (std::size_t j = 1; j < req.times.size(); ++j) dt.push_back(req.times[j] - req.times[j - 1]);
  const auto widths = pluss::make_series(dt, {static_cast<std::int64_t>(dt.size())}, req.config);
  const auto z = pluss::series::randn({req.paths, widths.numel()}, req.config, req.seed);
  const auto log_steps = z * widths.sqrt() * sigma + widths * (req.rate - req.dividend_yield - 0.5 * sigma * sigma);
  const auto start = pluss::series::full({req.paths, 1}, req.spot, req.config);
  return mod::Paths{.asset = start.unite({log_steps.cumsum(1).exp() * req.spot}, 1)};
}

mod::Field make_field(mod::CustomModel model) {
  mod::Field field{.instrument = fin::instrument::make(fin::pricing::Call, 100.0, 1.0),
                   .market = fin::market::make(100.0, 0.03, 0.01),
                   .controls = {.engine = mod::Engine::MonteCarlo, .risk = mod::Risk::PriceOnly}};
  field.controls.mc.paths = 20000;
  field.controls.mc.steps = 12;
  field.controls.mc.seed = 7;
  field.custom = std::move(model);
  return field;
}

int main() {
  auto field = make_field({.name = "grid", .simulate = [](const mod::SimRequest &req) {
    OutputEngine out;
    for (const double t : req.times) out.write(OutputEngine::format("{:.3f} ", t));
    out.writeln();
    return gbm(req);
  }});
  field.controls.mc.steps = 4;
  field.instrument = fin::instrument::bermudan(fin::pricing::Put, 100.0, 1.0, std::vector<double>{0.4, 0.7});
  field.price();
}
```

Output

```text
0.000 0.250 0.400 0.500 0.700 0.750 1.000 
```

### Example 3

With Greeks the simulator is called once per bumped market, always with the same seed. `vol` moves for vega.

```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace fin = pluss::subsp::math::finance;
namespace mod = fin::module;
using namespace pluss::tils;

// Geometric Brownian motion on the grid the Field asks for.
mod::Paths gbm(const mod::SimRequest &req) {
  const double sigma = req.vol.value_or(0.2);
  std::vector<double> dt;
  for (std::size_t j = 1; j < req.times.size(); ++j) dt.push_back(req.times[j] - req.times[j - 1]);
  const auto widths = pluss::make_series(dt, {static_cast<std::int64_t>(dt.size())}, req.config);
  const auto z = pluss::series::randn({req.paths, widths.numel()}, req.config, req.seed);
  const auto log_steps = z * widths.sqrt() * sigma + widths * (req.rate - req.dividend_yield - 0.5 * sigma * sigma);
  const auto start = pluss::series::full({req.paths, 1}, req.spot, req.config);
  return mod::Paths{.asset = start.unite({log_steps.cumsum(1).exp() * req.spot}, 1)};
}

mod::Field make_field(mod::CustomModel model) {
  mod::Field field{.instrument = fin::instrument::make(fin::pricing::Call, 100.0, 1.0),
                   .market = fin::market::make(100.0, 0.03, 0.01),
                   .controls = {.engine = mod::Engine::MonteCarlo, .risk = mod::Risk::PriceOnly}};
  field.controls.mc.paths = 20000;
  field.controls.mc.steps = 12;
  field.controls.mc.seed = 7;
  field.custom = std::move(model);
  return field;
}

int main() {
  auto field = make_field({.name = "bumps",
                           .simulate = [](const mod::SimRequest &req) {
                             OutputEngine out;
                             out.writeln(OutputEngine::format("spot {:.1f}  rate {:.4f}  T {:.4f}  vol {:.3f}  seed {}", req.spot, req.rate,
                                                              req.times.back(), req.vol.value_or(0.0), req.seed));
                             return gbm(req);
                           },
                           .vol = 0.2});
  field.controls.risk = mod::Risk::All;
  field.price();
}
```

Output

```text
spot 100.0  rate 0.0300  T 1.0000  vol 0.200  seed 7
spot 101.0  rate 0.0300  T 1.0000  vol 0.200  seed 7
spot 99.0  rate 0.0300  T 1.0000  vol 0.200  seed 7
spot 100.0  rate 0.0301  T 1.0000  vol 0.200  seed 7
spot 100.0  rate 0.0299  T 1.0000  vol 0.200  seed 7
spot 100.0  rate 0.0300  T 1.0027  vol 0.200  seed 7
spot 100.0  rate 0.0300  T 0.9973  vol 0.200  seed 7
spot 100.0  rate 0.0300  T 1.0000  vol 0.202  seed 7
spot 100.0  rate 0.0300  T 1.0000  vol 0.198  seed 7
```

### Example 4

`config` carries the dtype. Build every `Series` with it and the simulator works in whatever precision the caller asked for.

```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace fin = pluss::subsp::math::finance;
namespace mod = fin::module;
using namespace pluss::tils;

// Geometric Brownian motion on the grid the Field asks for.
mod::Paths gbm(const mod::SimRequest &req) {
  const double sigma = req.vol.value_or(0.2);
  std::vector<double> dt;
  for (std::size_t j = 1; j < req.times.size(); ++j) dt.push_back(req.times[j] - req.times[j - 1]);
  const auto widths = pluss::make_series(dt, {static_cast<std::int64_t>(dt.size())}, req.config);
  const auto z = pluss::series::randn({req.paths, widths.numel()}, req.config, req.seed);
  const auto log_steps = z * widths.sqrt() * sigma + widths * (req.rate - req.dividend_yield - 0.5 * sigma * sigma);
  const auto start = pluss::series::full({req.paths, 1}, req.spot, req.config);
  return mod::Paths{.asset = start.unite({log_steps.cumsum(1).exp() * req.spot}, 1)};
}

mod::Field make_field(mod::CustomModel model) {
  mod::Field field{.instrument = fin::instrument::make(fin::pricing::Call, 100.0, 1.0),
                   .market = fin::market::make(100.0, 0.03, 0.01),
                   .controls = {.engine = mod::Engine::MonteCarlo, .risk = mod::Risk::PriceOnly}};
  field.controls.mc.paths = 20000;
  field.controls.mc.steps = 12;
  field.controls.mc.seed = 7;
  field.custom = std::move(model);
  return field;
}

int main() {
  auto field = make_field({.name = "dtype", .simulate = [](const mod::SimRequest &req) {
    const auto paths = gbm(req);
    OutputEngine out;
    out.writeln("asset is float64:", paths.asset.scalar_type() == pluss::ScalarType::Float64);
    return paths;
  }});
  field.price();
}
```

Output

```text
asset is float64: true
```

## See Also

- [`CustomModel`](CustomModel.md): the model that receives it
- [`Paths`](Paths.md): what the simulator returns
