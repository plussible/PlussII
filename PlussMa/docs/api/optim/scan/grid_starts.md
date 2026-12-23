<!-- generated from grid_starts.md.in by PlussMa/docs/tools/render_guide.py; edit the template -->

<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 000000000000 -->

# `optim::grid_starts`

Builds the starting points of a grid: every combination of the values listed for each parameter.

## Signature

```cpp
std::vector<optim::ScanStart> optim::grid_starts(const std::vector<std::pair<std::string, std::vector<double>>> &axes);
```

## What It Does

Each entry of `axes` names one parameter and lists the values it takes. The result has one starting point for every combination, so three values for one parameter and four for another give twelve starts. The first parameter listed varies slowest. Every parameter is a single number (a block of shape `[1]`); for parameters that are vectors, build the starts by hand or use [`sample_starts`](sample_starts.md).

## Parameters

`axes`
: The parameter names with their values, in order. A name must not repeat, and each list must hold at least one value.

## Returns

A `std::vector<optim::ScanStart>` with the product of the list lengths as its size, in the order described above.

## Errors

- `optim::grid_starts: give at least one parameter`: `axes` is empty.
- `optim::grid_starts: parameter 'name' has no values`.

## Practical Examples

The examples print the starts of small grids and show the two errors.

### Example 1

Two parameters with two values each give four starts; the first parameter varies slowest.

```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;

namespace optim = pluss::subsp::math::optim;
using Pack = optim::ParameterPack<pluss::Series>;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const auto starts = optim::grid_starts({{"alpha", {0.05, 0.10}}, {"beta", {0.80, 0.90}}});
  for (const auto &s : starts) out.writeln("alpha =", s.at("alpha").items<double>(), " beta =", s.at("beta").items<double>());
}
```

Output

```text
alpha = [0.0500]  beta = [0.8000]
alpha = [0.0500]  beta = [0.9000]
alpha = [0.1000]  beta = [0.8000]
alpha = [0.1000]  beta = [0.9000]
```

### Example 2

Lists of different lengths: three values against two give six starts, and the count is the product.

```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;

namespace optim = pluss::subsp::math::optim;
using Pack = optim::ParameterPack<pluss::Series>;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const auto starts = optim::grid_starts({{"x", {-1.0, 0.0, 1.0}}, {"y", {10.0, 20.0}}});
  out.writeln("starts =", starts.size());
  out.writeln("last start: x =", starts.back().at("x").items<double>(), " y =", starts.back().at("y").items<double>());
}
```

Output

```text
starts = 6
last start: x = [1.0000]  y = [20.0000]
```

### Example 3

One parameter is a plain list of starting values.

```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;

namespace optim = pluss::subsp::math::optim;
using Pack = optim::ParameterPack<pluss::Series>;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const auto starts = optim::grid_starts({{"x", {0.5, 1.5, 2.5, 3.5}}});
  for (const auto &s : starts) out.writeln("x =", s.at("x").items<double>());
}
```

Output

```text
x = [0.5000]
x = [1.5000]
x = [2.5000]
x = [3.5000]
```

### Example 4

Errors: an empty grid, and a parameter with no values.

```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;

namespace optim = pluss::subsp::math::optim;
using Pack = optim::ParameterPack<pluss::Series>;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  try {
    optim::grid_starts({});
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
  try {
    optim::grid_starts({{"x", {}}});
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
}
```

Output

```text
optim::grid_starts: give at least one parameter
optim::grid_starts: parameter 'x' has no values
```

## See Also

- [`scan`](scan.md): runs a solver from the starts.
- [`sample_starts`](sample_starts.md): starts spread over a box.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="ScanSolution.html">
    <span class="label">Previous</span>
    <span class="title">ScanSolution</span>
  </a>
  <a class="next-link" href="outcome.html">
    <span class="label">Next</span>
    <span class="title">outcome</span>
  </a>
</div>
<!-- apiref:nav:end -->
