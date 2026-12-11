# PlussII

An open source C++20 ecosystem for numerical and scientific computing, data
analytics, visualization, and machine learning.

## Download PlussII C++

Choose the archive for your system on the [download page](https://plussible.org/download).
The [installation guide](https://plussible.org/docs/guide/installation) covers setup,
source builds, and using PlussII from an existing CMake project.

## Quick Start

### Solution to the Monte Carlo π problem

The following code estimates π by sampling points in the unit interval and
averaging `4 / (1 + x²)`. Its integral from 0 to 1 is π. The numerical work is
performed on a `pluss::Series`.

```cpp
#include <pluss/pluss.h>

#include <cstdint>
#include <iostream>

int main() {
  constexpr std::int64_t samples = 1'000'000;
  pluss::Series x = pluss::series::rand({samples}, pluss::ScalarType::Float64, 17);
  auto integrand = (x.square() + 1.0).reciprocal() * 4.0;

  std::cout << "Estimated pi: " << integrand.mean().item<double>() << '\n';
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

```cpp
#include <pluss/pluss.h>

int main() {
  using pluss::table::DataFrame;

  auto df = DataFrame::load_csv("path/to/data.csv");
  df.head();
  df.info();

  auto by_agency = df.features("Agency Name").freq();
  auto numeric_data = df.feataxis().series();

  auto df2 = df.assign("Lifecycle Cost x2", df.features("Lifecycle Cost") * 2.0);
  df2.save_csv("path/to/save/data.csv");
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

## Loading and Saving

```cpp
using pluss::table::DataFrame;

auto csv = DataFrame::load_csv("data.csv");                // auto separator + auto engine
auto xlsx = DataFrame::load_excel("report.xlsx", "Prices");

csv.save_csv("out.csv");                                   // add_cases=false by default
xlsx.save_excel("out.xlsx", "Sheet1");
```

Workbook mode for Excel:

```cpp
auto wb = DataFrame::load_excel("report.xlsx", nullptr, true);
for (const auto& name : wb.sheet_names()) {
  wb.sheets(name).head();
}
```

## Documentation

- [Documentation home](https://plussible.org/docs)
- [Installation](https://plussible.org/docs/guide/installation)
- [Quickstart](https://plussible.org/docs/guide/quickstart)
- [User guide](https://plussible.org/docs/guide/user_guide)
- [API reference by space](https://plussible.org/docs/api)
- [Documentation source](docs/sphinx/index.md) for contributors
- [Development records](docs/development/README.md): proposals, audits, and measured benchmarks

## Build PlussII from source

With a PlussII distribution's `pluss` command installed, this repository's
`pluss.toml` defines its build:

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
