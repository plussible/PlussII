<!-- generated from sample_starts.md.in by PlussMa/docs/tools/render_guide.py; edit the template -->

<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 000000000000 -->

# `optim::sample_starts`

Builds starting points spread evenly over a box between lower and upper bounds, the same for the same seed.

## Signature

```cpp
std::vector<optim::ScanStart> optim::sample_starts(const optim::ScanStart &lower, const optim::ScanStart &upper, std::int64_t count, std::uint64_t seed);
```

## What It Does

The box is given by two parameter packs with the same names and shapes. Each parameter (each element of a vector block) is cut into `count` equal slices and every slice is used exactly once, in a random order drawn from `seed`, with a random position inside the slice. This is a Latin hypercube: the starts cover every range evenly however many there are, which a plain random draw does not guarantee. The same seed gives the same starts on every run. Use it when a grid would be too large, which happens as the number of parameters grows, or when the parameters are vectors.

## Parameters

`lower`
: The lower corner. Every element must be finite.

`upper`
: The upper corner, with the same names and shapes as `lower`, and at least as large element by element.

`count`
: How many starts to build, at least 1. A larger count covers the box more finely.

`seed`
: The seed of the random draw. Changing it gives another set of starts of the same quality.

## Returns

A `std::vector<optim::ScanStart>` of `count` starts, each with the names and shapes of `lower`.

## Errors

- `optim::sample_starts: count must be at least 1`.
- `optim::sample_starts: lower and upper must have the same names and shapes`.
- `optim::sample_starts: every parameter needs finite bounds with lower <= upper`.

## Practical Examples

The examples draw starts from boxes, check that a seed repeats, use a vector parameter, and show an error.

### Example 1

Six starts over a box in two parameters. Each parameter uses each sixth of its range exactly once.

```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;

namespace optim = pluss::subsp::math::optim;
using Pack = optim::ParameterPack<pluss::Series>;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const Pack lower({{"x", pluss::make_series(-5.0).to(pluss::ScalarType::Float64).reshape({1})}, {"y", pluss::make_series(0.0).to(pluss::ScalarType::Float64).reshape({1})}});
  const Pack upper({{"x", pluss::make_series(5.0).to(pluss::ScalarType::Float64).reshape({1})}, {"y", pluss::make_series(6.0).to(pluss::ScalarType::Float64).reshape({1})}});
  const auto starts = optim::sample_starts(lower, upper, 6, 1);
  for (const auto &s : starts) out.writeln("x =", s.at("x").items<double>(), " y =", s.at("y").items<double>());
}
```

Output

```text
x = [-4.2154]  y = [5.8032]
x = [0.1240]  y = [4.4746]
x = [2.6164]  y = [2.2699]
x = [-2.2746]  y = [1.2860]
x = [3.4824]  y = [0.7490]
x = [-0.7397]  y = [3.4581]
```

### Example 2

The seed fixes the draw: the same seed gives the same starts, another seed gives others.

```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;

namespace optim = pluss::subsp::math::optim;
using Pack = optim::ParameterPack<pluss::Series>;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const Pack lower({{"x", pluss::make_series(0.0).to(pluss::ScalarType::Float64).reshape({1})}});
  const Pack upper({{"x", pluss::make_series(1.0).to(pluss::ScalarType::Float64).reshape({1})}});
  const auto a = optim::sample_starts(lower, upper, 4, 7);
  const auto b = optim::sample_starts(lower, upper, 4, 7);
  const auto c = optim::sample_starts(lower, upper, 4, 8);
  out.writeln("seed 7 twice, same first start :", a[0].at("x").items<double>()[0] == b[0].at("x").items<double>()[0] ? "yes" : "no");
  out.writeln("seed 7 against seed 8, same first start :", a[0].at("x").items<double>()[0] == c[0].at("x").items<double>()[0] ? "yes" : "no");
}
```

Output

```text
seed 7 twice, same first start : yes
seed 7 against seed 8, same first start : no
```

### Example 3

A parameter that is a vector: the starts keep the shape of the bounds, and every element is spread over its own range.

```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;

namespace optim = pluss::subsp::math::optim;
using Pack = optim::ParameterPack<pluss::Series>;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const Pack lower({{"w", pluss::series::make({0.0, -1.0, 10.0})}});
  const Pack upper({{"w", pluss::series::make({1.0, 1.0, 20.0})}});
  const auto starts = optim::sample_starts(lower, upper, 3, 5);
  for (const auto &s : starts) out.writeln("w =", s.at("w").items<double>());
}
```

Output

```text
w = [0.7418, 0.1252, 17.5990]
w = [0.5586, 0.8626, 13.0817]
w = [0.0301, -0.8536, 14.2765]
```

### Example 4

Errors: bounds that are the wrong way round, and a count below 1.

```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;

namespace optim = pluss::subsp::math::optim;
using Pack = optim::ParameterPack<pluss::Series>;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const Pack lower({{"x", pluss::make_series(1.0).to(pluss::ScalarType::Float64).reshape({1})}});
  const Pack upper({{"x", pluss::make_series(0.0).to(pluss::ScalarType::Float64).reshape({1})}});
  try {
    optim::sample_starts(lower, upper, 4, 1);
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
  try {
    optim::sample_starts(upper, lower, 0, 1);
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
}
```

Output

```text
optim::sample_starts: every parameter needs finite bounds with lower <= upper
optim::sample_starts: count must be at least 1, got 0
```

## See Also

- [`scan`](scan.md): runs a solver from the starts.
- [`grid_starts`](grid_starts.md): starts on a grid.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="outcome.html">
    <span class="label">Previous</span>
    <span class="title">outcome</span>
  </a>
  <a class="next-link" href="scan.html">
    <span class="label">Next</span>
    <span class="title">scan</span>
  </a>
</div>
<!-- apiref:nav:end -->
