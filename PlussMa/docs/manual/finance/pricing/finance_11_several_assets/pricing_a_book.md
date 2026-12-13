<!-- generated from pricing_a_book.md.in by PlussMa/docs/tools/render_guide.py; edit the template -->

# Pricing a book of assets

[Back to Several assets](../finance_11_several_assets.md)

A `Fields` is given its assets as a dictionary of names and `Field`s, either at construction or with `add`, and `add(name, field)` also takes one asset at a time and returns the `Fields` so calls chain. [Building Fields](building_a_fields.md) covers all the ways to build one, including from a table of model parameters. `price()` validates every asset, prices each with its own model and engine, and returns a `Fields::Result`: a `module::Field::Result` per asset, read by name, and every price laid end to end.

```cpp
module::Fields::Fields(std::initializer_list<module::Fields::Entry> assets);
module::Fields &module::Fields::add(std::string name, module::Field field);
module::Fields &module::Fields::add(pluss::RangeView<module::Fields::Entry> assets);
bool module::Fields::contains(const std::string &name) const;
module::Field &module::Fields::at(const std::string &name);
void module::Fields::validate() const;
module::Fields::Result module::Fields::price(Config cfg = {}) const;
const module::Field::Result &module::Fields::Result::operator[](const std::string &name) const;
```

A name is unique and non-empty, and `add` with a name already present throws. `at` returns the asset's `Field` for reading or editing, and `operator[]` of the `Fields::Result` throws if no asset has that name. A book is built in one expression as a dictionary, `module::Fields fields{{"spx", spx_field}, {"ndx", ndx_field}}`, or added in one call, `fields.add({{"spx", spx_field}, {"ndx", ndx_field}})`; the dictionary keeps its order, and a list with a bad name adds nothing. Single adds still chain, `fields.add("spx", spx_field).add("ndx", ndx_field)`.

| `Fields::Result` | Meaning |
|---|---|
| `names` | the asset names, in the order they were added |
| `results` | one `module::Field::Result` per asset, parallel to `names`; `result["spx"]` is the entry of that name |
| `price` | every asset's prices as one `Series`, laid end to end |
| `offsets` | where each asset's prices start: asset *i* owns `price[offsets[i], offsets[i + 1])` |

## Different models side by side

The program prices a Black-Scholes index option, a three-strike Heston strip and an at-the-money Heston option with other parameters in one call, and reads each result by name. Each asset's Greeks are its own: the Black-Scholes asset has closed-form ones, and the Heston strips have none because they were built with `PriceOnly`.

```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace fin = pluss::subsp::math::finance;
namespace mod = fin::module;
namespace prc = fin::pricing;
using namespace pluss::tils;
using pluss::Series;

mod::Field black_scholes(double spot, double strike, double vol, double maturity = 1.0) {
  return mod::Field{.instrument = fin::instrument::make(prc::Call, strike, maturity), .market = fin::market::make(spot, 0.02, 0.01),
                    .model = fin::model::BlackScholes{.volatility = pluss::make_series({vol})}, .controls = {.engine = mod::Engine::Analytic}};
}
mod::Field heston(double spot, std::vector<double> strikes, std::vector<double> params = {1.5, 0.04, 0.3, -0.7, 0.04}) {
  return mod::Field{.instrument = {.type = prc::Call, .strike = pluss::make_series(strikes), .maturity = pluss::make_series({1.0})}, .market = fin::market::make(spot, 0.02, 0.0),
                    .model = fin::model::make(fin::model::Kind::Heston, params), .controls = {.engine = mod::Engine::Cos, .risk = mod::Risk::PriceOnly}};
}

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  mod::Fields fields{{"index", black_scholes(5000.0, 5000.0, 0.15)},
                   {"tech", heston(100.0, {90.0, 100.0, 110.0})},
                   {"calm", heston(100.0, {100.0}, {2.0, 0.09, 0.4, -0.5, 0.09})}};
  const auto result = fields.price();
  for (const auto &name : result.names) {
    out.writeln(name, result[name].price.items<double>(), " delta defined:", result[name].greeks.delta.defined());
  }
  out.writeln("all prices end to end:", result.price.items<double>());
  out.writeln("offsets:", result.offsets);
}
```

Output

```text
index [319.7605]  delta defined: true
tech [15.1137, 8.6281, 4.0596]  delta defined: false
calm [12.4770]  delta defined: false
all prices end to end: [319.7605, 15.1137, 8.6281, 4.0596, 12.4770]
offsets: [0, 1, 4, 5]
```

Each asset comes back under its name, with the prices of its own strip (one, three and one) and its own Greeks setting: only the Black-Scholes asset has a delta, since the Heston strips were built with `PriceOnly`. `result.price` holds the five prices end to end and `offsets` is `[0, 1, 4, 5]`: the strip `tech` owns entries 1 to 3.

## Changing one asset

`fields.at(name)` is the asset's own `Field`: change a member in place and price again. The program bumps the spot of one asset and switches another to a different engine; the third is untouched.

```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace fin = pluss::subsp::math::finance;
namespace mod = fin::module;
namespace prc = fin::pricing;
using namespace pluss::tils;
using pluss::Series;

mod::Field black_scholes(double spot, double strike, double vol, double maturity = 1.0) {
  return mod::Field{.instrument = fin::instrument::make(prc::Call, strike, maturity), .market = fin::market::make(spot, 0.02, 0.01),
                    .model = fin::model::BlackScholes{.volatility = pluss::make_series({vol})}, .controls = {.engine = mod::Engine::Analytic}};
}
mod::Field heston(double spot, std::vector<double> strikes, std::vector<double> params = {1.5, 0.04, 0.3, -0.7, 0.04}) {
  return mod::Field{.instrument = {.type = prc::Call, .strike = pluss::make_series(strikes), .maturity = pluss::make_series({1.0})}, .market = fin::market::make(spot, 0.02, 0.0),
                    .model = fin::model::make(fin::model::Kind::Heston, params), .controls = {.engine = mod::Engine::Cos, .risk = mod::Risk::PriceOnly}};
}

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(5));
  mod::Fields fields;
  fields.add("a", black_scholes(100.0, 100.0, 0.2)).add("b", black_scholes(100.0, 100.0, 0.2)).add("h", heston(100.0, {100.0}));
  const auto before = fields.price();
  fields.at("a").market.spot = pluss::make_series({105.0});
  fields.at("h").controls.engine = mod::Engine::Fft;
  const auto after = fields.price();
  for (const char *name : {"a", "b", "h"}) {
    out.writeln(name, before[name].price.items<double>(), "->", after[name].price.items<double>());
  }
}
```

Output

```text
a [8.34941] -> [11.35570]
b [8.34941] -> [8.34941]
h [8.62811] -> [8.62811]
```

Raising the spot of `a` from 100 to 105 moves its call from 8.3494 to 11.3557 and leaves `b`, an identical option, at 8.3494. Switching `h` from the COS to the FFT engine leaves its price at 8.6281 to five decimals: the two engines are independent computations of the same value.

## Smiles of every asset

`implied_vol()` prices the whole `Fields` and inverts each asset's prices, giving one `Series` per asset in the order they were added: a flat line for Black-Scholes and a skew for Heston.

```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace fin = pluss::subsp::math::finance;
namespace mod = fin::module;
namespace prc = fin::pricing;
using namespace pluss::tils;
using pluss::Series;

mod::Field black_scholes(double spot, double strike, double vol, double maturity = 1.0) {
  return mod::Field{.instrument = fin::instrument::make(prc::Call, strike, maturity), .market = fin::market::make(spot, 0.02, 0.01),
                    .model = fin::model::BlackScholes{.volatility = pluss::make_series({vol})}, .controls = {.engine = mod::Engine::Analytic}};
}
mod::Field heston(double spot, std::vector<double> strikes, std::vector<double> params = {1.5, 0.04, 0.3, -0.7, 0.04}) {
  return mod::Field{.instrument = {.type = prc::Call, .strike = pluss::make_series(strikes), .maturity = pluss::make_series({1.0})}, .market = fin::market::make(spot, 0.02, 0.0),
                    .model = fin::model::make(fin::model::Kind::Heston, params), .controls = {.engine = mod::Engine::Cos, .risk = mod::Risk::PriceOnly}};
}

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  mod::Fields fields;
  fields.add("flat", black_scholes(100.0, 100.0, 0.25)).add("heston", heston(100.0, {90.0, 100.0, 110.0}));
  const auto smiles = fields.implied_vol();
  for (std::size_t i = 0; i < smiles.size(); ++i) {
    out.writeln(fields.names()[i], smiles[i].items<double>());
  }
}
```

Output

```text
flat [0.2500]
heston [0.2099, 0.1926, 0.1768]
```

The Black-Scholes asset gives back its flat 25%, and the Heston strip its downward smile (21.0%, 19.3% and 17.7% at strikes 90, 100 and 110).

## Validation

A `Fields` validates every asset before it prices anything and reports all the problems of all the failing assets in one message, each line starting with the asset's name. Assets that are fine are not mentioned.

```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace fin = pluss::subsp::math::finance;
namespace mod = fin::module;
using namespace pluss::tils;

mod::Field option(double spot, double strike, double vol) {
  return mod::Field{.instrument = fin::instrument::make(fin::pricing::Call, strike, 1.0), .market = fin::market::make(spot, 0.02, 0.0),
                    .model = fin::model::BlackScholes{.volatility = pluss::make_series({vol})}, .controls = {.engine = mod::Engine::Analytic}};
}

int main() {
  OutputEngine out;
  mod::Fields fields{{"fine", option(100.0, 100.0, 0.2)}, {"negative spot", option(-1.0, 100.0, 0.2)}, {"zero strike and vol", option(100.0, 0.0, 0.0)}};
  try {
    (void)fields.price();
  } catch (const pluss::Error &e) {
    const std::string text(e.message());
    out.writeln(text);
  }
}
```

Output

```text
subsp::math::finance::module::Fields:
asset 'negative spot': subsp::math::finance::module::Field: market.spot must be > 0
asset 'zero strike and vol': subsp::math::finance::module::Field (2 problems):
  - instrument.strike must be > 0
  - model.BlackScholes.volatility must be > 0
```

The asset called `fine` is not mentioned. The two others are reported together, the second with both of its problems, so the whole book can be fixed in one pass.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="next-link" href="building_a_fields.html">
    <span class="label">Next</span>
    <span class="title">Building Fields</span>
  </a>
</div>
<!-- apiref:nav:end -->
