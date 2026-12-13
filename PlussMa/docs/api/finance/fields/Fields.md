<!-- generated from Fields.md.in by PlussMa/docs/tools/render_guide.py; edit the template -->

# `module::Fields`

Named single-asset Fields priced together, with assets that can share a call merged into one vectorised call.

## Signature

```cpp
module::Fields::Fields();
module::Fields::Fields(std::initializer_list<module::Fields::Entry> assets);
explicit module::Fields::Fields(pluss::RangeView<module::Fields::Entry> assets);
static module::Fields module::Fields::from_model_params(const module::Fields::Parameters &parameters);
module::Fields &module::Fields::add(std::string name, module::Field field);
module::Fields &module::Fields::add(pluss::RangeView<module::Fields::Entry> assets);
module::Fields::Result module::Fields::price(Config cfg = {}) const;
module::Fields::Paths module::Fields::simulate_paths(Config cfg = {}) const;
bool module::Fields::parallel = true;
Series module::Fields::price_corr = pluss::series::undefined();
Series module::Fields::var_corr = pluss::series::undefined();
Series module::Fields::price_var_cross = pluss::series::undefined();
```

## Construction

A `Fields` holds assets, each a complete single-asset [`Field`](../field/Field.md) stored by value under a unique name, so each keeps its own market, model and engine; the `Fields` adds the names, one `price` over all of them, and the batching that makes a book cheap. There are three ways to fill one, and the order of the assets is the order of every result.

- **A dictionary at construction**, with no `add`: `module::Fields book{{{{"spx", spx}}, {{"ndx", ndx}}}}`, written like a map literal. See [`Fields::Fields`](Fields/Fields.md). A list of entries built in a loop (a `std::vector<module::Fields::Entry>`, where an `Entry` is a name and a Field) is passed the same way.
- **`add`**, one asset at a time (`fields.add("spx", spx)`, which returns the Fields so calls chain) or a dictionary at once (`fields.add({{{{"spx", spx}}, {{"ndx", ndx}}}})`), so a book of many assets does not need a long chain. A dictionary is all or none. See [`add`](Fields/add.md).
- **From model parameters**, [`Fields::from_model_params`](Fields/from_model_params.md), when the assets are of any of the six models and the numbers are columns of a table: no Field is written, and the correlations come with the table. See [`Fields::Parameters`](Parameters.md).

The dictionary is an ordered list of pairs and not a `std::map`: the order matters because the correlation matrices are indexed by it, and a map would reorder the assets by name.

## Public members

The four public members configure how the Fields runs and how its assets are related. They are plain data: set them before calling `price` or `simulate_paths`.

### `parallel`

`bool`, default `true`.

Whether the independent engine calls of a `price` run on several threads, one call per task. It never changes the numbers: each call writes only its own assets' results, so the output is identical bit for bit either way. Set it to `false` to price on the calling thread, for example when the caller already manages its own threads.

```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace fin = pluss::subsp::math::finance;
namespace mod = fin::module;
using namespace pluss::tils;

static mod::Field american_put(double spot) {
  return mod::Field{.instrument = fin::instrument::american(fin::pricing::Put, 100.0, 1.0), .market = fin::market::make(spot, 0.02, 0.01),
                    .model = fin::model::BlackScholes{.volatility = pluss::make_series({0.25})}, .controls = {.engine = mod::Engine::Lattice}};
}

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(5));
  mod::Fields fields;
  out.writeln("default", fields.parallel);
  fields.add("a", american_put(100.0)).add("b", american_put(90.0));
  const auto threaded = fields.price();
  fields.parallel = false;
  const auto serial = fields.price();
  out.writeln("identical prices:", threaded.price.items<double>() == serial.price.items<double>());
}
```

Output

```text
default true
identical prices: true
```

### `price_corr`

`Series`, default `undefined`.

The `[assets, assets]` correlation matrix of the price shocks, in the order the assets were added, used by [`simulate_paths`](Fields/simulate_paths.md). It must be symmetric and positive definite with a unit diagonal. Undefined means the assets' price shocks are independent. It does not affect `price`: each asset's own law is the same whatever the correlation, so only payoffs on several assets depend on it. The program sets 0.6 between two assets and measures the sample correlation of their price shocks.

```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace fin = pluss::subsp::math::finance;
namespace mod = fin::module;
using namespace pluss::tils;

static mod::Field heston_mc(double spot, double strike) {
  mod::Field f{.instrument = {.type = fin::pricing::Call, .strike = pluss::make_series({strike}), .maturity = pluss::make_series({1.0})}, .market = fin::market::make(spot, 0.02, 0.0),
               .model = fin::model::make(fin::model::Kind::Heston, {1.5, 0.04, 0.3, -0.7, 0.04}), .controls = {.engine = mod::Engine::MonteCarlo, .risk = mod::Risk::PriceOnly}};
  f.controls.mc.paths = 20000;
  f.controls.mc.steps = 20;
  f.controls.mc.seed = 3;
  return f;
}

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const auto corr = [](const pluss::Series &a, const pluss::Series &b) { return a.mul(b).mean().item<double>(); };
  mod::Fields fields;
  fields.add("a", heston_mc(100.0, 100.0)).add("b", heston_mc(90.0, 90.0));
  fields.price_corr = pluss::make_series({1.0, 0.6, 0.6, 1.0}, {2, 2});
  const auto p = fields.simulate_paths();
  out.writeln("sample correlation of the price shocks", corr(p.asset_shocks.select(2, 0), p.asset_shocks.select(2, 1)));
}
```

Output

```text
sample correlation of the price shocks 0.6017
```

### `var_corr`

`Series`, default `undefined`.

The `[assets, assets]` correlation matrix of the variance shocks `dW^v` of the assets, with the same requirements: the correlation between the variance Brownians themselves. Within an asset the price and variance shocks keep the correlation ρ of its model, so each variance shock is ρ times its own price shock plus an independent remainder. From `price_corr` and the ρ of each asset the cross terms are built (corr(price_a, variance_b) = ρ_b R_s[a, b]) and the remainders are correlated so that the variance shocks correlate by exactly this matrix, which needs it to be one that `price_corr` and the ρ allow: with independent prices, two assets with ρ = −0.7 can have variance shocks correlated at most 0.51. A larger value is refused by `simulate_paths`, naming `var_corr`; set `price_var_cross` to give the cross terms yourself. Undefined means the variance shocks carry only what the price correlation implies, ρₐρ_b R_s[a, b]. The program sets 0.4 on two assets with independent prices and measures the variance shocks.

```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace fin = pluss::subsp::math::finance;
namespace mod = fin::module;
using namespace pluss::tils;

static mod::Field heston_mc(double spot, double strike) {
  mod::Field f{.instrument = {.type = fin::pricing::Call, .strike = pluss::make_series({strike}), .maturity = pluss::make_series({1.0})}, .market = fin::market::make(spot, 0.02, 0.0),
               .model = fin::model::make(fin::model::Kind::Heston, {1.5, 0.04, 0.3, -0.7, 0.04}), .controls = {.engine = mod::Engine::MonteCarlo, .risk = mod::Risk::PriceOnly}};
  f.controls.mc.paths = 20000;
  f.controls.mc.steps = 20;
  f.controls.mc.seed = 3;
  return f;
}

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const auto corr = [](const pluss::Series &a, const pluss::Series &b) { return a.mul(b).mean().item<double>(); };
  mod::Fields fields;
  fields.add("a", heston_mc(100.0, 100.0)).add("b", heston_mc(90.0, 90.0));
  fields.var_corr = pluss::make_series({1.0, 0.4, 0.4, 1.0}, {2, 2});
  const auto p = fields.simulate_paths();
  out.writeln("variance a with variance b", corr(p.vol_shocks.select(2, 0), p.vol_shocks.select(2, 1)), " (0.4, from independent prices)");
}
```

Output

```text
variance a with variance b 0.4006  (0.4, from independent prices)
```

### `price_var_cross`

`Series`, default `undefined`.

An optional `[assets, assets]` cross correlation between the price shock of asset a and the variance shock of asset b. When it is undefined the cross terms are built from the model correlations: corr(price_a, variance_b) = ρ_b R_s[a, b]. When it is defined, the off-diagonal entries are the cross correlations, each diagonal entry is replaced by the asset's own ρ whatever value is given, and the price, variance and cross blocks together must form one positive-definite matrix. The program sets 0.1 for both off-diagonal entries and measures it; the second part sets an impossible cross correlation and shows the refusal.

```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace fin = pluss::subsp::math::finance;
namespace mod = fin::module;
using namespace pluss::tils;

static mod::Field heston_mc(double spot, double strike) {
  mod::Field f{.instrument = {.type = fin::pricing::Call, .strike = pluss::make_series({strike}), .maturity = pluss::make_series({1.0})}, .market = fin::market::make(spot, 0.02, 0.0),
               .model = fin::model::make(fin::model::Kind::Heston, {1.5, 0.04, 0.3, -0.7, 0.04}), .controls = {.engine = mod::Engine::MonteCarlo, .risk = mod::Risk::PriceOnly}};
  f.controls.mc.paths = 20000;
  f.controls.mc.steps = 20;
  f.controls.mc.seed = 3;
  return f;
}

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const auto report = [&](const auto &call) {
    try {
      call();
    } catch (const pluss::Error &e) {
      out.writeln(e.message());
    }
  };
  const auto corr = [](const pluss::Series &a, const pluss::Series &b) { return a.mul(b).mean().item<double>(); };
  mod::Fields fields;
  fields.add("a", heston_mc(100.0, 100.0)).add("b", heston_mc(90.0, 90.0));
  fields.price_var_cross = pluss::make_series({-0.7, 0.1, 0.1, -0.7}, {2, 2});
  const auto p = fields.simulate_paths();
  out.writeln("price a with variance b", corr(p.asset_shocks.select(2, 0), p.vol_shocks.select(2, 1)), " price b with variance a", corr(p.asset_shocks.select(2, 1), p.vol_shocks.select(2, 0)));
  fields.price_var_cross = pluss::make_series({-0.7, 0.99, 0.99, -0.7}, {2, 2});
  report([&] { (void)fields.simulate_paths(); });
}
```

Output

```text
price a with variance b 0.0992  price b with variance a 0.0999
subsp::math::finance::module::Fields::simulate_paths: the joint correlation of the price and variance shocks (price_corr, var_corr, price_var_cross and rho) must be positive definite
```

## Methods

| Method | What it does |
|---|---|
| [`Fields`](Fields/Fields.md) | Builds an empty Fields, or one from a dictionary of assets. |
| [`from_model_params`](Fields/from_model_params.md) | Builds a Fields collection of assets of any model from a table of model parameters. |
| [`add`](Fields/add.md) | Adds a Field, or a dictionary of Fields, to the Fields under unique names. |
| [`at`](Fields/at.md) | Returns the Field of one asset, by name, for reading or editing. |
| [`operator[]`](Fields/operator_index.md) | The same as `at`, written as an index. |
| [`contains`](Fields/contains.md) | Tells whether an asset of that name is in the Fields. |
| [`names`](Fields/names.md) | The names of the assets, in the order they were added. |
| [`size`](Fields/size.md) | The number of assets. |
| [`batches`](Fields/batches.md) | Counts the calls price would make: assets that share a call count once. |
| [`validate`](Fields/validate.md) | Validates every asset and reports all problems together, each naming its asset. |
| [`price`](Fields/price.md) | Prices every asset, merging assets that can share a call, and returns a result per asset. |
| [`implied_vol`](Fields/implied_vol.md) | The Black-Scholes implied volatilities of every asset's own model prices. |
| [`simulate_paths`](Fields/simulate_paths.md) | Simulates all assets together (all six models can be mixed), correlated across assets, in one vectorised pass. |

## Practical Examples

### Example 1: a book of two assets

Two Black-Scholes assets given as a dictionary at construction, priced in one call.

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
  out.print_defaults(PrintOptions{}.fixed(5));
  mod::Fields fields{{"spx", bs(100.0, 100.0, 0.20)}, {"ndx", bs(90.0, 95.0, 0.30)}};
  const auto result = fields.price();
  out.writeln("assets", fields.names(), " engine calls", fields.batches());
  out.writeln("spx", result["spx"].price.items<double>(), " ndx", result["ndx"].price.items<double>());
}
```

Output

```text
assets [spx, ndx]  engine calls 1
spx [8.34941]  ndx [8.97264]
```

### Example 2: different models and engines

The assets keep their own models and engines: a closed-form asset, a Heston strip on the COS engine and an American put on the lattice.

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

static mod::Field american_put(double spot) {
  return mod::Field{.instrument = fin::instrument::american(fin::pricing::Put, 100.0, 1.0), .market = fin::market::make(spot, 0.02, 0.01),
                    .model = fin::model::BlackScholes{.volatility = pluss::make_series({0.25})}, .controls = {.engine = mod::Engine::Lattice}};
}

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  mod::Fields fields{{"flat", bs(100.0, 100.0, 0.20)}, {"smile", heston(100.0, {90.0, 100.0, 110.0})}, {"american", american_put(100.0)}};
  const auto result = fields.price();
  for (const auto &name : fields.names()) out.writeln(name, result[name].price.items<double>());
}
```

Output

```text
flat [8.3494]
smile [15.1137, 8.6281, 4.0596]
american [9.4120]
```

### Example 3: reading and editing the book

Look an asset up, change an input in place and reprice: only that asset moves.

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
  out.print_defaults(PrintOptions{}.fixed(5));
  mod::Fields fields;
  fields.add("a", bs(100.0, 100.0, 0.20)).add("b", bs(100.0, 100.0, 0.20));
  out.writeln("size", fields.size(), " contains a:", fields.contains("a"));
  fields["a"].market.spot = pluss::make_series({105.0});
  const auto result = fields.price();
  out.writeln("a", result["a"].price.items<double>(), " b", result["b"].price.items<double>());
}
```

Output

```text
size 2  contains a: true
a [11.35570]  b [8.34941]
```

### Example 4: from a table of model parameters

Two Heston assets from columns of numbers, with the price correlation: no Field is written. The variance shocks follow from the price correlation through each asset's own rho.

```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace fin = pluss::subsp::math::finance;
namespace mod = fin::module;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(3));
  mod::Fields::Parameters p;
  p.spot = {100.0, 90.0};
  p.kappa = {1.5};
  p.theta = {0.04};
  p.sigma = {0.3};
  p.rho = {-0.7};
  p.v0 = {0.04};
  p.price_corr = pluss::make_series({1.0, 0.6, 0.6, 1.0}, {2, 2});
  p.controls.mc.paths = 20000;
  p.controls.mc.steps = 20;
  p.controls.mc.seed = 3;
  const mod::Fields fields = mod::Fields::from_model_params(p);
  const auto paths = fields.simulate_paths();
  out.writeln(fields.names(), " price shocks correlate at", paths.asset_shocks.select(2, 0).mul(paths.asset_shocks.select(2, 1)).mean().item<double>(), "(0.6)");
}
```

Output

```text
[asset1, asset2]  price shocks correlate at 0.602 (0.6)
```

### Example 5: many assets in one call

A list of entries built in a loop is added in one call, instead of a chain of calls.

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
  out.print_defaults(PrintOptions{}.fixed(5));
  std::vector<mod::Fields::Entry> entries;
  for (int i = 0; i < 6; ++i) entries.emplace_back("strike" + std::to_string(80 + 10 * i), bs(100.0, 80.0 + 10.0 * i, 0.25));
  mod::Fields fields;
  fields.add(entries);
  const auto result = fields.price();
  out.writeln(fields.names(), " engine calls", fields.batches());
  for (const auto &name : fields.names()) out.write(result[name].price.items<double>()[0], " ");
  out.writeln();
}
```

Output

```text
[strike80, strike90, strike100, strike110, strike120, strike130]  engine calls 1
22.66230  15.67347  10.30002  6.46844  3.90788  2.28627  
```

## Changelog

- **0.1**: initial documented surface.

## See Also

[`Fields::Result`](Result.md) is what `price` returns and [`Fields::Paths`](Paths.md) what `simulate_paths` returns; [`Field`](../field/Field.md) is the single-asset object each asset is.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="next-link" href="Result.html">
    <span class="label">Next</span>
    <span class="title">Result</span>
  </a>
</div>
<!-- apiref:nav:end -->

<!-- apiref:toctree:start -->
```{toctree}
:maxdepth: 1
:hidden:

Fields/Introduction
Fields/Fields
Fields/add
Fields/at
Fields/batches
Fields/contains
Fields/from_model_params
Fields/implied_vol
Fields/names
Fields/operator_index
Fields/price
Fields/simulate_paths
Fields/size
Fields/validate
Parameters
Paths
Result
```
<!-- apiref:toctree:end -->
