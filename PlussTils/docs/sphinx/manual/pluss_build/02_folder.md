# 2. A folder, with no build file

When a program grows past one file, put the files in folders and let the folders say what they are.

## How it works

A folder laid out as below needs no `plussmap.toml`. `pluss run`, `pluss build` and `pluss test` work in it as it is.

| Folder | What `pluss` takes it to be |
| --- | --- |
| `src/` | The program. Each file with a `main()` is a program; the other files are shared by the programs and the tests. |
| `lib/<name>/` | A library called `<name>`. Source files directly in `lib/` form one more library. |
| `include/` | Headers that every part can include. |
| `tests/` | Each file with a `main()` is a test; the other files there are helpers shared by the tests. |

## The weather project

The program converts temperatures. The conversion lives in a library, `lib/convert`, and a test checks it.

<!-- file: c2_weather/lib/convert/convert/temperature.h -->
`lib/convert/convert/temperature.h`:

```cpp
#pragma once

namespace weather {

// Degrees Celsius to degrees Fahrenheit.
double fahrenheit(double celsius);

}  // namespace weather
```
<!-- /file -->

<!-- file: c2_weather/lib/convert/temperature.cpp -->
`lib/convert/temperature.cpp`:

```cpp
#include <convert/temperature.h>

namespace weather {

double fahrenheit(double celsius) { return celsius * 9.0 / 5.0 + 32.0; }

}  // namespace weather
```
<!-- /file -->

<!-- file: c2_weather/src/main.cpp -->
`src/main.cpp`:

```cpp
#include <pluss/pluss.h>
#include <pluss/tils.h>

#include <convert/temperature.h>

int main() {
  const auto celsius = pluss::make_series({12.0, 15.5, 14.0, 13.5});
  double total = 0.0;
  for (const double c : celsius.items<double>()) total += weather::fahrenheit(c);
  pluss::tils::println("mean: {} F", total / static_cast<double>(celsius.numel()));
}
```
<!-- /file -->

<!-- file: c2_weather/tests/temperature_test.cpp -->
`tests/temperature_test.cpp`:

```cpp
#include <pluss/pluss.h>
#include <pluss/tils.h>

#include <convert/temperature.h>

int main() {
  const bool freezing = weather::fahrenheit(0.0) == 32.0;
  const bool boiling = weather::fahrenheit(100.0) == 212.0;
  return freezing && boiling ? 0 : 1;
}
```
<!-- /file -->

No file declares that `main.cpp` uses the library. Its include path starts at `lib/convert`, so `<convert/temperature.h>`
is found there.

<!-- run: c2_weather | pluss run -->
```bash
pluss run --project
```

```text
mean: 56.75 F
```
<!-- /run -->

<!-- run: c2_weather | pluss test -->
```bash
pluss test
```

```text
passed  temperature_test
1 of 1 tests passed
```
<!-- /run -->

## Write the layout out

When the project needs something the layout cannot say, such as a third-party library or a generated file, ask `pluss` to
write the layout as a `plussmap.toml`:

<!-- run: c2_weather | pluss init && cat plussmap.toml -->
```bash
pluss init && cat plussmap.toml
```

```text
Wrote ./plussmap.toml
[project]
name = "weather"

[all]
include = ["src", "lib", "lib/convert", "tests"]

[target.convert]
type = "static"
sources = ["lib/convert/**/*.cpp"]
deps = ["pluss"]

[target.weather]
sources = ["src/**/*.cpp"]
deps = ["convert", "pluss"]

[target.temperature_test]
type = "test"
sources = ["tests/temperature_test.cpp"]
deps = ["convert", "pluss"]
```
<!-- /run -->

From then on `plussmap.toml` is what is built, and the folders no longer decide anything: a new library or test gets its
own table. New source files inside a folder that a pattern covers are still picked up. The next chapters read this file
line by line.

<!-- run: c2_weather | pluss run -->
```bash
pluss run --project
```

```text
mean: 56.75 F
```
<!-- /run -->

## Where next

[Chapter 3](03_first_map.md) writes a `plussmap.toml` from nothing.
