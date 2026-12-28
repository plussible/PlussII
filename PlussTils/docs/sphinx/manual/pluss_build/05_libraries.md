# 5. Libraries

Code used by more than one program belongs in a library, built once.

## How it works

A target with `type = "static"` (or `"shared"`) is a library. A target that lists it in `deps` is linked with it. A library's
headers are found by what depends on it when the library says where they are with `public-include`. A target also gets what
its dependencies depend on, so a chain of libraries needs each link named only once.

## The shop project

`pricing` adds tax to prices. `report` prints a basket and uses `pricing`. The program uses only `report`.

<!-- file: c5_shop/pricing/include/pricing/price.h -->
`pricing/include/pricing/price.h`:

```cpp
#pragma once

#include <pluss/pluss.h>

namespace pricing {

// Each price plus a tax rate, such as 0.125 for 12.5 percent.
pluss::Series with_tax(const pluss::Series& prices, double rate);

}  // namespace pricing
```
<!-- /file -->

<!-- file: c5_shop/pricing/src/price.cpp -->
`pricing/src/price.cpp`:

```cpp
#include <pricing/price.h>

namespace pricing {

pluss::Series with_tax(const pluss::Series& prices, double rate) { return prices * (1.0 + rate); }

}  // namespace pricing
```
<!-- /file -->

<!-- file: c5_shop/report/include/report/summary.h -->
`report/include/report/summary.h`:

```cpp
#pragma once

#include <pricing/price.h>

namespace report {

// One line that says what a basket of prices comes to once the tax is added.
void print_basket(const pluss::Series& prices, double rate);

}  // namespace report
```
<!-- /file -->

<!-- file: c5_shop/report/src/summary.cpp -->
`report/src/summary.cpp`:

```cpp
#include <report/summary.h>

#include <pluss/tils.h>

namespace report {

void print_basket(const pluss::Series& prices, double rate) {
  const auto taxed = pricing::with_tax(prices, rate);
  pluss::tils::println("{} items, {} before tax, {} after", prices.numel(), prices.sum().item<double>(), taxed.sum().item<double>());
}

}  // namespace report
```
<!-- /file -->

<!-- file: c5_shop/app/main.cpp -->
`app/main.cpp`:

```cpp
#include <pluss/pluss.h>

#include <report/summary.h>

int main() { report::print_basket(pluss::make_series({10.0, 24.0, 6.0}), 0.125); }
```
<!-- /file -->

<!-- file: c5_shop/plussmap.toml -->
`plussmap.toml`:

```toml
[project]
name = "shop"
deps = ["pluss"]

[target.pricing]
type = "static"
sources = ["pricing/src/*.cpp"]
public-include = ["pricing/include"]

[target.report]
type = "static"
sources = ["report/src/*.cpp"]
public-include = ["report/include"]
deps = ["pricing"]

[target.shop]
sources = ["app/main.cpp"]
deps = ["report"]

[target.price_test]
type = "test"
sources = ["tests/price_test.cpp"]
deps = ["pricing"]
```
<!-- /file -->

Read the map from the program down. `shop` depends on `report`; `report` depends on `pricing`. `report`'s own header
includes `<pricing/price.h>`, and `shop`'s source does not name `pricing` at all, yet both compile, because the include
path of `pricing` reaches whatever depends on `report`.

<!-- run: c5_shop | pluss run -->
```bash
pluss run
```

```text
3 items, 40 before tax, 45 after
```
<!-- /run -->

A test depends on the library it checks:

<!-- file: c5_shop/tests/price_test.cpp -->
`tests/price_test.cpp`:

```cpp
#include <pricing/price.h>

int main() {
  const auto taxed = pricing::with_tax(pluss::make_series({100.0}), 0.5);
  return taxed.sum().item<double>() == 150.0 ? 0 : 1;
}
```
<!-- /file -->

<!-- run: c5_shop | pluss test -->
```bash
pluss test
```

```text
passed  price_test
1 of 1 tests passed
```
<!-- /run -->

## Public and private settings

`include`, `define`, `flags` and `link` apply to the target they are written in. Their `public-` forms
(`public-include`, `public-define`, `public-flags`, `public-link`) also reach whatever depends on it. Use `public-` for what
a user of the library needs, such as its header folder, and the plain form for what only its own compile needs.

## Where next

[Chapter 6](06_third_party.md) uses libraries that are not part of the project.
