<!-- generated from add.md.in by PlussMa/docs/tools/render_guide.py; edit the template -->

<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: c14b28d30156 -->

# `module::Fields::add`

[Back to `module::Fields`](../Fields.md)

Adds a Field, or a dictionary of Fields, to the Fields under unique names.

## Signature

```cpp
module::Fields &module::Fields::add(std::string name, module::Field field);
module::Fields &module::Fields::add(pluss::RangeView<module::Fields::Entry> assets);
```

## What It Does

Appends `field` and returns the `Fields`, so calls chain. The Field is stored by value: the Fields keeps its own copy, so editing the original afterwards does not change the asset (reach the stored one with [`at`](at.md)). The name identifies the asset in [`at`](at.md), in a [`Fields::Result`](../Result.md) and in validation messages. The order of adding is the order of every result, of [`names`](names.md) and of the asset axis of a [`Fields::Paths`](../Paths.md).

The second overload adds several assets at once, in the order given, from a dictionary written in braces, `fields.add({{"spx", spx}, {"ndx", ndx}})`, or from any contiguous list of [`module::Fields::Entry`](Fields.md) (a name and a Field), such as a `std::vector` built in a loop. It is all or none: the whole list is checked first, and if any name is empty, appears twice in the list or is already in the Fields, nothing is added. Use it whenever there are more than two or three assets, so a book is not a long chain of `add` calls; a dictionary given at construction (see [`Fields`](Fields.md)) is the same without the empty Fields first.

Call the single-asset form once per asset when assets arrive one at a time. A Field is added without being checked: a Field that cannot be priced is accepted here and reported by [`validate`](validate.md) or by `price`, which names it.

A `Field` whose `custom` holds a [`CustomModel`](../../field/CustomModel.md) is added like any other, so a book can mix built-in and custom assets.

## Parameters

`std::string name`
: A non-empty name, unique within the Fields. Names are case sensitive.

`module::Field field`
: A complete single-asset Field. It is copied.

`pluss::RangeView<module::Fields::Entry> assets`
: The assets as `{name, field}` pairs, in the order they are to be added. The list is only read.

## Returns

The Fields itself, so calls chain.

## Errors

Throws `subsp::math::finance::module::Fields::add: the asset name must not be empty` for an empty name, and `subsp::math::finance::module::Fields::add: there is already an asset named '<name>'` for a repeated one. Nothing is added in either case. The list overload throws the same two, and `subsp::math::finance::module::Fields::add: the asset name '<name>' appears twice in the list` for a name repeated within the list; it leaves the Fields unchanged.

## Practical Examples

### Example 1: two assets in one chain

`add` returns the Fields, so a book is built in one expression.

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
  fields.add("spx", bs(100.0, 100.0, 0.20)).add("ndx", bs(90.0, 95.0, 0.30));
  out.writeln("assets", fields.size(), fields.names());
}
```

Output

```text
assets 2 [spx, ndx]
```

### Example 2: different models in one fields

The assets need nothing in common: a Black-Scholes asset on the analytic engine and a Heston asset on the COS engine.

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
  const auto result = fields.price();
  out.writeln("flat ", result["flat"].price.items<double>());
  out.writeln("smile", result["smile"].price.items<double>());
}
```

Output

```text
flat  [8.34941]
smile [15.11367, 8.62811, 4.05957]
```

### Example 3: the order of adding is the order of results

Results follow the order of adding, whatever the names sort like.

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
  fields.add("zeta", bs(100.0, 100.0, 0.20)).add("alpha", bs(100.0, 110.0, 0.20)).add("mid", bs(100.0, 90.0, 0.20));
  const auto result = fields.price();
  out.writeln("names  ", result.names);
  out.writeln("prices ", result.price.items<double>());
  out.writeln("offsets", result.offsets);
}
```

Output

```text
names   [zeta, alpha, mid]
prices  [8.34941, 4.56424, 14.05170]
offsets [0, 1, 2, 3]
```

### Example 4: the field is copied

Changing the Field after `add` does not change the asset in the Fields; `at` reaches the stored copy.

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
  mod::Field field = bs(100.0, 100.0, 0.20);
  mod::Fields fields;
  fields.add("a", field);
  field.market.spot = pluss::make_series({150.0});
  out.writeln("original after the edit", field.price().price.items<double>());
  out.writeln("stored asset            ", fields.price()["a"].price.items<double>());
}
```

Output

```text
original after the edit [50.65308]
stored asset             [8.34941]
```

### Example 5: the errors

An empty name and a repeated name are refused, and the Fields keeps only the assets that were added.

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
  const auto report = [&](const auto &call) {
    try {
      call();
    } catch (const pluss::Error &e) {
      out.writeln(e.message());
    }
  };
  mod::Fields fields;
  fields.add("a", bs(100.0, 100.0, 0.20));
  report([&] { fields.add("", bs(100.0, 100.0, 0.20)); });
  report([&] { fields.add("a", bs(100.0, 110.0, 0.20)); });
  out.writeln("size", fields.size());
}
```

Output

```text
subsp::math::finance::module::Fields::add: the asset name must not be empty
subsp::math::finance::module::Fields::add: there is already an asset named 'a'
size 1
```

### Example 6: a dictionary of assets

Several assets added in one call, written like a map literal; the order is the order of the braces.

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
  fields.add({{"spx", bs(100.0, 100.0, 0.20)}, {"ndx", bs(90.0, 95.0, 0.30)}, {"rut", bs(50.0, 55.0, 0.35, 0.5)}});
  out.writeln(fields.names(), " engine calls", fields.batches());
  const auto result = fields.price();
  for (const auto &name : fields.names()) out.writeln(name, result[name].price.items<double>());
}
```

Output

```text
[spx, ndx, rut]  engine calls 1
spx [8.34941]
ndx [8.97264]
rut [3.11588]
```

### Example 7: a dictionary after a single add

The two forms mix, and the dictionary form returns the Fields so it chains.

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
  fields.add("first", bs(100.0, 100.0, 0.20)).add({{"second", bs(90.0, 95.0, 0.30)}, {"third", bs(80.0, 85.0, 0.25)}}).add("fourth", bs(70.0, 70.0, 0.20));
  out.writeln(fields.names());
}
```

Output

```text
[first, second, third, fourth]
```

### Example 8: a list built in a loop

A std::vector of entries built from data is added in one call.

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
  for (const double vol : {0.15, 0.20, 0.25, 0.30}) entries.emplace_back("vol" + std::to_string(static_cast<int>(vol * 100)), bs(100.0, 100.0, vol));
  mod::Fields fields;
  fields.add(entries);
  const auto result = fields.price();
  for (const auto &name : fields.names()) out.writeln(name, result[name].price.items<double>());
}
```

Output

```text
vol15 [6.39521]
vol20 [8.34941]
vol25 [10.30002]
vol30 [12.24520]
```

### Example 9: all or nothing

A list with one bad entry adds none of its assets: the Fields is as it was.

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
  const auto report = [&](const auto &call) {
    try {
      call();
    } catch (const pluss::Error &e) {
      out.writeln(e.message());
    }
  };
  mod::Fields fields{{"a", bs(100.0, 100.0, 0.20)}};
  report([&] { fields.add({{"b", bs(90.0, 95.0, 0.30)}, {"a", bs(80.0, 85.0, 0.25)}}); });
  out.writeln("after a name already present:", fields.names());
  report([&] { fields.add({{"b", bs(90.0, 95.0, 0.30)}, {"b", bs(80.0, 85.0, 0.25)}}); });
  out.writeln("after a name repeated in the list:", fields.names());
  report([&] { fields.add({{"b", bs(90.0, 95.0, 0.30)}, {"", bs(80.0, 85.0, 0.25)}}); });
  out.writeln("after an empty name:", fields.names());
}
```

Output

```text
subsp::math::finance::module::Fields::add: there is already an asset named 'a'
after a name already present: [a]
subsp::math::finance::module::Fields::add: the asset name 'b' appears twice in the list
after a name repeated in the list: [a]
subsp::math::finance::module::Fields::add: the asset name must not be empty
after an empty name: [a]
```

### Example 10: an asset with your own model

Add one asset on a built-in model and one on your own.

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
  mod::Fields book;
  book.add("index", built_in(100.0)).add("exotic", own(50.0));

  for (const auto &name : book.names())
    out.writeln(name, " -> ", book.at(name).model_name(), " on ", book.at(name).engine_name());
}
```

Output

```text
index  ->  BlackScholes  on  Analytic
exotic  ->  my model  on  MonteCarlo
```

## See Also

- [`Fields`](../Fields.md): the class
- [`Fields::Fields`](Fields.md): builds a Fields collection from a dictionary of assets at construction
- [`at`](at.md): reads an asset back
- [`names`](names.md) and [`size`](size.md): what the Fields holds

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="Fields.html">
    <span class="label">Previous</span>
    <span class="title">Fields</span>
  </a>
  <a class="next-link" href="at.html">
    <span class="label">Next</span>
    <span class="title">at</span>
  </a>
</div>
<!-- apiref:nav:end -->
