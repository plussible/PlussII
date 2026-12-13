<!-- generated from names.md.in by PlussMa/docs/tools/render_guide.py; edit the template -->

<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: f25f1ac5be68 -->

# `module::Fields::names`

[Back to `module::Fields`](../Fields.md)

The names of the assets, in the order they were added.

## Signature

```cpp
const std::vector<std::string> &module::Fields::names() const;
```

## What It Does

Returns the asset names in the order of adding, which is the order of every result: `Fields::Result::names`, the segments of `Fields::Result::price` and the asset axis of a `Fields::Paths`. The reference is to the Fields's own list and is invalidated by the next `add`; copy it if you add assets while iterating.

Call it to loop over the assets, to label a table of results, or to read the order without pricing.

## Returns

A const reference to a vector of names.

## Practical Examples

### Example 1: the order of adding

Names come back in the order they were added.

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
  fields.add("zeta", bs(100.0, 100.0, 0.20)).add("alpha", bs(100.0, 110.0, 0.20));
  out.writeln(fields.names());
}
```

Output

```text
[zeta, alpha]
```

### Example 2: labelling the results

Loop over the names to print each asset's price.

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
  fields.add("a", bs(100.0, 100.0, 0.20)).add("b", bs(100.0, 110.0, 0.30));
  const auto result = fields.price();
  for (const auto &name : fields.names()) out.writeln(name, result[name].price.items<double>());
}
```

Output

```text
a [8.34941]
b [8.41325]
```

### Example 3: the same names as the result

The result carries the same list.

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
  fields.add("a", bs(100.0, 100.0, 0.20)).add("b", bs(100.0, 110.0, 0.30));
  out.writeln("same as Fields::Result::names:", fields.names() == fields.price().names);
}
```

Output

```text
same as Fields::Result::names: true
```

### Example 4: an empty fields

No assets, no names.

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
  out.writeln("names", fields.names().size());
}
```

Output

```text
names 0
```

## See Also

- [`size`](size.md): how many
- [`Fields`](../Fields.md): the class
- [`Fields::Result`](../Result.md): the result with the same order

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="implied_vol.html">
    <span class="label">Previous</span>
    <span class="title">implied_vol</span>
  </a>
  <a class="next-link" href="operator_index.html">
    <span class="label">Next</span>
    <span class="title">operator_index</span>
  </a>
</div>
<!-- apiref:nav:end -->
