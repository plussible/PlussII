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

A test is a target with `type = "test"` in [`pluss.toml`](cli-project-file.md), or, in a folder without one, a file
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
int main() { return expect(gcd(48, 18), 6) + expect(gcd(17, 5), 1); }
```

`tests/zero_test.cpp`:

```cpp
#include "expect.h"
#include <maths/gcd.h>
int main() { return expect(gcd(9, 0), 9); }
```

```bash
pluss test
```

```text
[  1/6] compile maths: lib/maths/gcd.cpp
[  2/6] library maths
[  3/6] compile zero_test: tests/zero_test.cpp
[  4/6] compile gcd_test: tests/gcd_test.cpp
[  5/6] link gcd_test
[  6/6] link zero_test
pluss: built 6 steps (0 already up to date)
passed  gcd_test
passed  zero_test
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
#include <iostream>
int main() { std::cout << shipping(3) << '\n'; }
```

`tests/light_test.cpp`:

```cpp
#include "../src/shipping.h"
int main() { return shipping(3) == 10.0 ? 0 : 1; }
```

`tests/boundary_test.cpp`:

```cpp
#include "../src/shipping.h"
#include <iostream>
int main() {
  std::cout << "10 kg costs " << shipping(10) << ", expected 25\n";
  return shipping(10) == 25.0 ? 0 : 1;
}
```

```bash
pluss test --jobs 1
```

```text
[  1/4] compile boundary_test: tests/boundary_test.cpp
[  2/4] compile light_test: tests/light_test.cpp
[  3/4] link light_test
[  4/4] link boundary_test
pluss: built 4 steps (0 already up to date)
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

`pluss.toml`:

```toml
[project]
name = "reader"

[target.reads_prices]
type = "test"
sources = ["reads_prices.cpp"]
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
#include <fstream>
#include <iostream>
#include <string>

int main(int, char** argv) {
  std::ifstream file(argv[1]);
  int count = 0;
  for (double price; file >> price;) ++count;
  std::cout << "read " << count << " prices\n";
  return count == std::stoi(argv[2]) ? 0 : 1;
}
```

```bash
pluss test
```

```text
[  1/2] compile reads_prices: reads_prices.cpp
[  2/2] link reads_prices
pluss: built 2 steps (0 already up to date)
passed  reads_prices
1 of 1 tests passed
```

## See also

[`pluss build`](cli-build.md) · [`pluss.toml`](cli-project-file.md)
