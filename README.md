# PlussII

An open source C++20 ecosystem for numerical and scientific computing, data
analytics, visualization, and machine learning.

Not sure it is right or fast enough for you? The [benchmark reports](Benchmarks/README.md) check the API against the libraries you already use, with the programs and raw output behind every table.

## Download PlussII C++

Choose the archive for your system on the [download page](https://plussible.org/download).
The [installation guide](https://plussible.org/docs/guide/installation) covers setup,
source builds, and using PlussII from an existing CMake project.

## Quick Start

### Solving the Rosenbrock optimization problem

The Rosenbrock function is a classic numerical-analysis test: its curved,
narrow valley makes finding the minimum at `(1, 1)` harder than it looks.
This example uses `pluss::Series` autodiff to compute the gradient and builds
the parameter updates directly from Series operations.

```cpp
#include <pluss/pluss.h>

#include <cmath>
#include <iostream>

int main() {
  pluss::Series point = pluss::make_series({-1.2, 1.0}, pluss::cfg::tracks_slope());
  pluss::Series first_moment = pluss::series::zeros({2}, pluss::ScalarType::Float64);
  pluss::Series second_moment = pluss::series::zeros({2}, pluss::ScalarType::Float64);
  constexpr double rate = 0.01, beta1 = 0.9, beta2 = 0.999;

  for (int step = 1; step <= 5'000; ++step) {
    pluss::Series x = point.select(0, 0);
    pluss::Series y = point.select(0, 1);
    pluss::Series loss = (1.0 - x).square() + 100.0 * (y - x.square()).square();

    loss.reverse();
    pluss::Series gradient = point.sensitivity();
    first_moment = first_moment * beta1 + gradient * (1.0 - beta1);
    second_moment = second_moment * beta2 + gradient.square() * (1.0 - beta2);

    pluss::Series corrected_first = first_moment / (1.0 - std::pow(beta1, step));
    pluss::Series corrected_second = second_moment / (1.0 - std::pow(beta2, step));
    {
      pluss::DisableGrad no_grad;
      point = pluss::make_series(point - corrected_first / (corrected_second.sqrt() + 1e-8) * rate,
                                 pluss::cfg::tracks_slope());
    }

    if (step % 1'000 == 0)
      std::cout << "step " << step << ", loss " << loss.item<double>() << '\n';
  }

  std::cout << "minimum near x = " << point.select(0, 0).item<double>()
            << ", y = " << point.select(0, 1).item<double>() << '\n';
}
```

Save this as `main.cpp` and run it with the `pluss` command from an extracted
distribution:

```bash
pluss run main.cpp
```

For a project with multiple source files, `pluss run .` builds and runs its
executable; `pluss build .` builds without running it, and `pluss test` runs
its tests. The [command guide](https://plussible.org/docs/tils/manual/tils-cli)
explains project layouts, targets, dependencies, and build options. The
`pluss` project commands are available in Transient builds and releases from
0.0.7 onward; earlier releases use CMake.

### Working with structured data

Given a CSV with `month` and `sales` columns, load the data, add a target,
plot the two series, and save both the chart and updated table:

```cpp
#include <pluss/pluss.h>

int main() {
  using pluss::table::DataFrame;

  // Load the monthly sales data.
  auto sales = DataFrame::load_csv("monthly_sales.csv");
  // Add a target column set 10% above sales.
  auto planned = sales.assign("target", sales.features("sales") * 1.10);
  // Plot monthly sales against the target.
  auto chart = planned.plot().line("month", {"sales", "target"});
  // Save the figure as SVG.
  chart.headline("Monthly sales and target").save_svg("sales_vs_target.svg");
  // Save the updated table as CSV.
  planned.save_csv("monthly_sales_with_target.csv");
}
```

## Core Types

- `pluss::Series` (numeric/bool ND)
- `pluss::Note` (text ND)
- `pluss::Timeline` (time ND)
- `pluss::TimeIndex` (time 1D)
- `pluss::Duration` (elapsed time ND)

## DataFrame API Style

- Feature axis terminology: `features(...)`
- Case axis terminology: `cases(...)`
- Preferred methods: `transform`, `arrange`, `assign`, `set`

## Documentation

- [Documentation home](https://plussible.org/docs)
- [Installation](https://plussible.org/docs/guide/installation)
- [Quickstart](https://plussible.org/docs/guide/quickstart)
- [User guide](https://plussible.org/docs/guide/user_guide)
- [API reference by space](https://plussible.org/docs/api)
- [Documentation source](docs/sphinx/index.md) for contributors
- [Benchmark reports](Benchmarks/README.md): measured speed and accuracy against the usual libraries, with the programs and raw output behind each table

## How PlussII is built

PlussII was designed and built by its founder, with AI-accelerated implementation
under direct supervision, review, and testing across the ecosystem. Responsibility
for its direction, releases, and fixes remains with the project maintainer. We
publish our tests and known limitations, and welcome independent review and
contributions.

These are the checks, and the places where they are still thin:

- Automated tests run on macOS, Linux, and Windows.
- Audits compare operations and gradients against an independent reference
  implementation (`PlussQit/tools/audit/`).
- PlussII was inspired by PyTorch, MATLAB, scikit-learn and other scientific
  libraries, and uses them as benchmarks to test the correctness of its own
  code (see `NOTICE.md` for trademarks).
- [`PROJECT_STATUS.md`](PROJECT_STATUS.md) says what has been verified and what
  has not, and [`KNOWN_LIMITATIONS.md`](LIMITATIONS.md) lists what is known
  to differ between machines or is not finished.

If you find a mistake, please open an issue. Review from people who know the
field is the most useful contribution there is; see
[`HELP_WANTED.md`](HELPING.md).

## Build PlussII from source

With a PlussII distribution's `pluss` command installed, this repository's
`plussmap.toml` defines its build:

```bash
pluss build .
pluss test
```

The CMake workflow remains available:

```bash
cmake --preset cpp_env
cmake --workflow --preset cpp_env_build
```

## Requirements

- C++20 compiler
- CMake 3.28+
- LibTorch (for CodeM/CodeH paths)
- Optional: libzip for Excel I/O

## License

- `LICENSE`
- `NOTICE.md`
