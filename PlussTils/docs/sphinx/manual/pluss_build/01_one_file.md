# 1. One file

The smallest project is one file. There is nothing to write but the program: no `plussmap.toml` and no folder layout.

## How it works

`pluss run file.cpp` compiles the file together with PlussII, links it and runs it. The file needs its own `int main()`.
Anything that includes a `<pluss/...>` header gets PlussII; nothing has to declare it. The build is kept in a cache, so
running the same file again compiles nothing.

## Run a file

`hello.cpp` builds a Series and prints a line about it.

<!-- file: c1_hello/hello.cpp -->
`hello.cpp`:

```cpp
#include <pluss/pluss.h>
#include <pluss/tils.h>

int main() {
  const auto sales = pluss::make_series({120.0, 80.0, 45.5, 60.0});
  pluss::tils::println("{} sales, total {}, mean {}", sales.numel(), sales.sum().item<double>(), sales.mean().item<double>());
}
```
<!-- /file -->

<!-- run: c1_hello | pluss run hello.cpp -->
```bash
pluss run hello.cpp
```

```text
4 sales, total 305.5, mean 76.375
```
<!-- /run -->

## Pass arguments

Everything after `--` goes to your program, not to `pluss`. Use `--` whenever an argument could be taken for an option or a
file name.

<!-- file: c1_hello/greet.cpp -->
`greet.cpp`:

```cpp
#include <pluss/pluss.h>
#include <pluss/tils.h>

int main(int argc, char* argv[]) {
  const auto names = pluss::make_note({argc > 1 ? argv[1] : "everyone", argc > 2 ? argv[2] : "welcome"});
  pluss::tils::println("{}, {}", names.at(1), names.at(0));
}
```
<!-- /file -->

<!-- run: c1_hello | pluss run greet.cpp -- Ama "good morning" -->
```bash
pluss run greet.cpp -- Ama "good morning"
```

```text
good morning, Ama
```
<!-- /run -->

## Run several files

Each file you name is a program of its own, with its own `main()`. They run one after another and the run stops at the
first that fails.

<!-- run: c1_hello | pluss run hello.cpp greet.cpp -->
```bash
pluss run hello.cpp greet.cpp
```

```text
4 sales, total 305.5, mean 76.375
welcome, everyone
```
<!-- /run -->

## A header and its source

When a program includes a header of its own, `pluss` builds the `.cpp` that implements it, found beside the header, and
links it in. You do not name it.

<!-- file: c1_hello/area.h -->
`area.h`:

```cpp
#pragma once

// The area of a square room, in square metres.
double room_area(double side);
```
<!-- /file -->

<!-- file: c1_hello/area.cpp -->
`area.cpp`:

```cpp
#include "area.h"

double room_area(double side) { return side * side; }
```
<!-- /file -->

<!-- file: c1_hello/rooms.cpp -->
`rooms.cpp`:

```cpp
#include <pluss/pluss.h>
#include <pluss/tils.h>

#include "area.h"

int main() {
  const auto sides = pluss::make_series({3.0, 4.0, 2.5});
  double total = 0.0;
  for (const double side : sides.items<double>()) total += room_area(side);
  pluss::tils::println("{} rooms, {} square metres", sides.numel(), total);
}
```
<!-- /file -->

<!-- run: c1_hello | pluss run rooms.cpp -->
```bash
pluss run rooms.cpp
```

```text
3 rooms, 31.25 square metres
```
<!-- /run -->

## Build without running

`pluss check` compiles a file and reports its errors without running it. `pluss run --release` optimises fully and keeps no
debug information; `--debug` does the opposite; with neither, the program is optimised and keeps readable stack traces.

<!-- run: c1_hello | pluss check hello.cpp && echo "hello.cpp compiles" -->
```bash
pluss check hello.cpp && echo "hello.cpp compiles"
```

```text
ok: hello.cpp compiles and links against PlussII 0.0.7
hello.cpp compiles
```
<!-- /run -->

## Read an error

`broken.cpp` uses a name that does not exist. The compiler's message is shown, then `pluss` says which build failed.

<!-- file: c1_hello/broken.cpp -->
`broken.cpp`:

```cpp
#include <pluss/pluss.h>
#include <pluss/tils.h>

int main() {
  const auto values = pluss::make_series({1.0, 2.0, 3.0});
  pluss::tils::println("total {}", totl);
}
```
<!-- /file -->

<!-- run: c1_hello | pluss run broken.cpp 2>&1 | grep -E "error:|failed" -->
```bash
pluss run broken.cpp 2>&1 | grep -E "error:|failed"
```

```text
./broken.cpp:6:36: error: use of undeclared identifier 'totl'
pluss: the build of broken.cpp failed.
```
<!-- /run -->

The command ends with a code other than 0, so a script can tell:

<!-- run: c1_hello | pluss run broken.cpp >/dev/null 2>&1; echo "exit code $?" -->
```bash
pluss run broken.cpp >/dev/null 2>&1; echo "exit code $?"
```

```text
exit code 1
```
<!-- /run -->

`pluss chronicle` explains the last failure: what went
wrong, where, and where to begin.

## Where next

[Chapter 2](02_folder.md) builds a folder with several files and a test.
