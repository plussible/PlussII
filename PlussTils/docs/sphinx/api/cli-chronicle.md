# pluss chronicle

[Back to the command reference](cli.md) · [The pluss command guide](../manual/tils-cli.md)

`pluss chronicle` explains a failure. It reads what a failed `pluss run`, `pluss check`, `pluss build` or `pluss test` printed
(or any text piped to it), decides what kind of failure it is, and writes one Markdown page that says what happened, where
to look first, whose problem it most likely is, and what to try in what order. The page is made to be read by you and, if
the cause is not yours, attached to an issue.

Everything happens on this machine. The failures are kept in the cache folder, the page is written to a file you name, and
nothing is sent anywhere.

## Usage

```text
pluss chronicle [N] [--out file] [--stdout] [--include-source]
pluss chronicle -  [--out file] [--stdout]
pluss chronicle --list
pluss chronicle --clear
```

With no arguments the command reads the newest kept failure, writes the page to `pluss-chronicle.md` in the current folder,
and prints a short summary: what happened, the place to open first, the first two steps, and where the page is.

The command ends with exit code 0 when it explained a failure, listed failures, cleared them, or found none to explain.
It ends with exit code 2 when the arguments are wrong, and with exit code 1 when the page cannot be written.

## Arguments and options

| Argument | Meaning |
|---|---|
| `N` | The number of the kept failure to explain, as `--list` numbers them. `1` is the newest and is the default. |
| `-` | Read the text to explain from standard input instead of a kept failure. `N` and `--list` are not used then. |
| `--out file` | Write the page to `file` instead of `pluss-chronicle.md`. An existing file is replaced. |
| `--stdout` | Print the page and write no file and no summary. It wins over `--out`. |
| `--include-source` | Add the text of the program's main file to the page. Without it the program's text is never included. |
| `--list` | Print one entry for each kept failure, newest first, with the command that failed and one line on what happened. |
| `--clear` | Delete every kept failure and say how many there were. Nothing else is done, whatever else is given. |

## Exit codes

| Code | Meaning |
|---|---|
| `0` | a failure was explained, the list was printed or cleared, or there was nothing to explain |
| `1` | the page cannot be written |
| `2` | the command line is wrong |

## Where the failures come from

A failure is kept at the moment the command that failed ends. A command that succeeds keeps nothing.

| Command | What is kept |
|---|---|
| `pluss run file.cpp` | A build that could not be set up (stage `configure`), a build that failed (stage `build`) and a program that ended with a non-zero exit code (stage `run`). The compiler's output is kept, and so is what the program wrote to standard error, except on Windows. |
| `pluss check file.cpp` | A failed build, with the compiler's and linker's output. |
| `pluss build`, `pluss test` in a project (a folder with `plussmap.toml`, or with a `src/` or `lib/` folder) | The fact of the failure: the command, its exit code and the stage. The build's own output is not kept; read it as it was printed, or pipe it in. Outside a project nothing is kept. |
| `pluss run --verbose` | The failure and the exit code, without the output: `--verbose` prints the build to the terminal as it happens, so it is not kept. |
| any other failure of `pluss run`, such as a wrong argument | The exit code alone. |

Text from anywhere else is explained with `-`: `program 2>&1 | pluss chronicle -`. The text can come from CMake, a test
framework, another compiler or a program that has nothing to do with PlussII.

### What a kept failure holds

| Field | Meaning |
|---|---|
| `when` | When the command failed, in UTC. |
| `command` | The command as it was typed, for example `pluss run ce.cpp`. |
| `version`, `platform` | The PlussII version and release channel, and the operating system and processor. |
| `stage` | `configure`, `build`, `run`, `test`, or empty when the command did not say. |
| `source` | The program's main file, when there is one. |
| `advice` | What `pluss` itself already said about the failure in words, if anything. |
| `code` | The exit code. |
| `captured` | `yes` when the output was kept, `no` when it was not. |
| output | What the tools or the program printed, as printed. |

The newest 25 failures are kept; saving a twenty-sixth deletes the oldest. A record is a plain text file in
`chronicle` inside the cache folder (see [Environment](#environment)). The record holds paths as they were printed; the
home folder and user name are replaced by `~` when a page is made, not before.

## How a failure is read

The text is checked for each kind of failure in this order, and the first that applies decides.

| Kind | It applies when the text holds | Whose problem it names |
|---|---|---|
| run-time error | A traceback ending in `pluss::Error:`, or an uncaught exception of another type (`terminating due to uncaught exception of type ...` or `terminate called after throwing ...`). | The program, when one of its own lines is in the traceback; not clear when the program's calls were folded into the library's; PlussII when the library raised the error and no line of the program is involved. An exception that is not a `pluss::Error` carries no traceback and is not clear. |
| build setup | The stage `configure`, or the words `CMake Error`, and no compiler error. | This machine's setup. |
| link error | Only linker complaints: `undefined reference`, `Undefined symbols for architecture`, `unresolved external symbol`, `ld:` and `lld-link: error:` lines. | Not clear: a missing `pluss::` symbol points at the download, a missing symbol of your own at a file that was not built. |
| compile error | Lines of the form `file:line:column: error: message` (clang and GCC) or `file(line): error Cnnnn: message` (MSVC). | PlussII when every error is inside PlussII's own headers and none is in the program; the program otherwise. |
| failing tests | Lines such as `FAILED`, `N failed`, `REQUIRE(` or `CHECK(`, with the stage `test` or the words `test cases`. | Not clear. |
| crash | No readable error, and an exit code that stands for a signal: 128 to 159, or an operating-system fault code below -1000000000. | Not clear. |
| non-zero exit | Any other non-zero exit code, or output with no recognisable error. | Not clear. |
| unknown | A failure that was kept without its output, or text with nothing that can be read. | Not clear. |

When the file named in an error is inside one of PlussII's areas, the page says which: the Series engine (PlussQit), the
text engine (PlussQit), the numerical modules (PlussMa), machine learning (PlussAI), tables and data (PlussMic), plotting
(PlussPl), the tools and kit (PlussTils), or PlussII's headers.

### Exit codes that mean a crash

The shell reports a program stopped by a signal as 128 plus the signal's number. The page names the ones below. Other codes
from 128 to 159, and other fault codes below -1000000000, are still read as a crash but are not named.

| Exit code | Meaning |
|---|---|
| 132 | an illegal instruction (SIGILL) |
| 133 | a trap (SIGTRAP): a deliberate trap, or a bad memory write that the compiler turned into one |
| 134 | an abort (SIGABRT): the program called `abort()`, or an exception was not caught |
| 135, 138 | a bus error (SIGBUS): a bad memory access |
| 136 | an arithmetic error (SIGFPE) |
| 137 | being killed (SIGKILL), most often because the program ran out of memory |
| 139 | a segmentation fault (SIGSEGV): the program used memory it does not own |
| 143 | being stopped (SIGTERM) |
| -1073741819 | an access violation (Windows) |
| -1073740791 | a fast-fail abort (Windows) |
| -1073741571 | a stack overflow (Windows), usually unbounded recursion |

## The page

The page has these parts, in this order. A part with nothing to say is left out.

| Part | What it holds |
|---|---|
| `What happened` | One sentence. |
| `Open first` | The file and line to open: the program's own line when there is one, otherwise the first error's. |
| `Kind`, `Whose problem` | The kind of failure, and whose problem it most likely is, with the library area when one is known. |
| `Where to begin` | Numbered steps, most useful first. |
| `The lines that matter` | The errors themselves: the first four compile errors, the first five link errors, up to six setup lines, up to eight failing-test lines, or the `pluss::Error` message. At most the first 40 and the last 40 lines. |
| `Frames, oldest first` | For a run-time error with a traceback: each frame, whether it is the program's or PlussII's, the function and the source line. |
| `About this run` | The command, the stage, the exit code (named when it stands for a signal), the PlussII version, the platform and the time. |
| `Reproduce` | The command to run again from the same folder, and a reminder to add the output of `pluss doctor` for a build problem. |
| `Output` | What was printed: the first 60 and the last 140 lines, with the number of lines left out. A line holding three backquotes is shown with three apostrophes so that it cannot close the page's own code block. |
| `Program` | Only with `--include-source`: the main file's text, at most its first 200 and last 200 lines. |

### Privacy

The home folder and the user name are replaced by `~` in what the command takes from a failure: the page, the summary's
lines and the entries of `--list`. The name of the file you gave to `--out` is printed as you gave it. This covers `/Users/name`, `/home/name`, and `C:\Users\name` (a name with a space in it
included), and the folder named by `HOME` or `USERPROFILE`. A name that appears anywhere else in the text, such as in the
program's own output, is not recognised and stays. Read the page before you share it.

## Environment

| Variable | Effect |
|---|---|
| `PLUSS_CACHE_DIR` | The cache folder. The failures are kept in its `chronicle` folder. |
| `PLUSS_NO_CHRONICLE` | When it is set, to any value, no failure is kept. Failures already kept stay. |
| `HOME`, `USERPROFILE` | The folder that is replaced by `~` in the page. |

Without `PLUSS_CACHE_DIR` the cache folder is `~/Library/Caches/pluss` on macOS, `$XDG_CACHE_HOME/pluss` or
`~/.cache/pluss` on Linux, and `%LOCALAPPDATA%\pluss\cache` on Windows.

## Notes

- **Windows.** What a program writes to standard error while it runs under `pluss run` is not kept. A run-time failure is
  recorded with its exit code only, and the page says so. Run the program with its errors piped in:
  `program 2>&1 | pluss chronicle -`.
- **Optimised programs.** A program built without `--debug` has its calls folded into the library's, so the traceback may
  hold no line of the program. The page then says whose problem it is not clear to be, and asks for a build that keeps the
  lines. `pluss run --debug` keeps a program's calls that were not inlined.
- **Several programs.** `pluss run a.cpp b.cpp` stops at the first program that fails, and keeps that one.
- **Kept failures are not shared.** Nothing is uploaded, and the command makes no network request.

## Examples

Each example starts from an empty list of kept failures unless it says otherwise. The program files are in the folder the
commands are run in.

### Example 1: a program that does not compile

The command with no arguments explains the newest failure and writes the page to `pluss-chronicle.md`.

`ce.cpp`:

```cpp
#include <pluss/pluss.h>

int main() {
  const auto s = pluss::make_series({1.0, 2.0, 3.0});
  const auto m = s.averge();
  return m.numel() == 1 ? 0 : 1;
}
```

```bash
pluss run ce.cpp
```

```text
[ 60%] Built target pluss_pch
[ 80%] Building CXX object CMakeFiles/p_e7055a08be55d40c.dir/~/chronicle_demo/ce.cpp.o
~/chronicle_demo/ce.cpp:5:20: error: no member named 'averge' in 'pluss::codem::Series'
    5 |   const auto m = s.averge();
      |                  ~ ^
1 error generated.
make[3]: *** [CMakeFiles/p_e7055a08be55d40c.dir/~/chronicle_demo/ce.cpp.o] Error 1
make[2]: *** [CMakeFiles/p_e7055a08be55d40c.dir/all] Error 2
make[1]: *** [CMakeFiles/p_e7055a08be55d40c.dir/rule] Error 2
make: *** [p_e7055a08be55d40c] Error 2

pluss: the build of ce.cpp failed.
pluss: to see what went wrong and where to begin, run: pluss chronicle
```

The command ends with exit code 1.

```bash
pluss chronicle
```

```text
The program does not compile: no member named 'averge' in 'pluss::codem::Series'
Open first: ~/chronicle_demo/ce.cpp:5
  1. Open ~/chronicle_demo/ce.cpp:5 (in ce.cpp or a file it includes) and fix the first error only: no member named 'averge' in 'pluss::codem::Series'. Later errors are often caused by it.
  2. The name or the argument types do not match what PlussII offers. Look the function up in the API reference (https://plussii.com/docs/api) and compare the arguments. Method names are one or two lowercase words.

The full report is in pluss-chronicle.md. Read it, then attach it to an issue. Nothing was sent.
```

The page, in `pluss-chronicle.md`:

````markdown
# PlussII failure report

**What happened:** The program does not compile: no member named 'averge' in 'pluss::codem::Series'

**Open first:** `~/chronicle_demo/ce.cpp:5`

**Kind:** compile error  
**Whose problem:** most likely the program (start there)

## Where to begin

1. Open ~/chronicle_demo/ce.cpp:5 (in ce.cpp or a file it includes) and fix the first error only: no member named 'averge' in 'pluss::codem::Series'. Later errors are often caused by it.
2. The name or the argument types do not match what PlussII offers. Look the function up in the API reference (https://plussii.com/docs/api) and compare the arguments. Method names are one or two lowercase words.
3. If the code matches the documentation and still does not compile, report it as a library bug: attach this report and the smallest program that fails.

## The lines that matter

```text
~/chronicle_demo/ce.cpp:5:20: error: no member named 'averge' in 'pluss::codem::Series'
```

## About this run

- Command: `pluss run ce.cpp`
- Stage: build
- Exit code: 1
- PlussII: 0.0.7 development
- Platform: macOS arm64
- When: 2026-12-11T05:31:35Z

## Reproduce

Run `pluss run ce.cpp` from the same folder.

Run `pluss doctor` and add its output if this is about building.

## Output

```text
[ 60%] Built target pluss_pch
[ 80%] Building CXX object CMakeFiles/p_e7055a08be55d40c.dir/~/chronicle_demo/ce.cpp.o
~/chronicle_demo/ce.cpp:5:20: error: no member named 'averge' in 'pluss::codem::Series'
    5 |   const auto m = s.averge();
      |                  ~ ^
1 error generated.
make[3]: *** [CMakeFiles/p_e7055a08be55d40c.dir/~/chronicle_demo/ce.cpp.o] Error 1
make[2]: *** [CMakeFiles/p_e7055a08be55d40c.dir/all] Error 2
make[1]: *** [CMakeFiles/p_e7055a08be55d40c.dir/rule] Error 2
make: *** [p_e7055a08be55d40c] Error 2
```

---

To send this: open an issue at https://github.com/plussible/PlussII/issues and attach this file. It was made on this machine and nothing was sent anywhere. The home folder and user name were replaced by `~`. The program's text is not included; add `--include-source` to include it.
````


### Example 2: a run-time error, with the line of the program that caused it

A program built with `--debug` keeps its own calls in the traceback, so the page can name the line to open and show the frames, oldest first. `add_columns` is a function of its own, so the call to it is kept.

`depth.cpp`:

```cpp
#include <pluss/pluss.h>

pluss::Series add_columns(const pluss::Series& a, const pluss::Series& b) {
  return a + b;
}

int main() {
  const auto left = pluss::make_series({1.0, 2.0, 3.0});
  const auto right = pluss::make_series({1.0, 2.0});
  const auto total = add_columns(left, right);
  return total.numel() == 3 ? 0 : 1;
}
```

```bash
pluss run --debug depth.cpp
```

```text
libc++abi: terminating due to uncaught exception of type pluss::exception::Error: Traceback (most recent call last):
  File "~/chronicle_demo/depth.cpp", line 10, in main
    const auto total = add_columns(left, right);
  File "PlussQit/src/CodeM/core/SeriesIterator.cpp", line 106, in add_columns(pluss::codem::Series const&, pluss::codem::Series const&)
pluss::Error: broadcast: incompatible shapes
pluss: the program failed. To see what went wrong and where to begin, run: pluss chronicle
```

The command ends with exit code 134.

```bash
pluss chronicle --stdout
```

````markdown
# PlussII failure report

**What happened:** The program stopped with an error from PlussII: broadcast: incompatible shapes

**Open first:** `~/chronicle_demo/depth.cpp:10`

**Kind:** run-time error  
**Whose problem:** most likely the program (start there) (library area: the Series engine (PlussQit))

## Where to begin

1. Open ~/chronicle_demo/depth.cpp:10 (in main): `const auto total = add_columns(left, right);`. It is the last line of your program before the library raised the error.
2. Read the message as what PlussII was asked to do and what it found: "broadcast: incompatible shapes". Check the values reaching that call (shapes, names, an empty or moved-from variable).
3. If your call matches the documentation and the values are right, this is a library bug. It was raised at PlussQit/src/CodeM/core/SeriesIterator.cpp:106 in add_columns(pluss::codem::Series const&, pluss::codem::Series const&), in the Series engine (PlussQit). Start there.

## The lines that matter

```text
pluss::Error: broadcast: incompatible shapes
```

## Frames, oldest first

| | Where | In | Source |
| --- | --- | --- | --- |
| program | `~/chronicle_demo/depth.cpp:10` | `main` | `const auto total = add_columns(left, right);` |
| PlussII | `PlussQit/src/CodeM/core/SeriesIterator.cpp:106` | `add_columns(pluss::codem::Series const&, pluss::codem::Series const&)` |  |

## About this run

- Command: `pluss run --debug depth.cpp`
- Stage: run
- Exit code: 134, an abort (SIGABRT): the program called abort(), or an exception was not caught
- PlussII: 0.0.7 development
- Platform: macOS arm64
- When: 2026-12-11T05:31:35Z
````


### Example 3: the same error in a program built for speed

Without `--debug` the program's calls are folded into the library's. The traceback holds one frame, a library file labelled `main`, and that says nothing about whose fault the error is, so the page does not blame anyone and asks for the build that keeps the lines.

`rt.cpp`:

```cpp
#include <pluss/pluss.h>

int main() {
  const auto s = pluss::make_series({1.0, 2.0, 3.0});
  const auto t = pluss::make_series({1.0, 2.0});
  const auto u = s + t;
  return u.numel() == 3 ? 0 : 1;
}
```

```bash
pluss run rt.cpp
```

```text
libc++abi: terminating due to uncaught exception of type pluss::exception::Error: Traceback (most recent call last):
  File "PlussQit/src/CodeM/core/SeriesIterator.cpp", line 106, in main
pluss::Error: broadcast: incompatible shapes
pluss: the program failed. To see what went wrong and where to begin, run: pluss chronicle
```

The command ends with exit code 134.

```bash
pluss chronicle --stdout
```

````markdown
# PlussII failure report

**What happened:** The program stopped with an error from PlussII: broadcast: incompatible shapes

**Open first:** `PlussQit/src/CodeM/core/SeriesIterator.cpp:106`

**Kind:** run-time error  
**Whose problem:** not clear from the output alone (library area: the Series engine (PlussQit))

## Where to begin

1. None of the frames is your program's own: an optimised build folded your calls into the library's. Run again with `pluss run --debug` (or compile with -O0 -g) to get your line.
2. Read the message as what PlussII was asked to do and what it found: "broadcast: incompatible shapes". Check the values reaching that call (shapes, names, an empty or moved-from variable).
3. If your call matches the documentation and the values are right, this is a library bug. It was raised at PlussQit/src/CodeM/core/SeriesIterator.cpp:106, in the Series engine (PlussQit). Start there.

## The lines that matter

```text
pluss::Error: broadcast: incompatible shapes
```

## Frames, oldest first

| | Where | In | Source |
| --- | --- | --- | --- |
| PlussII | `PlussQit/src/CodeM/core/SeriesIterator.cpp:106` | `main` |  |
````


### Example 4: an exception that is not a pluss::Error

Only `pluss::Error` carries a traceback. Any other exception is reported as it was thrown, and the steps say how to find the call that threw it.

`stdthrow.cpp`:

```cpp
#include <stdexcept>

int main() {
  throw std::runtime_error("the table has no column named 'price'");
}
```

```bash
pluss run stdthrow.cpp
```

```text
libc++abi: terminating due to uncaught exception of type std::runtime_error: the table has no column named 'price'
pluss: the program failed. To see what went wrong and where to begin, run: pluss chronicle
```

The command ends with exit code 134.

```bash
pluss chronicle --stdout
```

````markdown
# PlussII failure report

**What happened:** The program stopped with an uncaught std::runtime_error: the table has no column named 'price'

**Kind:** run-time error  
**Whose problem:** not clear from the output alone

## Where to begin

1. The exception is not a pluss::Error, so it carries no traceback. Run the program under a debugger and stop where it is thrown (`lldb` or `gdb`: catch throw), or wrap the failing call in try/catch and print `e.what()` to find which call raised it.
2. Find the call in your program that leads to it. Report it as a library bug only if the call matches the documentation.

## The lines that matter

```text
std::runtime_error: the table has no column named 'price'
```
````


### Example 5: a crash that printed nothing

A program stopped by a signal has nothing to read but its exit code. The page names the signal and says how to get file and line numbers. The exit code depends on the system and the compiler: here the write through a null pointer ended in a trap (133). A program that ends with 139 gets the page for a segmentation fault instead.

`segv.cpp`:

```cpp
#include <pluss/pluss.h>

int main() {
  const auto s = pluss::make_series({1.0, 2.0, 3.0});
  int* nowhere = nullptr;
  *nowhere = static_cast<int>(s.numel());
  return 0;
}
```

```bash
pluss run segv.cpp
```

```text
pluss: the program failed. To see what went wrong and where to begin, run: pluss chronicle
exit=133
```

```bash
pluss chronicle --stdout
```

```markdown
# PlussII failure report

**What happened:** The program crashed: it ended with 133, a trap (SIGTRAP): a deliberate trap or a bad memory write that the compiler turned into one.

**Kind:** crash  
**Whose problem:** not clear from the output alone

## Where to begin

1. Run it again with `pluss run --debug segv.cpp` so the crash has file and line numbers, and under a debugger (`lldb` or `gdb`) to see where it stops.

## About this run

- Command: `pluss run segv.cpp`
- Stage: run
- Exit code: 133, a trap (SIGTRAP): a deliberate trap or a bad memory write that the compiler turned into one
- PlussII: 0.0.7 development
- Platform: macOS arm64
- When: 2026-12-11T05:31:36Z

## Reproduce

Run `pluss run segv.cpp` from the same folder.

Run `pluss doctor` and add its output if this is about building.

## Output

Nothing was captured.
```


### Example 6: a program that chose its exit code

A program that returns a non-zero code on purpose is not called a crash. The page says so, and points at the `return` that chose the code. What the program wrote to standard error is kept, so it appears under `Output`.

`exit3.cpp`:

```cpp
#include <cstdio>

int main() {
  std::fprintf(stderr, "no input file was given\n");
  return 3;
}
```

```bash
pluss run exit3.cpp
```

```text
no input file was given
```

The command ends with exit code 3.

```bash
pluss chronicle --stdout
```

````markdown
# PlussII failure report

**What happened:** The command ended with exit code 3.

**Kind:** non-zero exit  
**Whose problem:** not clear from the output alone

## Where to begin

1. The output contains no compiler error, error trace or crash code to point at. Read its last lines first.
2. If the program decided to exit with that code, look for the `return` or `exit` that chose it.

## About this run

- Command: `pluss run exit3.cpp`
- Stage: run
- Exit code: 3
- PlussII: 0.0.7 development
- Platform: macOS arm64
- When: 2026-12-11T05:31:36Z

## Reproduce

Run `pluss run exit3.cpp` from the same folder.

Run `pluss doctor` and add its output if this is about building.

## Output

```text
no input file was given
```
````


### Example 7: a function that is declared and never defined

`pluss check` keeps what the linker said. Every error is a missing symbol, so the failure is a link error, and the steps separate a missing `pluss::` symbol from a missing function of your own.

`link.cpp`:

```cpp
void promised();

int main() {
  promised();
  return 0;
}
```

```bash
pluss check link.cpp
```

```text
error: undefined symbol: promised()
pluss check: the build failed (link.cpp)
```

The command ends with exit code 1.

```bash
pluss chronicle --stdout
```

````markdown
# PlussII failure report

**What happened:** The program compiled but could not be linked: undefined symbol: promised()

**Kind:** link error  
**Whose problem:** not clear from the output alone

## Where to begin

1. A missing `pluss::` symbol means the program uses a part of PlussII that is not in the libraries it was linked with. Check that the download matches the headers (`pluss version`, `pluss doctor`).
2. A missing symbol that is your own function means a .cpp file defining it was not built: name it, or put its declaration in a header that the program includes.

## The lines that matter

```text
undefined symbol: promised()
```
````


### Example 8: several failures: listing them and choosing one

After `ce.cpp`, `rt.cpp` and `link.cpp` have each failed, three failures are kept. `--list` numbers them, newest first, and a number chosen after the command explains that one.

```bash
pluss chronicle --list
```

```text
1. 2026-12-11T05:31:43Z  pluss check link.cpp
   The program compiled but could not be linked: undefined symbol: promised()
2. 2026-12-11T05:31:40Z  pluss run rt.cpp
   The program stopped with an error from PlussII: broadcast: incompatible shapes
3. 2026-12-11T05:31:39Z  pluss run ce.cpp
   The program does not compile: no member named 'averge' in 'pluss::codem::Series'
```

The command ends with exit code 0.

```bash
pluss chronicle 3 --stdout | head -5
```

```text
# PlussII failure report

**What happened:** The program does not compile: no member named 'averge' in 'pluss::codem::Series'

**Open first:** `~/chronicle_demo/ce.cpp:5`
```


### Example 9: adding the program's text

The page leaves the program out unless it is asked. `--include-source` adds the main file, after the output.

```bash
pluss run exit3.cpp
```

```bash
pluss chronicle --include-source --stdout
```

The page ends with:

````markdown
## Program (exit3.cpp)

```text
#include <cstdio>

int main() {
  std::fprintf(stderr, "no input file was given\n");
  return 3;
}
```

---

To send this: open an issue at https://github.com/plussible/PlussII/issues and attach this file. It was made on this machine and nothing was sent anywhere. The home folder and user name were replaced by `~`, and the program's text is included as you asked.
````


### Example 10: choosing the file the page is written to

`--out` names the file. The summary says where the page is.

```bash
pluss run ce.cpp
pluss chronicle --out reports/ce-failure.md
```

```text
The program does not compile: no member named 'averge' in 'pluss::codem::Series'
Open first: ~/chronicle_demo/ce.cpp:5
  1. Open ~/chronicle_demo/ce.cpp:5 (in ce.cpp or a file it includes) and fix the first error only: no member named 'averge' in 'pluss::codem::Series'. Later errors are often caused by it.
  2. The name or the argument types do not match what PlussII offers. Look the function up in the API reference (https://plussii.com/docs/api) and compare the arguments. Method names are one or two lowercase words.

The full report is in reports/ce-failure.md. Read it, then attach it to an issue. Nothing was sent.
```


### Example 11: a page that cannot be written

When the folder does not exist, or may not be written to, the command says so and ends with exit code 1. `--stdout` prints the page instead.

```bash
pluss chronicle --out no-such-folder/report.md
```

```text
pluss chronicle: cannot write no-such-folder/report.md (does the folder exist, and may it be written to?). Use --stdout to print the report instead.
```

The command ends with exit code 1.


### Example 12: failing tests, from a test framework's own output

A test program that prints Catch2's report is explained by piping its output in. Standard error is joined to standard output with `2>&1` so that nothing is missed.

`shipping_tests.cpp`:

```cpp
#include <catch2/catch_test_macros.hpp>

static double shipping(double kilos) { return kilos > 10 ? 25.0 : 10.0; }

TEST_CASE("light parcels cost 10") { REQUIRE(shipping(3.0) == 10.0); }

TEST_CASE("a parcel of exactly 10 kg costs 25") { REQUIRE(shipping(10.0) == 25.0); }
```

```bash
./shipping_tests 2>&1 | pluss chronicle - --stdout
```

````markdown
# PlussII failure report

**What happened:** Tests failed: shipping_tests.cpp:7: FAILED:

**Kind:** failing tests  
**Whose problem:** not clear from the output alone

## Where to begin

1. Run only the failing test by name (`pluss test <name>`) so the output is short.
2. Read the expected and actual values in the first failure. Decide whether the test's expectation or the code is wrong before changing either.
3. If the test is the library's own, attach this report as a bug.

## The lines that matter

```text
shipping_tests.cpp:7: FAILED:
  REQUIRE( shipping(10.0) == 25.0 )
test cases: 2 | 1 passed | 1 failed
assertions: 2 | 1 passed | 1 failed
```

## About this run

- Command: `(text piped to pluss chronicle)`
- Stage: unknown
- Exit code: not known (the text was piped in)
- PlussII: 0.0.7 development
- Platform: macOS arm64
- When: 2026-12-11T05:30:28Z
````

The page then holds the program's output, with Catch2's banner and the failing assertion, under `Output`. Piped text has no recorded command, stage or exit code, so the page says the exit code is not known.

### Example 13: a build that could not be set up

The text of a CMake configuration failure. No code was compiled, so the problem is named as this machine's setup; the lines that matter are the ones that say what is missing.

```bash
cmake -S . -B build 2>&1 | pluss chronicle - --stdout
```

````markdown
# PlussII failure report

**What happened:** The build could not be set up (before any of your code was compiled).

**Kind:** build setup  
**Whose problem:** this machine's setup

## Where to begin

1. Run `pluss doctor`. It builds and runs a small program and says which part of the setup is missing.
2. If it reports a missing compiler or CMake, install it and run your command again.
3. If `pluss doctor` passes and this still fails, the problem is in this project's CMake or plussmap.toml: attach this report.

## The lines that matter

```text
CMake Error at CMakeLists.txt:3 (find_package):
  Could not find a package configuration file provided by "NoSuchPackage"
```
````


### Example 14: errors that are all inside PlussII

When every error is in a PlussII header and none is in the program's own file, the page names the library as the more likely owner, and the area the first error is in. The text was written for this example and is given in full.

```text
/Users/example/PlussII/PlussQit/include/pluss/codem/series_ops.h:212:9: error: static assertion failed due to requirement 'sizeof(float) == 8': element width mismatch
/Users/example/PlussII/PlussQit/include/pluss/codem/series_ops.h:318:21: error: no matching function for call to 'widen'
/Users/example/PlussII/PlussMa/include/pluss/subsp/math/linalg.h:77:14: error: no member named 'rows' in 'pluss::codem::Series'
3 errors generated.
```

```bash
pluss chronicle - --stdout < library-errors.txt
```

````markdown
# PlussII failure report

**What happened:** The program does not compile: static assertion failed due to requirement 'sizeof(float) == 8': element width mismatch

**Open first:** `~/PlussII/PlussQit/include/pluss/codem/series_ops.h:212`

**Kind:** compile error  
**Whose problem:** most likely PlussII (a library bug, if the program is minimal) (library area: the Series engine (PlussQit))

## Where to begin

1. Every error is inside PlussII's own headers, starting at ~/PlussII/PlussQit/include/pluss/codem/series_ops.h:212. If the program is small and uses PlussII as documented, this is a library bug: attach this report.
2. Check that the compiler is one PlussII supports (C++20; `pluss doctor` shows what was found).

## The lines that matter

```text
~/PlussII/PlussQit/include/pluss/codem/series_ops.h:212:9: error: static assertion failed due to requirement 'sizeof(float) == 8': element width mismatch
~/PlussII/PlussQit/include/pluss/codem/series_ops.h:318:21: error: no matching function for call to 'widen'
~/PlussII/PlussMa/include/pluss/subsp/math/linalg.h:77:14: error: no member named 'rows' in 'pluss::codem::Series'
```
````


### Example 15: an error that has nothing to do with PlussII

The command is not only for PlussII programs. For an error in plain C++ it says so, and does not send you to the PlussII reference.

`plain.cpp`:

```cpp
#include <iostream>

int main() {
  int count = 3
  std::cout << count << '\n';
}
```

```bash
c++ -std=c++20 plain.cpp 2>&1 | pluss chronicle - --stdout
```

````markdown
# PlussII failure report

**What happened:** The program does not compile: expected ';' at end of declaration

**Open first:** `plain.cpp:4`

**Kind:** compile error  
**Whose problem:** most likely the program (start there)

## Where to begin

1. Open plain.cpp:4 and fix the first error only: expected ';' at end of declaration. Later errors are often caused by it.
2. Nothing in these errors mentions PlussII, so this is most likely plain C++ in the program itself.

## The lines that matter

```text
plain.cpp:4:16: error: expected ';' at end of declaration
```
````


### Example 16: a Windows compiler's errors, and the user's name

MSVC prints `file(line): error Cnnnn: message`, without a column. The page reads it, passes on the suggestion in the `note:` line, and replaces the user name, even one with a space in it, by `~`. The text was written for this example.

```text
C:\Users\Ada Lovelace\work\forecast.cpp(14): error C2039: 'averge': is not a member of 'pluss::Series'
see declaration of 'pluss::Series'
/home/example/work/forecast.cpp:14:5: note: did you mean 'average'?
```

```bash
pluss chronicle - --stdout < msvc-errors.txt
```

````markdown
# PlussII failure report

**What happened:** The program does not compile: 'averge': is not a member of 'pluss::Series'

**Open first:** `~\work\forecast.cpp:14`

**Kind:** compile error  
**Whose problem:** most likely the program (start there)

## Where to begin

1. Open ~\work\forecast.cpp:14 and fix the first error only: 'averge': is not a member of 'pluss::Series'. Later errors are often caused by it.
2. The compiler suggests a fix: did you mean 'average'? (~/work/forecast.cpp:14)
3. If the code matches the documentation and still does not compile, report it as a library bug: attach this report and the smallest program that fails.

## The lines that matter

```text
~\work\forecast.cpp:14: error: 'averge': is not a member of 'pluss::Series'
```

## Output

```text
~\work\forecast.cpp(14): error C2039: 'averge': is not a member of 'pluss::Series'
see declaration of 'pluss::Series'
~/work/forecast.cpp:14:5: note: did you mean 'average'?
```
````

Neither `Ada Lovelace` nor `example` is in the page.

### Example 17: deleting the kept failures

`--clear` removes the kept failures and counts them. With none kept, the command says how failures get kept and how to explain text from elsewhere.

```bash
pluss run exit3.cpp
pluss run ce.cpp
pluss chronicle --clear
pluss chronicle
```

```text
pluss chronicle: deleted 2 saved failures
No failure is kept on this machine. Failures of `pluss run`, `pluss check`, `pluss build` and `pluss test` are saved as they happen.
To analyse text from anywhere else: program 2>&1 | pluss chronicle -
```

The command ends with exit code 0.


### Example 18: keeping nothing

With `PLUSS_NO_CHRONICLE` set, a failing command keeps no record, and the program's exit code is unchanged.

```bash
PLUSS_NO_CHRONICLE=1 pluss run exit3.cpp
echo $?
pluss chronicle --list
```

```text
no input file was given
3
No failures are kept on this machine.
```


### Example 19: a number that is not kept, and an option that does not exist

A wrong request is answered with what is wrong and ends with exit code 2. Here one failure is kept.

```bash
pluss chronicle 4
```

```text
pluss chronicle: 4 is not a saved failure; 1 is kept, numbered 1 (see: pluss chronicle --list)
```

The command ends with exit code 2.

```bash
pluss chronicle --everything
```

```text
pluss chronicle: unknown option '--everything'
usage: pluss chronicle [N] [--out file] [--stdout] [--include-source]
       pluss chronicle -            analyse text piped in, for example: program 2>&1 | pluss chronicle -
       pluss chronicle --list       the failures kept on this machine
       pluss chronicle --clear      delete them
```

The command ends with exit code 2.

```bash
pluss chronicle --out
```

```text
pluss chronicle: --out needs a file name
usage: pluss chronicle [N] [--out file] [--stdout] [--include-source]
       pluss chronicle -            analyse text piped in, for example: program 2>&1 | pluss chronicle -
       pluss chronicle --list       the failures kept on this machine
       pluss chronicle --clear      delete them
```

The command ends with exit code 2.


### Example 20: only the newest 25 failures are kept

After 27 failures, the oldest two are gone. Number 25 is the oldest that remains and number 26 does not exist.

```bash
for i in $(seq 1 27); do pluss run exit3.cpp; done
ls "$PLUSS_CACHE_DIR/chronicle" | wc -l
pluss chronicle 26
```

```text
25
pluss chronicle: 26 is not a saved failure; 25 are kept, numbered 1-25 (see: pluss chronicle --list)
```

The command ends with exit code 2.


### Example 21: a kept failure, as it is stored

A failure is a plain text file named for the second it happened, in the `chronicle` folder of the cache folder. Here the cache folder was chosen with `PLUSS_CACHE_DIR`. The output is stored as printed, and the paths are shortened to `~` here for the page only.

```bash
pluss run exit3.cpp
ls "$PLUSS_CACHE_DIR/chronicle"
cat "$PLUSS_CACHE_DIR"/chronicle/*.txt
```

```text
20261211T053125Z.txt

pluss-failure-record 1
when: 2026-12-11T05:31:25Z
command: pluss run exit3.cpp
version: 0.0.7 development
platform: macOS arm64
stage: run
source: ~/chronicle_demo/exit3.cpp
advice: 
code: 3
captured: yes
--- output ---
no input file was given
```


## See also

[`pluss run`](cli-run.md) · [`pluss check`](cli-check.md) · [`pluss build`](cli-build.md) · [`pluss test`](cli-test.md) ·
[`pluss doctor`](cli-doctor.md)
