# pluss test

[Back to the command reference](cli.md) · [The pluss command guide](../manual/tils-cli.md)

`pluss test` builds the project's tests and runs them, several at once. A test is an ordinary program: it passes when
its exit code is 0. No test framework is needed, and one you already use works as it is.

## Usage

```text
pluss test [name ...] [options]
```

Give words to run only the tests whose names contain one of them. The options are those of
[`pluss build`](cli-build.md).

A test is a target with `type = "test"` in [`plussmap.toml`](cli-project-file.md), or, in a folder without one, a file
with a `main()` under `tests/`. Each test's output is kept apart and shown only if it fails. The command ends with exit
code 0 when every test passed. A test the system stops for lack of memory is run again on its own.

## Examples

### Example 1: tests found by the folder layout

The other files in `tests/` are helpers shared by the tests.

`lib/maths/maths/gcd.h`:

```cpp
#pragma once
int gcd(int a, int b);
```

`lib/maths/gcd.cpp`:

```cpp
#include <maths/gcd.h>
int gcd(int a, int b) { return b == 0 ? a : gcd(b, a % b); }
```

`tests/expect.h`:

```cpp
#pragma once
#include <iostream>
inline int expect(int got, int wanted) {
  if (got == wanted) return 0;
  std::cout << "got " << got << ", wanted " << wanted << '\n';
  return 1;
}
```

`tests/gcd_test.cpp`:

```cpp
#include "expect.h"
#include <maths/gcd.h>
#include <pluss/pluss.h>
#include <pluss/tils.h>

int main() {
  const auto a = pluss::make_series({48.0, 17.0});
  const auto b = pluss::make_series({18.0, 5.0});
  const int first = gcd(a.items<double>()[0], b.items<double>()[0]);
  const int second = gcd(a.items<double>()[1], b.items<double>()[1]);
  return expect(first, 6) + expect(second, 1);
}
```

`tests/zero_test.cpp`:

```cpp
#include "expect.h"
#include <maths/gcd.h>
#include <pluss/pluss.h>
#include <pluss/tils.h>

int main() { return expect(gcd(pluss::make_series({9.0, 4.0}).max().item<double>(), 0), 9); }
```

```bash
pluss test
```

```text
passed  zero_test
passed  gcd_test
2 of 2 tests passed
```

### Example 2: a failing test

What the failing program printed is shown under its name.

`src/shipping.h`:

```cpp
#pragma once
inline double shipping(double kilos) { return kilos > 10 ? 25.0 : 10.0; }
```

`src/main.cpp`:

```cpp
#include "shipping.h"
#include <pluss/pluss.h>
#include <pluss/tils.h>

int main() {
  for (const double kilos : pluss::make_series({3.0, 14.0}).items<double>())
    pluss::tils::println("{} kg: {}", kilos, shipping(kilos));
}
```

`tests/light_test.cpp`:

```cpp
#include "../src/shipping.h"
#include <pluss/pluss.h>
#include <pluss/tils.h>

int main() {
  const auto light = pluss::make_series({1.0, 3.0, 9.0});
  const auto costs = pluss::tils::parfor(light, [](double kg) { return shipping(kg); });
  return (costs == 10.0).all().item<bool>() ? 0 : 1;
}
```

`tests/boundary_test.cpp`:

```cpp
#include "../src/shipping.h"
#include <pluss/pluss.h>
#include <pluss/tils.h>

int main() {
  const double kilos = pluss::make_series({4.0, 10.0}).max().item<double>();
  pluss::tils::println("{} kg costs {}, expected 25", kilos, shipping(kilos));
  return shipping(kilos) == 25.0 ? 0 : 1;
}
```

```bash
pluss test --jobs 1
```

```text
FAILED  boundary_test (exit code 1)
10 kg costs 10, expected 25
passed  light_test
1 of 2 tests passed
```

The command ends with exit code 1.

### Example 3: choosing tests

```bash
pluss test light
```

```text
passed  light_test
1 of 1 tests passed
```

```bash
pluss test nothing_like_this
```

```text
pluss test: no test matches
```

The command ends with exit code 2.

### Example 4: tests that need arguments and files

A test target says what to give the program and where to run it.

`plussmap.toml`:

```toml
[project]
name = "reader"

[target.reads_prices]
type = "test"
sources = ["reads_prices.cpp"]
deps = ["pluss"]
args = ["prices.txt", "3"]
cwd = "data"
```

`data/prices.txt`:

```text
4.5
2.0
9.9
```

`reads_prices.cpp`:

```cpp
#include <pluss/pluss.h>
#include <pluss/tils.h>
#include <fstream>
#include <string>
#include <vector>

int main(int, char** argv) {
  std::ifstream file(argv[1]);
  std::vector<double> prices;
  for (double price; file >> price;) prices.push_back(price);
  const auto series = pluss::make_series(prices);
  pluss::tils::println("read {} prices, highest {}", series.numel(), series.max().item<double>());
  return series.numel() == std::stoi(argv[2]) ? 0 : 1;
}
```

```bash
pluss test
```

```text
passed  reads_prices
1 of 1 tests passed
```

## See also

[`pluss build`](cli-build.md) · [`plussmap.toml`](cli-project-file.md)
