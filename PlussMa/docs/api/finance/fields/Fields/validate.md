<!-- generated from validate.md.in by PlussMa/docs/tools/render_guide.py; edit the template -->

<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 870ac08a5f6c -->

# `module::Fields::validate`

[Back to `module::Fields`](../Fields.md)

Validates every asset and reports all problems together, each naming its asset.

## Signature

```cpp
void module::Fields::validate() const;
```

## What It Does

Runs the validation of [`Field::validate`](../../field/Field/validate.md) on every asset and throws one error that lists the problems of all the failing assets, each starting `asset 'name'`. Assets that are fine are not mentioned, so a book can be corrected in one pass instead of one error at a time. [`price`](price.md), [`implied_vol`](implied_vol.md) and `simulate_paths` validate first, so a book that passes `validate` can be priced.

Call it after assembling or editing a book, before a long calculation, or to give a user every mistake at once. An empty Fields has nothing to validate and passes.

An asset with a [`CustomModel`](../../field/CustomModel.md) is validated as its `Field` would be, including the model's own `validate`.

## Returns

Nothing.

## Errors

Throws `subsp::math::finance::module::Fields:` followed by one line per failing asset, `asset '<name>': ...`, with the Field's own message; an asset with several problems lists each on its own indented line, headed `(<n> problems)`.

## Practical Examples

### Example 1: a valid fields passes silently

No output and no exception.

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
  fields.add("a", bs(100.0, 100.0, 0.20)).add("b", bs(90.0, 95.0, 0.30));
  fields.validate();
  out.writeln("valid");
}
```

Output

```text
valid
```

### Example 2: one bad asset among good ones

Only the failing asset is named.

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
  fields.add("fine", bs(100.0, 100.0, 0.20)).add("negative spot", bs(-1.0, 100.0, 0.20));
  report([&] { fields.validate(); });
}
```

Output

```text
subsp::math::finance::module::Fields:
asset 'negative spot': subsp::math::finance::module::Field: market.spot must be > 0
```

### Example 3: every failing asset in one message

Two failing assets are reported together, the second with both of its problems.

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
  fields.add("fine", bs(100.0, 100.0, 0.20)).add("negative spot", bs(-1.0, 100.0, 0.20)).add("zero strike and vol", bs(100.0, 0.0, 0.0));
  report([&] { fields.validate(); });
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

### Example 4: an empty fields

There is nothing to check, so it passes.

```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace fin = pluss::subsp::math::finance;
namespace mod = fin::module;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(5));
  mod::Fields fields;
  fields.validate();
  out.writeln("an empty fields is valid");
}
```

Output

```text
an empty fields is valid
```

### Example 5: price validates first

`price` throws the same report instead of pricing the assets that are fine.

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
  fields.add("fine", bs(100.0, 100.0, 0.20)).add("negative spot", bs(-1.0, 100.0, 0.20));
  report([&] { (void)fields.price(); });
}
```

Output

```text
subsp::math::finance::module::Fields:
asset 'negative spot': subsp::math::finance::module::Field: market.spot must be > 0
```

### Example 6: an asset with your own model

The check your model carries runs for the whole book before anything is priced.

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
  auto exotic = own(50.0);
  exotic.custom->validate = [] { PLUSS_CHECK(false, "my model: calibrate before pricing"); };
  mod::Fields book{{"index", built_in(100.0)}, {"exotic", exotic}};
  try {
    book.validate();
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
}
```

Output

```text
subsp::math::finance::module::Fields:
asset 'exotic': my model: calibrate before pricing
```

## See Also

- [`Fields`](../Fields.md): the class
- [`price`](price.md): validates first
- [`Field::validate`](../../field/Field/validate.md): the single-asset check

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="size.html">
    <span class="label">Previous</span>
    <span class="title">size</span>
  </a>
</div>
<!-- apiref:nav:end -->
