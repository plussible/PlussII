<!-- generated from reports_compact_summary.md.in by PlussMa/docs/tools/render_guide.py; edit the template -->

# `optim::reports::compact_summary`

Writes the one-line summary of a result; the same text as `print_summary`.

## Signature

```cpp
std::ostream &optim::reports::compact_summary(std::ostream &os, const optim::OptimaState &result);
```

## What It Does

Identical to [`optim::print_summary`](print_summary.md); it lives in `reports` so the three summary forms read together.

## Parameters

`os`
: The stream.

`result`
: The state.

## Returns

`os`.

## Practical Examples

### Example 1

A compact line.

```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

#include <iostream>

using namespace pluss::tils;

namespace optim = pluss::subsp::math::optim;
using Pack = optim::ParameterPack<pluss::Series>;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const pluss::Series target = pluss::series::make({1.0, 2.0});
  const auto objective = [&](const pluss::Series &x) { return (x - target).square().sum(); };
  const auto disc = optim::constraints().nl_ineq([](const Pack &p) { return p.at("x").square().sum() - 1.0; });
  const optim::OptimaState result = optim::optima(objective, pluss::series::make({0.0, 0.0}), {}, disc);
  optim::reports::compact_summary(std::cout, result) << "\n";
}
```

Output

```text
algorithm=sqp exit=1 iterations=7 evaluations=10 objective=1.52786 violation=0 first_order=2.21773e-06 backend_parameter=1.36967 complementarity=0 stall=none message=optimality and feasibility tolerances satisfied
```

### Example 2

For each of the four algorithms.

```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

#include <iostream>

using namespace pluss::tils;

namespace optim = pluss::subsp::math::optim;
using Pack = optim::ParameterPack<pluss::Series>;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const pluss::Series target = pluss::series::make({1.0, 2.0});
  const auto objective = [&](const pluss::Series &x) { return (x - target).square().sum(); };
  const auto disc = optim::constraints().nl_ineq([](const Pack &p) { return p.at("x").square().sum() - 1.0; });

  for (const optim::OptimaAlgorithm a : {optim::OptimaAlgorithm::MeritMethod, optim::OptimaAlgorithm::SequentialQP, optim::OptimaAlgorithm::WorkingSet, optim::OptimaAlgorithm::InternalProtocol}) {
    optim::OptimaOptions options;
    options.algorithm = a;
    optim::reports::compact_summary(std::cout, optim::optima(objective, pluss::series::make({0.0, 0.0}), options, disc)) << "\n";
  }
}
```

Output

```text
algorithm=merit-method exit=1 iterations=17 evaluations=19 objective=1.52786 violation=7.59227e-07 first_order=6.33119e-09 backend_parameter=10 complementarity=0 stall=none message=first-order and constraint tolerances satisfied
algorithm=sqp exit=1 iterations=7 evaluations=10 objective=1.52786 violation=0 first_order=2.21773e-06 backend_parameter=1.36967 complementarity=0 stall=none message=optimality and feasibility tolerances satisfied
algorithm=working-set exit=1 iterations=13 evaluations=60 objective=1.52786 violation=1.03872e-07 first_order=4.65969e-06 backend_parameter=1.36907 complementarity=0 stall=none message=working set continuation: predicted objective improvement below tolerance at a feasible point
algorithm=internal-protocol exit=1 iterations=7 evaluations=13 objective=1.52786 violation=0 first_order=5.73448e-08 backend_parameter=1e-08 complementarity=3.09715e-07 stall=none message=barrier optimality and feasibility tolerances satisfied
```

### Example 3

After a failed run, the stall category is in the line.

```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

#include <iostream>

using namespace pluss::tils;

namespace optim = pluss::subsp::math::optim;
using Pack = optim::ParameterPack<pluss::Series>;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const pluss::Series target = pluss::series::make({1.0, 2.0});
  const auto objective = [&](const pluss::Series &x) { return (x - target).square().sum(); };
  const auto disc = optim::constraints().nl_ineq([](const Pack &p) { return p.at("x").square().sum() - 1.0; });

  optim::OptimaOptions options;
  options.sequential_qp.max_iterations = 1;
  const optim::OptimaState result = optim::optima(objective, pluss::series::make({0.0, 0.0}), options, disc);
  optim::reports::compact_summary(std::cout, result) << "\n";
}
```

Output

```text
algorithm=sqp exit=0 iterations=1 evaluations=4 objective=2.5 violation=0 first_order=3 backend_parameter=5 complementarity=0 stall=iteration-limit message=maximum iterations reached diagnostic=iteration-limit measure=3.000e+00 reference=5.000e-01.
```

## See Also

- [`print_summary`](print_summary.md): same text
- [`reports::detailed_summary`](reports_detailed_summary.md): one line per field

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="problem.html">
    <span class="label">Previous</span>
    <span class="title">problem</span>
  </a>
  <a class="next-link" href="reports_detailed_summary.html">
    <span class="label">Next</span>
    <span class="title">detailed_summary</span>
  </a>
</div>
<!-- apiref:nav:end -->
