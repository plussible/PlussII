# pluss package

[Back to the command reference](cli.md) · [The pluss command guide](../manual/tils-cli.md)

`pluss package` builds what the `[package]` table of your [`plussmap.toml`](cli-project-file.md) names, lays it out as a
download and zips it. This is how PlussII's own downloads are made.

## Usage

```text
pluss package [--out folder] [--suffix name] [options]
```

Targets cannot be named on the command line: `[package]` names them. Program arguments are not accepted.

| Option | Meaning |
|---|---|
| `--out folder` | where the zip goes (default: `dist/` in the project) |
| `--suffix name` | add `-name` to the zip's name, to tell two flavours of one version apart |
| `--with name`, `--without name` | turn an `[option.name]` of `plussmap.toml` on or off |
| `--profile name` | the way to build; the default for a package is `release` |
| `--platform name` | build for a [`[platform.name]`](cli-platforms.md) |
| `--jobs N` | how many files to compile at once, 1 to 999 |
| `--build-dir path` | put the build in this folder instead of the cache |
| `--clean` | discard what was built and start again |
| `--verbose` | show every command as it runs |
| `-k`, `--keep-going` | carry on past a failed step and report every failure |
| `--project folder` | the project to package, when you are not inside it |

## Exit codes

| Code | Meaning |
|---|---|
| `0` | the zip was written, and its path printed |
| `1` | the build failed |
| `2` | there is no `[package]` in `plussmap.toml`, targets were named, or the command line is wrong |

The result is `<name>-<version>-<system>-<processor>.zip`, in `dist/` unless `--out` names another folder, and the
command prints its path. The build is a release build.

| Key of `[package]` | Meaning |
|---|---|
| `name`, `version` | the name of the zip |
| `targets` | what to build and include: programs go to `bin/`, libraries to `lib/` |
| `include` | the include folders the users of your libraries need |
| `rename` | a different file name for a program |
| `[package.templates]` | text files written into the download from a template of yours: the table maps the destination in the download to the template file in the project. In the template, `@VERSION@`, `@DEFINITIONS@`, `@INCLUDE@`, `@LIBRARIES@`, `@SYSTEM@` and `@TOOLKITS@` are replaced by the package's version and by the lists a program built against the download needs |
| `[package.files]` | other files: the folder in the download, and the patterns that fill it |

## Examples

### Example 1: a program, a library and its header

`plussmap.toml`:

```toml
[project]
name = "shop"

[target.prices]
type = "static"
sources = ["src/prices.cpp"]
public-include = ["include"]

[target.till]
sources = ["src/till.cpp"]
deps = ["prices", "pluss"]

[package]
name = "shop"
version = "1.0.0"
targets = ["till", "prices"]
include = ["include"]

[package.files]
"include" = ["include/**/*.h"]
"licenses" = ["LICENSE"]
```

`include/shop/prices.h`:

```cpp
#pragma once
double price_of(int items);
```

`src/prices.cpp`:

```cpp
#include <shop/prices.h>
double price_of(int items) { return 2.5 * items; }
```

`src/till.cpp`:

```cpp
#include <shop/prices.h>
#include <pluss/pluss.h>
#include <pluss/tils.h>

int main() {
  const auto baskets = pluss::make_series({4.0, 10.0});
  for (const double items : baskets.items<double>())
    pluss::tils::println("{} items: {}", items, price_of(static_cast<int>(items)));
}
```

`LICENSE`:

```text
Free to use.
```

```bash
pluss package
```

```text
~/pack1/dist/shop-1.0.0-Darwin-arm64.zip
```

```bash
cd dist && unzip -q -o shop-*.zip -d unpacked && cd unpacked && find . -type f | sort
```

```text
./shop-1.0.0-Darwin-arm64/bin/till
./shop-1.0.0-Darwin-arm64/include/shop/prices.h
./shop-1.0.0-Darwin-arm64/lib/libprices.a
./shop-1.0.0-Darwin-arm64/licenses/LICENSE
./shop-1.0.0-Darwin-arm64/share/pluss/sdk.txt
```

### Example 2: running what was packaged

The program in the zip runs by itself.

```bash
cd dist/unpacked && ./*/bin/till
```

```text
4 items: 10
10 items: 25
```

### Example 3: another folder, a label and a new name

`--suffix` tells two flavours of one version apart. `rename` changes what the program is called in the download.

`plussmap.toml`:

```toml
[project]
name = "report"

[target.report_cli]
sources = ["main.cpp"]
deps = ["pluss"]

[package]
name = "report"
version = "2.1.0"
targets = ["report_cli"]
rename = { report_cli = "report" }
```

`main.cpp`:

```cpp
#include <pluss/pluss.h>
#include <pluss/tils.h>

int main() {
  const auto sales = pluss::make_series({120.0, 95.0, 143.0});
  pluss::tils::println("report: {} days, mean {:.1f}", sales.numel(), sales.mean().item<double>());
}
```

```bash
pluss package --out ../releases --suffix preview
```

```text
~/pack3/../releases/report-2.1.0-Darwin-arm64-preview.zip
```

```bash
unzip -Z1 ../releases/report-*preview.zip | grep -v '/$'
```

```text
report-2.1.0-Darwin-arm64-preview/bin/report
report-2.1.0-Darwin-arm64-preview/share/pluss/sdk.txt
```

### Example 4: no `[package]` table

`src/main.cpp`:

```cpp
int main() {}
```

```bash
pluss package
```

```text
pluss package: plussmap.toml has no [package]
```

The command ends with exit code 2.

## See also

[`plussmap.toml`](cli-project-file.md) · [`pluss build`](cli-build.md)
