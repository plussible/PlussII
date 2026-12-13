<!-- generated from CustomModel.md.in by PlussMa/docs/tools/render_guide.py; edit the template -->

# `module::CustomModel`

A model of your own, given to a [`Field`](Field.md) as a function that simulates it.

Put one in `field.custom` and the `Field` uses it instead of `field.model` for `price()`, `simulate()` and `simulate_paths()`. Everything else is done for you: the time grid, one simulation for a strip of strikes, the exercise rule of American and Bermudan options, and the Greeks. The simulator must produce paths under the pricing measure. The engine must be `Engine::MonteCarlo`. The guide chapter [Your own model](../../../manual/finance/pricing/finance_06_the_pricing_field/custom_models.md) walks through full programs.

## Fields

### `name`

`std::string`, default `"Custom"`.

What `field.model_name()` returns, and what error messages call the model.

### `simulate`

`std::function<module::Paths(const module::SimRequest&)>`, required.

The simulator. It receives a [`SimRequest`](SimRequest.md) and returns [`Paths`](Paths.md) with `asset` shaped `[paths, times]`, starting at the requested spot, and optionally `state` shaped `[paths, times, factors]`. It may be a function, a lambda or an object. A `Fields` priced in parallel may call it from several threads at once.

### `validate`

`std::function<void()>`, default empty.

Checks your own parameters and throws `pluss::Error` if one is wrong. Called before every price.

### `vol`

`std::optional<double>`, default empty.

A positive volatility level that your simulator reads from `request.vol`. Set it and `Risk::All` can compute vega, by moving it up and down. Without it vega is not defined.

## Practical Examples

### Example 1

Name a simulator and price a strip of strikes from one simulation.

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
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  auto field = make_field({.name = "GBM by hand", .simulate = gbm});
  field.instrument.strike = pluss::make_series({90.0, 100.0, 110.0});

  out.writeln("model:", field.model_name());
  out.writeln("prices:", field.price().price.items<double>());
}
```

Output

```text
model: GBM by hand
prices: [14.5748, 8.7926, 4.8767]
```

### Example 2

A lambda can carry the parameters. `validate` rejects a bad one before anything is simulated.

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
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const double jump = -1.5;  // a fraction of the price: below -1 makes no sense
  auto field = make_field({.name = "with a jump",
                           .simulate = gbm,
                           .validate = [jump] { PLUSS_CHECK(jump > -1.0, "jump must be above -1"); }});
  try {
    field.price();
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
}
```

Output

```text
jump must be above -1
```

### Example 3

With `vol` set, the Greeks include vega.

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
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  auto field = make_field({.name = "GBM by hand", .simulate = gbm, .vol = 0.2});
  field.controls.risk = mod::Risk::All;
  const auto result = field.price();

  out.writeln("price:", result.price.items<double>()[0]);
  out.writeln("delta:", result.greeks.delta.items<double>()[0]);
  out.writeln("vega: ", result.greeks.vega.items<double>()[0]);
}
```

Output

```text
price: 8.7926
delta: 0.5695
vega:  38.5636
```

### Example 4

The `Field` checks what the simulator returns. Here the paths do not start at the spot.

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
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  auto field = make_field({.name = "broken", .simulate = [](const mod::SimRequest &req) {
    const auto times = static_cast<std::int64_t>(req.times.size());
    return mod::Paths{.asset = pluss::series::full({req.paths, times}, req.spot + 1.0, req.config)};
  }});
  try {
    field.price();
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
}
```

Output

```text
finance::module::Field custom Monte Carlo: every asset path must start at the requested spot
```

## See Also

- [`SimRequest`](SimRequest.md): what the simulator receives
- [`Paths`](Paths.md): what it returns
- [`Field`](Field.md): holds it in `custom`
