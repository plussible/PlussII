<!-- generated from implied_vol.md.in by PlussMa/docs/tools/render_guide.py; edit the template -->

<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 4b24cd33fca1 -->

# `module::Fields::implied_vol`

[Back to `module::Fields`](../Fields.md)

The Black-Scholes implied volatilities of every asset's own model prices.

## Signature

```cpp
std::vector<Series> module::Fields::implied_vol(const pricing::ImpliedVolOptions &options = {}, Config cfg = {}) const;
```

## What It Does

Prices the Fields with the batching of [`price`](price.md) and inverts each asset's prices with [`Field::implied_vol`](../../field/Field/implied_vol.md), returning one `Series` per asset in the order of adding, each with one entry per option of that asset. A Black-Scholes asset returns its own volatility; any other model returns its smile, the volatility that a Black-Scholes model would need to give the same price at each strike. Only European assets have a Black-Scholes implied volatility.

Call it to compare the smiles of the assets in a book on one scale, or to check that a model reproduces a quoted volatility. Where a price cannot be inverted (below the lower bound or above the upper bound for its parameters) the entry is NaN, as for the single-asset method.

For an asset with a [`CustomModel`](../../field/CustomModel.md) these are the implied volatilities of its own Monte Carlo prices.

## Parameters

`const pricing::ImpliedVolOptions &options`
: The root-finding settings: method, volatility bracket, tolerance, iteration limit; see [`ImpliedVolOptions`](../../implied/ImpliedVolOptions.md).

`Config cfg`
: Device and dtype of the results.

## Returns

One `Series` per asset, in the order of adding, each of the length of that asset's strike strip.

## Errors

Throws the report of [`validate`](validate.md) for an invalid asset, and the error of [`Field::implied_vol`](../../field/Field/implied_vol.md) for an asset it refuses: a Bermudan one, or an American one whose engine is neither Lattice nor Spectral.

## Practical Examples

### Example 1: a flat asset and a skewed one

A Black-Scholes asset returns its own 20% at every strike; a Heston asset with negative correlation returns a skew that falls with the strike.

```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace fin = pluss::subsp::math::finance;
namespace mod = fin::module;
using namespace pluss::tils;

static mod::Field bs(double spot, double strike, double vol, double maturity = 1.0) {
  return mod::Field{.instrument = fin::instrument::make(fin::pricing::Call, strike, maturity), .market = fin::market::make(spot, 0.02, 0.01),
                    .model = fin::model::BlackScholes{.volatility = pluss::make_series({vol})}, .controls = {.engine = mod::Engine::Analytic}};
}

static mod::Field heston(double spot, std::vector<double> strikes, mod::Engine engine = mod::Engine::Cos) {
  return mod::Field{.instrument = {.type = fin::pricing::Call, .strike = pluss::make_series(strikes), .maturity = pluss::make_series({1.0})}, .market = fin::market::make(spot, 0.02, 0.0),
                    .model = fin::model::make(fin::model::Kind::Heston, {1.5, 0.04, 0.3, -0.7, 0.04}), .controls = {.engine = engine, .risk = mod::Risk::PriceOnly}};
}

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(5));
  mod::Fields fields;
  fields.add("flat", bs(100.0, 100.0, 0.20)).add("smile", heston(100.0, {90.0, 100.0, 110.0}));
  const auto vols = fields.implied_vol();
  out.writeln("flat ", vols[0].items<double>());
  out.writeln("smile", vols[1].items<double>());
}
```

Output

```text
flat  [0.20000]
smile [0.20994, 0.19264, 0.17677]
```

### Example 2: the order of the assets

One series per asset, in the order of adding, whatever the strip lengths.

```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace fin = pluss::subsp::math::finance;
namespace mod = fin::module;
using namespace pluss::tils;

static mod::Field bs(double spot, double strike, double vol, double maturity = 1.0) {
  return mod::Field{.instrument = fin::instrument::make(fin::pricing::Call, strike, maturity), .market = fin::market::make(spot, 0.02, 0.01),
                    .model = fin::model::BlackScholes{.volatility = pluss::make_series({vol})}, .controls = {.engine = mod::Engine::Analytic}};
}

static mod::Field heston(double spot, std::vector<double> strikes, mod::Engine engine = mod::Engine::Cos) {
  return mod::Field{.instrument = {.type = fin::pricing::Call, .strike = pluss::make_series(strikes), .maturity = pluss::make_series({1.0})}, .market = fin::market::make(spot, 0.02, 0.0),
                    .model = fin::model::make(fin::model::Kind::Heston, {1.5, 0.04, 0.3, -0.7, 0.04}), .controls = {.engine = engine, .risk = mod::Risk::PriceOnly}};
}

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(5));
  mod::Fields fields;
  fields.add("two", heston(100.0, {95.0, 105.0})).add("one", bs(100.0, 100.0, 0.30)).add("three", heston(90.0, {80.0, 90.0, 100.0}));
  const auto vols = fields.implied_vol();
  for (std::size_t i = 0; i < fields.size(); ++i) out.writeln(fields.names()[i], vols[i].numel(), "volatilities");
}
```

Output

```text
two 2 volatilities
one 1 volatilities
three 3 volatilities
```

### Example 3: tightening the solver

The options apply to every asset; a tighter tolerance and a named method change how the volatility is found, not what it is.

```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace fin = pluss::subsp::math::finance;
namespace mod = fin::module;
using namespace pluss::tils;

static mod::Field bs(double spot, double strike, double vol, double maturity = 1.0) {
  return mod::Field{.instrument = fin::instrument::make(fin::pricing::Call, strike, maturity), .market = fin::market::make(spot, 0.02, 0.01),
                    .model = fin::model::BlackScholes{.volatility = pluss::make_series({vol})}, .controls = {.engine = mod::Engine::Analytic}};
}

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(10));
  mod::Fields fields;
  fields.add("flat", bs(100.0, 100.0, 0.20));
  fin::pricing::ImpliedVolOptions options;
  options.method = fin::pricing::ImpliedVolMethod::Brent;
  options.tolerance = 1e-12;
  out.writeln("default", fields.implied_vol()[0].items<double>(), " Brent at 1e-12", fields.implied_vol(options)[0].items<double>());
}
```

Output

```text
default [0.2000000000]  Brent at 1e-12 [0.2000000000]
```

### Example 4: the round trip

Black-Scholes prices inverted give back the volatility that produced them, for each asset.

```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace fin = pluss::subsp::math::finance;
namespace mod = fin::module;
using namespace pluss::tils;

static mod::Field bs(double spot, double strike, double vol, double maturity = 1.0) {
  return mod::Field{.instrument = fin::instrument::make(fin::pricing::Call, strike, maturity), .market = fin::market::make(spot, 0.02, 0.01),
                    .model = fin::model::BlackScholes{.volatility = pluss::make_series({vol})}, .controls = {.engine = mod::Engine::Analytic}};
}

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(8));
  mod::Fields fields;
  fields.add("a", bs(100.0, 100.0, 0.15)).add("b", bs(100.0, 110.0, 0.35)).add("c", bs(90.0, 80.0, 0.50));
  const auto vols = fields.implied_vol();
  out.writeln(vols[0].items<double>(), vols[1].items<double>(), vols[2].items<double>());
}
```

Output

```text
[0.15000000] [0.35000000] [0.50000000]
```

### Example 5: the errors

An American asset priced with an engine other than Lattice or Spectral cannot be inverted, and the whole call is refused.

```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace fin = pluss::subsp::math::finance;
namespace mod = fin::module;
using namespace pluss::tils;

static mod::Field bs(double spot, double strike, double vol, double maturity = 1.0) {
  return mod::Field{.instrument = fin::instrument::make(fin::pricing::Call, strike, maturity), .market = fin::market::make(spot, 0.02, 0.01),
                    .model = fin::model::BlackScholes{.volatility = pluss::make_series({vol})}, .controls = {.engine = mod::Engine::Analytic}};
}

static mod::Field american_put(double spot) {
  return mod::Field{.instrument = fin::instrument::american(fin::pricing::Put, 100.0, 1.0), .market = fin::market::make(spot, 0.02, 0.01),
                    .model = fin::model::BlackScholes{.volatility = pluss::make_series({0.25})}, .controls = {.engine = mod::Engine::Analytic}};
}

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(5));
  const auto report = [&](const auto &call) {
    try {
      call();
    } catch (const pluss::Error &e) {
      out.writeln(e.message());
    }
  };
  mod::Fields fields;
  fields.add("european", bs(100.0, 100.0, 0.20)).add("american", american_put(100.0));
  report([&] { (void)fields.implied_vol(); });
}
```

Output

```text
subsp::math::finance::module::Fields:
asset 'american': subsp::math::finance::module::Field: controls.engine Analytic prices European exercise only; American and Bermudan options need the MonteCarlo engine (any model) or the Lattice or Spectral engine (BlackScholes) or the Pde engine (Heston)
```

### Example 6: an asset with your own model

The custom asset simulates a constant volatility of 0.25, so its implied volatility comes back close to that.

```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace fin = pluss::subsp::math::finance;
namespace mod = fin::module;
using namespace pluss::tils;

// A simulator of your own: geometric Brownian motion on the grid it is given.
mod::Paths gbm(const mod::SimRequest &req) {
  const double sigma = req.vol.value_or(0.25);
  std::vector<double> dt;
  for (std::size_t j = 1; j < req.times.size(); ++j) dt.push_back(req.times[j] - req.times[j - 1]);
  const auto widths = pluss::make_series(dt, {static_cast<std::int64_t>(dt.size())}, req.config);
  const auto z = pluss::series::randn({req.paths, widths.numel()}, req.config, req.seed);
  const auto log_steps = z * widths.sqrt() * sigma + widths * (req.rate - req.dividend_yield - 0.5 * sigma * sigma);
  const auto start = pluss::series::full({req.paths, 1}, req.spot, req.config);
  return mod::Paths{.asset = start.unite({log_steps.cumsum(1).exp() * req.spot}, 1)};
}

// One asset on a built-in model, priced in closed form.
mod::Field built_in(double spot) {
  return {.instrument = fin::instrument::make(fin::pricing::Call, spot, 1.0),
          .market = fin::market::make(spot, 0.03, 0.0),
          .model = fin::model::BlackScholes{.volatility = pluss::make_series({0.2})},
          .controls = {.engine = mod::Engine::Analytic, .risk = mod::Risk::PriceOnly}};
}

// One asset on your own model.
mod::Field own(double spot) {
  mod::Field field{.instrument = fin::instrument::make(fin::pricing::Call, spot, 1.0),
                   .market = fin::market::make(spot, 0.03, 0.0),
                   .controls = {.engine = mod::Engine::MonteCarlo, .risk = mod::Risk::PriceOnly}};
  field.controls.mc.paths = 20000;
  field.controls.mc.steps = 12;
  field.controls.mc.seed = 11;
  field.custom = mod::CustomModel{.name = "my model", .simulate = gbm};
  return field;
}

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  mod::Fields book{{"index", built_in(100.0)}, {"exotic", own(50.0)}};
  const auto vols = book.implied_vol();

  for (std::size_t i = 0; i < vols.size(); ++i) out.writeln(book.names()[i], vols[i].items<double>()[0]);
}
```

Output

```text
index 0.2000
exotic 0.2502
```

## See Also

- [`Fields`](../Fields.md): the class
- [`Field::implied_vol`](../../field/Field/implied_vol.md): the single-asset method
- [`price`](price.md): prices first

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="from_model_params.html">
    <span class="label">Previous</span>
    <span class="title">from_model_params</span>
  </a>
  <a class="next-link" href="names.html">
    <span class="label">Next</span>
    <span class="title">names</span>
  </a>
</div>
<!-- apiref:nav:end -->
