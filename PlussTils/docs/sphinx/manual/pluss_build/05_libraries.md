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
pluss run --project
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

## Shorter ways to write the same map

A project with many libraries repeats the same three lines for each: `type`, `sources` and `deps`. Three tables write them as
one line each. They sit beside `[target.name]` and `[programs.name]`; use whichever reads best, and mix them in one file.

| Table | What each name in it is | Its source is |
|---|---|---|
| `[libraries]` | a static library | `<folder>/<name>.cpp` |
| `[executables]` | a program | `<folder>/<name>.cpp` |
| `[tests]` | a test | `<folder>/<name>.cpp` |

In each, `name = ["a", "b"]` lists what the name depends on, and `[]` means nothing. Two words are not names: `folder` (the
folder the sources are in; `src`, `app` and `tests` if you leave it out) and `extension` (`.cpp` unless you say another).
A name that needs more than that, such as extra sources or defines, is written as a `[target.name]` table.

<!-- file: c5_compact/plussmap.toml -->
`plussmap.toml`:

```toml
[project]
name = "compact"

# One line for each library: its name, and what it depends on. Its source is src/<name>.cpp.
[libraries]
folder = "src"
geometry = []
report = ["geometry"]

[executables]
folder = "app"
areas = ["report"]

[tests]
folder = "tests"
geometry_test = ["geometry"]

# A program that is built only when the option is on: pluss build --with extras
[target.extras]
sources = ["extras/extras.cpp"]
option = "extras"
```
<!-- /file -->

The six lines under `[libraries]`, `[executables]` and `[tests]` make two libraries, a program and a test.

<!-- run: c5_compact | pluss run --target areas -->
```bash
pluss run --target areas
```

```text
squares up to 4 add up to 30
```
<!-- /run -->

<!-- run: c5_compact | pluss test -->
```bash
pluss test
```

```text
passed  geometry_test
1 of 1 tests passed
```
<!-- /run -->

### A target that an option builds

`option = "extras"` in a target leaves it out of a plain build and builds it when the option is on. The option needs no
`[option.extras]` table of its own: it is off unless you turn it on with `--with extras`.

<!-- run: c5_compact | pluss build 2>&1 | grep -c "link extras" || true -->
```bash
pluss build 2>&1 | grep -c "link extras" || true
```

```text
0
```
<!-- /run -->

<!-- run: c5_compact | pluss build --with extras 2>&1 | grep -c "link extras" -->
```bash
pluss build --with extras 2>&1 | grep -c "link extras"
```

```text
1
```
<!-- /run -->

The first command builds no `extras` program and prints `0`; the second builds it. Naming a target, as in
`pluss run --target extras`, builds it whatever the option says, as it does for a target marked `default = false`.

## Public and private settings

`include`, `define`, `flags` and `link` apply to the target they are written in. Their `public-` forms
(`public-include`, `public-define`, `public-flags`, `public-link`) also reach whatever depends on it. Use `public-` for what
a user of the library needs, such as its header folder, and the plain form for what only its own compile needs.

## Where next

[Chapter 6](06_third_party.md) uses libraries that are not part of the project.
