# 6. Third-party code

A library you did not write is a `[dependency.name]`. You declare it once, then list its name in the `deps` of whatever uses
it.

## How it works

A dependency says how to find a library in one of these ways:

| Key | Use it when |
| --- | --- |
| `prefix` (and `libs`) | the library is installed in a folder: its `include/` and `lib/` are used, and `libs` names what to link. With `prefix` alone, `pluss` reads what the library installed ([chapter 8](08_installed_libraries.md)) |
| `path` | the source is kept beside the project: its `include/` folder, or the folder itself, is used |
| `pkg-config` (and `version`) | the system describes the library for tools that ask |
| `include`, `define`, `flags`, `link` | you know exactly what the compiler and the linker need |

A `prefix` can be written with `${env:NAME}`, so no machine's path is in the file, and `${env:NAME:-fallback}` takes the
fallback when the variable is not set. A relative folder is read from the project's own folder. With `optional = true`, a
missing folder switches the library off instead of stopping the build.

Every dependency with a `prefix` defines `PLUSS_HAVE_<NAME>` (the name in capitals) as `1` when its folder was found and
`0` when an optional one was missing, so the code can choose.

## The vendor project

`speed` is a header folder installed under `vendor/speed`. `units` is source kept beside the project. `turbo` is optional:
the program uses it when the machine has it.

<!-- file: c6_vendor/vendor/speed/include/speed/speed.h -->
`vendor/speed/include/speed/speed.h`:

```cpp
#pragma once

namespace speed {

// How many times faster the second run was than the first.
inline double speed_up(double first, double second) { return first / second; }

}  // namespace speed
```
<!-- /file -->

<!-- file: c6_vendor/vendor/units/include/units/length.h -->
`vendor/units/include/units/length.h`:

```cpp
#pragma once

namespace units {

inline double metres_from_feet(double feet) { return feet * 0.3048; }

}  // namespace units
```
<!-- /file -->

<!-- file: c6_vendor/main.cpp -->
`main.cpp`:

```cpp
#include <pluss/pluss.h>
#include <pluss/tils.h>

#include <speed/speed.h>
#include <units/length.h>

int main() {
  pluss::tils::println("speed up {}x, {} metres", speed::speed_up(12.0, 3.0), units::metres_from_feet(10.0));
#if PLUSS_HAVE_TURBO
  pluss::tils::println("turbo is on");
#else
  pluss::tils::println("turbo is off, using the plain path");
#endif
}
```
<!-- /file -->

<!-- file: c6_vendor/plussmap.toml -->
`plussmap.toml`:

```toml
[project]
name = "vendor_demo"
deps = ["pluss"]

# Installed in a folder: its include/ is used.
[dependency.speed]
prefix = "vendor/speed"

# The same, but the folder comes from the environment when it is set.
[dependency.turbo]
prefix = "${env:TURBO_HOME:-vendor/turbo}"
optional = true

# Source kept beside the project: its include/ folder, or the folder itself.
[dependency.units]
path = "vendor/units"

[target.vendor_demo]
sources = ["main.cpp"]
deps = ["speed", "units", "turbo"]
```
<!-- /file -->

`vendor/turbo` does not exist, so `turbo` is off and the program takes the plain path:

<!-- run: c6_vendor | pluss run -->
```bash
pluss run --project
```

```text
speed up 4x, 3.048 metres
turbo is off, using the plain path
```
<!-- /run -->

Point `TURBO_HOME` at a folder that exists and the same map turns it on. Nothing in the file changes:

<!-- run: c6_vendor | TURBO_HOME=alt_turbo pluss run -->
```bash
TURBO_HOME=alt_turbo pluss run --project
```

```text
speed up 4x, 3.048 metres
turbo is on
```
<!-- /run -->

## A library the project cannot do without

Without `optional = true`, a missing folder stops the build and names the library and what to set:

<!-- file: c12_noprefix/plussmap.toml -->
`plussmap.toml`:

```toml
[project]
name = "noprefix"
deps = ["pluss"]

[dependency.fast]
prefix = "vendor/fast"
libs = ["fast"]

[target.app]
sources = ["main.cpp"]
deps = ["fast"]
```
<!-- /file -->

<!-- run: c12_noprefix | pluss build 2>&1 -->
```bash
pluss build 2>&1
```

```text
pluss: dependency 'fast': the folder './vendor/fast' does not exist. Set 'prefix' (or the environment variable it uses) to where the library is installed, or add optional = true to build without it
```

The command ends with exit code 2.
<!-- /run -->

## Where next

[Chapter 7](07_large_project.md) puts everything together in one project, and [chapter 8](08_installed_libraries.md) shows how a library installed on the machine is described by its folder alone.
