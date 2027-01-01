// pluss help: the one-screen list of commands, and a full page for each command, enough to use it without looking
// anywhere else. A page states what the parsers in this folder (and tools/notebook) accept; change them together.
#pragma once

#include <ostream>
#include <string>
#include <string_view>
#include <vector>

namespace pluss_cli::help {

struct Topic {
  std::string_view name;      // what follows `pluss help`, for example "run" or "kernel install"
  std::string_view overview;  // its lines in the list of commands; empty for a page that is not listed there
  std::string_view page;
};

inline constexpr Topic kTopics[] = {
    {"run",
     "  pluss run --target name ... [-- args]             build and run programs of the project here (plussmap.toml)\n"
     "  pluss run --project [-- args]                     build and run every program of the project here\n"
     "  pluss run program.cpp [more.pls ...] [-- args]     build each program (a file with main) and run it; the\n"
     "                                                     .cpp beside each local header it includes is built in\n",
     R"(pluss run - build a program and run it, in one step

USAGE
  pluss run program.cpp [more.cpp ...] [options] [-- arguments]     one-off files, built with nothing from a project
  pluss run --target name ... [options] [-- arguments]              programs of the project, from its folder
  pluss run --project [options] [-- arguments]                      every program of the project, from its folder

  Naming nothing is an error: there is nothing to run. Files and --target or --project do not mix, and --target and
  --project do not mix either.

SOURCE FILES
  Each file you name is a program of its own and needs its own int main(). Files end in .cpp, .cc, .cxx or .pls.
  Experimental .pls files support typed let declarations and multiple returns.
  A .cpp file that includes <pluss/tils/niche.h> gets the same syntax; <pluss/tils.h> alone does not.
  Bind multiple results with let x, y = compute(); and discard unused results with let _, y = compute();
  In out.format, {expression:spec} reads the value from your code: out.format("{name} is {age + 1:>3}")
  passes name and age + 1 for you. Any expression works, with {x=} to print "x=3" and {x:{width}.{prec}f} for
  computed widths.
  Pluss translates them to C++20 in the build cache. A project can list .pls sources in plussmap.toml.
  Do not name the files that only implement a header: for every local header a program includes, the .cpp that
  implements it (beside the header, or at the same place under src/) is compiled and linked for you.
  A name without its extension is the file of that name: pluss run hello finds hello.cpp.
  Several programs are built and run one after another, stopping at the first that fails. A file that has not changed
  is not built again: it only runs.
  The first argument that is neither an option nor a source file starts your program's arguments; so does "--".
  Use "--" whenever an argument looks like an option or a source file.

  --release             optimise fully, no debug information
  --debug               no optimisation, debug information
                        (without either: optimised, keeping readable stack traces)
  --jobs N              files compiled at once, 1 to 256 (default: the cores, up to 8)
  --compiler path       the C++ compiler to build with, a name on the path or the path to it; the same as CXX for this command,
                        and it wins over CXX and over compiler = in plussmap.toml
  --clean               discard the cached build and compile everything again
  --verbose             show the build as it happens
  --parallel            with several programs, run them at the same time; each line is printed as the program writes it,
                        after the program's name. A program that fails does not stop the others: all of them finish,
                        each failure is listed, and the exit code is the first failure's. Programs share nothing:
                        one that needs another's output or result is not for --parallel.
  --report              also write <program>-report.html here: everything printed, with its tables and plots
  --report=page.html    the same, under a name you choose (one program only). Tables and plots go into the page
                        instead of opening windows.

A PROJECT
  Inside the project's folder (a plussmap.toml here or above, or else a folder laid out as src/ lib/ include/ tests/;
  see: pluss help plussmap.toml), --target name ... builds and runs those programs, by target name or by file (a.cpp),
  together with everything they depend on, and --project builds the whole project if it is not built yet and runs every
  program in it except those marked "default = false". Programs run in turn, or together with --parallel. A folder with
  only a CMakeLists.txt is built with CMake.

  --release, --debug    as above
  --profile name        relwithdebinfo (the default), release, debug, or a [profile.name] of plussmap.toml
  --with name           turn an [option.name] of plussmap.toml on
  --without name        turn it off
  --platform name       build and run for a [platform.name] of plussmap.toml (see: pluss help plussmap.toml)
  --jobs N              files compiled at once, 1 to 999
  --compiler path       the C++ compiler to build with, a name on the path or the path to it; the same as CXX for this command,
                        and it wins over CXX and over compiler = in plussmap.toml
  --build-dir path      put the build in this folder instead of the cache
  --clean               discard the build first
  --verbose             show every command as it runs
  -k, --keep-going      carry on past a failed step and report every failure
  -- arguments          everything after it is given to your program, after the target's "args"

  A CMake folder takes only --target, --build-dir, --jobs (1 to 256), --release, --debug, --clean and --verbose.

A FILE AGAINST A PROJECT
  pluss run file.cpp --project <folder> builds that file against the project's libraries, without adding it to
  plussmap.toml. It links the library called pluss when there is one, and otherwise all of them; --target, once for
  each, names others.

  --project <folder> also works with build and test (and run without a file): it names the project to use when you
  are not inside it, as in pluss test --project ../shop.

WHAT IT WRITES
  Objects and programs go into a cache folder, not beside your sources; only what changed is rebuilt.
  PLUSS_CACHE_DIR moves the cache (see: pluss help environment).

EXIT CODE
  Your program's exit code. 1 when the build fails; 2 when the command line is wrong.

WHEN IT FAILS
  pluss chronicle explains the last failure. pluss doctor checks that this machine can build.

EXAMPLES
  pluss run hello.cpp
  pluss run example.pls
  pluss run hello.cpp -- --rows 10 data.csv
  pluss run first.cpp second.cpp --parallel
  pluss run analysis.cpp --release --report=analysis.html
  pluss run --project                         every program of the project
  pluss run --project --parallel              all of them at the same time
  pluss run --target till --profile release
)"},
    {"build",
     "  pluss build program.cpp [more.cpp ...]             build the files without running them\n"
     "  pluss build --target name ...                      build programs and libraries of the project, and what they use\n"
     "  pluss build --project                              build the whole project\n",
     R"(pluss build - compile and link a project without running it

USAGE
  pluss build program.cpp [more.cpp ...] [options]     one-off files: built, not run, with nothing from a project
  pluss build --target name ... [options]              targets of the project, from its folder
  pluss build --project [options]                      the whole project, from its folder

  The project is a plussmap.toml in this folder or above, or else a folder laid out as src/ lib/ include/ tests/
  (see: pluss help plussmap.toml). A folder with only a CMakeLists.txt is built with CMake.
  Naming nothing is an error: there is nothing to build. A name without its extension is the file of that name.
  --project builds every library and program. Tests are built by pluss test, and a target marked "default = false"
  only when you name it with --target. A named target is built together with everything it depends on.

OPTIONS
  --target name ...     build these targets, by name or by the file of a program (a.cpp)
  --project             build everything the project builds by default
  --release             optimise fully
  --debug               debug information, no optimisation
  --profile name        relwithdebinfo (the default), release, debug, or a [profile.name] of plussmap.toml
  --with name           turn an [option.name] of plussmap.toml on
  --without name        turn it off
  --platform name       build for a [platform.name] of plussmap.toml (see: pluss help plussmap.toml)
  --jobs N              files compiled at once, 1 to 999
  --compiler path       the C++ compiler to build with, a name on the path or the path to it; the same as CXX for this command,
                        and it wins over CXX and over compiler = in plussmap.toml
  --build-dir path      put the results in this folder instead of the cache
  --clean               discard what was built and start again
  --verbose             show every command as it runs
  -k, --keep-going      carry on past a failed step and report every failure
  --unlisted            build nothing: list the source files in an examples, test or tests folder that no target builds (exit 1 if any)

  A CMake folder takes only --target, --build-dir, --jobs (1 to 256), --release, --debug, --clean and --verbose.

WHAT IT WRITES
  Without --build-dir the results go to a cache folder and nothing is written beside your sources. Each profile and
  set of options is kept apart, so switching back does not rebuild. --clean deletes only folders pluss built into.

EXIT CODE
  0 built; 1 a step failed; 2 the command line or plussmap.toml is wrong.

EXAMPLES
  pluss build hello.cpp
  pluss build --project
  pluss build --target prices till
  pluss build --project --release --jobs 8
  pluss build --project --build-dir out --verbose
)"},
    {"package",
     "  pluss package [--out folder] [--suffix name]       lay out and zip the download [package] describes\n",
     R"(pluss package - make a zip to hand to others, as [package] in plussmap.toml describes

USAGE
  pluss package [--out folder] [--suffix name] [options]

  Builds the targets [package] names (a release build), lays them out and zips them. The result is
  <name>-<version>-<system>-<processor>.zip, and its path is printed.

OPTIONS
  --out folder          where the zip goes (default: dist/ in the project)
  --suffix name         add -name to the zip's name, to tell two flavours of one version apart
  --with name, --without name, --profile name, --platform name, --jobs N, --build-dir path, --clean, --verbose,
  -k, --project folder
                        as for pluss build. Targets cannot be named: [package] names them.

THE [package] TABLE
  name, version         the name of the zip
  targets               what to build and include: programs go to bin/, libraries to lib/
  include               folders of headers the users of your libraries need
  rename                a different file name for a program, for example rename = { report_cli = "report" }
  [package.files]       other files: "folder in the zip" = ["patterns that fill it"]

EXIT CODE
  0 the zip was written; 1 the build failed; 2 there is no [package] or the command line is wrong.

EXAMPLE
  In plussmap.toml:
    [package]
    name = "shop"
    version = "1.0.0"
    targets = ["till"]

    [package.files]
    "licenses" = ["LICENSE"]

  pluss package --out ../releases --suffix preview
)"},
    {"cache",
     "  pluss cache [clean [--older-than days] [--dry-run]] list the build cache, or remove the old build folders\n",
     R"(pluss cache - see what the build cache holds, and remove the old

USAGE
  pluss cache
  pluss cache clean [--older-than days] [--dry-run] [--yes]

  pluss builds into a cache folder of its own, one build folder for each project and way of building, and for the
  programs run with pluss run file.cpp. They hold only what can be built again, and they grow. `pluss cache` lists
  them with their size, when each was last used and what it is for. `pluss cache clean` removes the ones not used for
  30 days (--older-than days changes that; 0 means every one, and asks first). A folder used within the last hour is
  never removed. The downloads of dependencies and of the third-party packs are left alone.

OPTIONS
  --older-than days     remove build folders not used for this many days (default 30; 0: all, after asking)
  --dry-run             list what would be removed, and remove nothing
  --yes                 do not ask before removing every build folder (--older-than 0)

EXIT CODE
  0 done; 1 a folder could not be removed, or you did not confirm; 2 the command line is wrong.

EXAMPLE
  pluss cache
  pluss cache clean --dry-run
  pluss cache clean --older-than 7
)"},
    {"install",
     "  pluss install --prefix folder [name ...]           put the project's libraries and headers in a folder others can use\n",
     R"(pluss install - put the libraries of a project where other projects find them

USAGE
  pluss install --prefix folder [name ...] [options]

  Builds the libraries named (every static or shared library of the project when none is named, with the
  libraries they use), and writes under the folder:
    include/                      the headers of each library's public-include folders
    lib/                          the library files
    lib/pkgconfig/<name>.pc       for pkg-config and for a pluss project that names the folder
    lib/cmake/<name>/<name>Config.cmake
                                  for CMake's find_package; it makes the imported target <name>::<name>

  A pluss project then writes prefix = "folder" in [dependency.<name>] or under [project], and a CMake project
  runs find_package(<name>) with the folder in CMAKE_PREFIX_PATH.

  This is not the notebook kernel: to register one, see pluss kernel install.

OPTIONS
  --prefix folder       where to install (required; created when it is not there)
  --with name, --without name, --profile name, --platform name, --jobs N, --build-dir path, --clean, --verbose,
  -k, --project folder
                        as for pluss build. The default profile is release.
  name ...              the libraries to install; programs and tests are refused

EXIT CODE
  0 installed; 1 the build or the install failed; 2 no --prefix, no library, or the command line is wrong.

EXAMPLE
  pluss install --prefix ~/deps
  pluss install --prefix ~/deps geometry
)"},
    {"test",
     "  pluss test [name ...]                             build and run the project's tests, several at once\n",
     R"(pluss test - build the project's tests and run them, several at once

USAGE
  pluss test [folder] [name ...] [options]

WHAT A TEST IS
  An ordinary program that passes when it ends with exit code 0. No test framework is needed, and one you already
  use works as it is. In plussmap.toml it is a target with type = "test"; in a folder without one, a .cpp with a main()
  under tests/. Other files there are helpers shared by the tests.

OPTIONS
  name ...              run only the tests whose names contain one of these words
                        (this also runs tests marked "default = false")
  --release, --debug, --profile name, --with name, --without name, --platform name, --build-dir path, --clean,
  --verbose, -k, --project folder
                        as for pluss build
  --unlisted            run nothing: list the test files that no target builds (exit 1 if any)
  --jobs N              files compiled at once, and tests run at once, 1 to 999
  --compiler path       the C++ compiler to build with, a name on the path or the path to it; the same as CXX for this command,
                        and it wins over CXX and over compiler = in plussmap.toml
  --test-jobs N         tests run at once, without limiting the compiles
  --timeout N           seconds after which a test that names no limit of its own is stopped
  -- arguments          given to every test program chosen, after its "args"

OUTPUT AND EXIT CODE
  One line per test: passed or FAILED. A failed test's output is shown under its line. A test the system stops for
  lack of memory is run again on its own. The last line counts the tests that passed.
  0 every test passed; 1 one failed, or the build did; 2 there are no tests, none matches, or the command line is wrong.

EXAMPLES
  pluss test
  pluss test parser              only tests with "parser" in the name
  pluss test --debug -k
)"},
    {"check",
     "  pluss check file.cpp|file.pls [--json]             build without running; list errors (- reads stdin)\n",
     R"(pluss check - find out whether a program compiles and links, without running it

USAGE
  pluss check file.cpp [more.cpp ...] [options]
  pluss check - [options]                            the program comes on standard input

  Each file is checked on its own, as pluss run would build it: the .cpp beside each local header it includes is
  built with it.

OPTIONS
  -                     read the source from standard input
  --json                answer as JSON, for editors and other tools
  --release, --debug    build type (default: optimised, keeping readable stack traces)
  --jobs N              files compiled at once, 1 to 256
  --compiler path       the C++ compiler to build with, a name on the path or the path to it; the same as CXX for this command,
                        and it wins over CXX and over compiler = in plussmap.toml
  --clean               discard the cached build first
  --verbose             show the build

OUTPUT
  "ok: file.cpp compiles and links ..." or one line per problem: file:line:column: severity: message.
  With --json: {"file", "ok", "stage", "diagnostics": [{"file", "line", "column", "severity", "message"}]}; "advice"
  is added for a missing or second main(), and "output" when no diagnostic could be read. Several files give a list.

  If this download links libraries installed somewhere else (a conda environment, say), set CMAKE_PREFIX_PATH to
  that folder.

EXIT CODE
  0 everything builds; 1 something does not; 2 the command line is wrong.

EXAMPLES
  pluss check main.cpp
  pluss check example.pls
  pluss check main.cpp --json
  cat snippet.cpp | pluss check -
)"},
    {"update",
     "  pluss update [--check] [--yes] [--dir folder]      download the newest release and make `pluss` run it\n",
     R"(pluss update - install the newest PlussII and make the pluss command run it

USAGE
  pluss update [--check] [--yes] [--channel steady|transient] [--dir folder] [--cpu] [--no-path] [--force]

  Reads the list of published releases for this machine and, when there is a newer one than this download, names the
  file and its size and asks before downloading it. It then checks the download against its published checksum,
  unpacks it, and runs its `pluss setup`, so that the pluss command in every new terminal runs the new one.

  It installs in ~/.pluss/sdk/<channel> (steady or transient), or <folder>/sdk/<channel> with --dir, the same place the
  install script uses. A copy already there is replaced. A download you unzipped yourself somewhere else is never
  changed or removed; it simply stops being the one your terminals run. Nothing is changed unless the checksum matches,
  and a failed step puts the old copy back.

OPTIONS
  --check               say whether a newer release exists and where it would go; download nothing
  --yes                 do not ask (needed when it is run by a script)
  --channel name        steady or transient. The default is the channel of this download; a download built from source
                        has none, so name one
  --dir folder          install in folder/sdk/<channel> and set up folder/bin, instead of ~/.pluss
  --cpu                 take the download without a GPU backend. By default a copy keeps the flavour it has: a Mac with
                        Apple Silicon takes the one with the GPU backend; every other machine takes the plain
                        one, and a copy that is the CUDA download stays on CUDA
  --no-path             make the link only; add the folder to PATH yourself
  --force               install even when this download is already the newest

AFTER AN UPDATE
  Notebook kernels follow the download that pluss setup chose, so the new one is what they run the next time they start;
  update makes what they need from it before it ends. A kernel made by a version before that stays on its old download
  until pluss kernel check --fix makes it follow; pluss kernel clean removes what is left.

  On Windows a running program cannot be replaced, so when this download is the one in <channel>, the new copy goes
  in <channel>-2 instead (and back again at the next update).

EXIT CODE
  0 done, or nothing newer; 1 a step failed (nothing was changed); 2 the command line is wrong.

EXAMPLES
  pluss update --check
  pluss update
  pluss update --channel steady --dir ~/tools/plussii
)"},
    {"doc",
     "  pluss doc name [--full] [--link | --open]          a method's or type's documentation, here in the terminal\n",
     R"(pluss doc - read the documentation of a method or a type in the terminal, with no network

USAGE
  pluss doc <name> [--full]
  pluss doc <name> --link | --open

WHAT A NAME IS
  The title of a page: Series::cumsum, DataFrame::head, Series, flash::histplot. Case does not matter, and "." or
  "::" may be used. An accessor's method needs no accessor: Series::movmean finds Series::StatAccessor::movmean.
  A method named alone (movmean) is shown when only one type has it, and otherwise the types that have it are listed.

WHAT IT SHOWS
  A method     its signatures, what it does and its first example with the output
  A type       what it is and every member, one line each
  Anything else (a guide)  the whole page
  A name that matches nothing says so and suggests: "Did you mean" for a misspelling, the other types that have the
  method, related pages, and the pluss ask command to search with.

OPTIONS
  --full       the whole page: parameters, returns, errors and every example
  --link       where the page is: a file with a line number (a link in most editors' terminals) and its web address
  --open       open that file, in VS Code when run from its terminal

WHERE PAGES COME FROM
  The documentation in this download, so no network is needed. PLUSS_DOCS_DIR reads a folder of documentation sources
  instead. A page that is in neither is fetched from plussii.com once and kept in your cache folder.

WHICH COMMAND
  You know the name:            pluss doc
  You know only what you want:  pluss ask

EXIT CODE
  0 shown; 1 no page, several pages, or the page cannot be read; 2 the command line is wrong.

EXAMPLES
  pluss doc Series::cumsum
  pluss doc DataFrame
  pluss doc DataFrame::head --full
  pluss doc Series::movmean --open
)"},
    {"ask",
     "  pluss ask [--search | --provider ollama|openai --model name] question\n"
     "                                                     compose supported code, find docs, or ask your model\n"
     "      --offline | --refresh    use bundled docs only | check the published docs now\n"
     "      --json                   print the answer as one JSON object\n",
     R"(pluss ask - ask how to do something with PlussII

USAGE
  pluss ask [options] "question"
  pluss ask [options] -                   the question comes on standard input

WHAT ANSWERS
  By default no model and no account is used. pluss first tries to write the program itself from documented
  operations (Series operations on numbers in [ ], DataFrame work on a CSV file, charts of a CSV file's columns, and
  one finite-difference option algorithm). If it cannot do the whole request safely, it says why or that it is not
  implemented yet, and lists the matching documentation pages with their signatures and links. It never claims a program was compiled: check it with
  pluss check or pluss run.

OPTIONS
  --search              only list matching pages; never compose or call a model
  --example             print one complete documented program on the topic, copied from its page
  --top N               how many pages the answer may draw from, 1 to 8 (default 5)
  --json                print the answer as one JSON object on standard output (route, revision, pages, program, checked,
                        message); cannot be combined with --example or --provider
  --offline             use only the documentation in this download; contact nothing on plussii.com
  --refresh             check for newer published documentation now (otherwise every six hours)
                        --offline and --refresh cannot be used together
  --provider ollama|openai
                        have a model answer. Your question and the matching pages are sent to it.
  --model name          which model; required with --provider

SETTING UP A MODEL
  ollama   runs on your machine. Address: PLUSS_ASK_OLLAMA_URL (default http://127.0.0.1:11434/api/chat; it must be
           a local address).
  openai   needs your own key in OPENAI_API_KEY.
  PLUSS_ASK_PROVIDER and PLUSS_ASK_MODEL set the two options once for every call.

EXIT CODE
  0 answered; 1 the download or the model could not be used; 2 the command line or settings are wrong.

EXAMPLES
  pluss ask "mean of the squares of [1, 4, 9]"
  pluss ask --search "rolling window"
  pluss ask --example --offline "Series cumsum"
  pluss ask --provider ollama --model MODEL "how do I join two DataFrames?"
)"},
    {"chronicle",
     "  pluss chronicle [N] [--include-source] [--stdout]  explain the last failure: what, where, and where to begin\n"
     "  pluss chronicle -                                  the same for text piped in: program 2>&1 | pluss chronicle -\n"
     "  pluss chronicle --list | --clear                   the failures kept on this machine (only here) | delete them\n",
     R"(pluss chronicle - explain a failure: what happened, where to look first, and what to do

USAGE
  pluss chronicle [N] [--out file] [--stdout] [--include-source]
  pluss chronicle - [--out file] [--stdout]
  pluss chronicle --list
  pluss chronicle --clear

  With no arguments it explains the newest failure: it prints what happened, the place to open first and the first
  two steps, and writes the full page to pluss-chronicle.md here. Read the page, then attach it to an issue if you
  want help. Nothing is sent anywhere.

OPTIONS
  N                     which kept failure, as --list numbers them; 1 is the newest and the default
  -                     explain text from standard input: a log from any compiler, CMake, a test run or a program
  --out file            write the page to this file (an existing file is replaced)
  --stdout              print the page; write no file
  --include-source      add the text of the program's main file to the page (never included otherwise)
  --list                every kept failure, newest first
  --clear               delete them all

WHAT IS KEPT
  When pluss run or pluss check fails, the command and what it printed are kept on this machine (the newest 25).
  A failed pluss build or pluss test keeps only the command and its exit code: pipe its output in with "-" for the
  details. Set PLUSS_NO_CHRONICLE=1 to keep nothing.

EXIT CODE
  0 explained, listed or cleared, or nothing to explain; 1 the page cannot be written; 2 the command line is wrong.

EXAMPLES
  pluss run main.cpp            fails
  pluss chronicle
  pluss chronicle --list
  pluss chronicle 2 --include-source
  make 2>&1 | pluss chronicle -
)"},
    {"find",
     "  pluss find name --prefix folder                    show what pluss works out about an installed library\n",
     R"(pluss find - show what pluss works out about an installed library, and from which files

USAGE
  pluss find name --prefix folder [--component name ...] [--search folder ...]

  A [dependency.name] with a prefix and nothing else is built from what the library installed: its include folders, its
  defines, and the libraries to link. This prints exactly that, with the files it was read from, so you can see what a
  build will use, or copy lines into plussmap.toml to say it yourself.

OPTIONS
  name                  the library: fmt, nlopt, boost, torch
  --prefix folder       where it is installed (the folder with include/ and lib/)
  --component name      a compiled part of a large library, as in boost's filesystem; give it once for each
  --search folder       another folder to look in for libraries this one needs (CMAKE_PREFIX_PATH is read too)

HOW IT LOOKS
  In this order, stopping at the first that answers: a rule for Torch, whose own files are scripts; the CMake package
  records under lib/cmake (read as text; CMake is not run and need not be installed); the pkg-config file under
  lib/pkgconfig (read as text); the folder's include/ and the libraries in lib/ that carry the name.

EXIT CODE
  0 found; 1 nothing in the folder describes the library; 2 the command line is wrong.

EXAMPLES
  pluss find fmt --prefix /opt/homebrew/opt/fmt
  pluss find boost --prefix /opt/homebrew/opt/boost --component filesystem
)"},
    {"new",
     "  pluss new name                                     start a project in a new folder\n",
     R"(pluss new - start a project in a new folder

USAGE
  pluss new name

  name                  letters, digits, '_' and '-'. The folder must not exist, or be empty.

WHAT IT CREATES
  name/main.cpp             a small program that loads a built-in dataset and prints it
  name/plussmap.toml           the project: one program, linked with PlussII
  name/CMakeLists.txt       the same for CMake, for editors and other build tools
  name/CMakePresets.json    points CMake at this download
  name/.vscode/c_cpp_properties.json   points VS Code's IntelliSense at plussmap.commands.json
  name/.gitignore, name/README.md

EXIT CODE
  0 created; 1 the folder is not empty; 2 the name is missing or not allowed.

EXAMPLE
  pluss new sales-report
  cd sales-report
  pluss run --project
)"},
    {"init",
     "  pluss init [folder]                                write the plussmap.toml that a folder's layout stands for\n",
     R"(pluss init - write out the plussmap.toml that your folder already stands for

USAGE
  pluss init [folder]                     default: the current folder

  A folder with sources in src/ or lib/ can be built with no file at all. Run pluss init when you want to change
  something (a flag, a dependency, an option): it writes the plussmap.toml describing what was being built, for you to
  edit. See: pluss help plussmap.toml

EXIT CODE
  0 written; 1 there is already a plussmap.toml, or there are no sources in src/ or lib/; 2 more than one folder given.

EXAMPLE
  pluss init
  pluss build --project
)"},
    {"plussmap.toml", "",
     R"(plussmap.toml - the file that describes a project

WITHOUT THE FILE
  A folder laid out like this builds with no file: src/ (the program), lib/<name>/ (libraries), include/ (headers),
  tests/ (one test per file with a main()). pluss init writes out the matching plussmap.toml.

THE SHORT FORM
  A file that names no target takes them from those folders, so this is a whole project file:

  [project]
  name = "shop"
  deps = ["pluss"]                 # what every target depends on

  include/ is on the include path whether or not the file writes targets. Headers in folders below it are
  named from there: #include <folder1/subfolder1/one.h>.

A SMALL ONE
  [project]
  name = "shop"

  [target.prices]                  # a library
  type = "static"
  sources = ["src/prices.cpp"]
  public-include = ["include"]

  [target.till]                    # a program using it and PlussII
  sources = ["src/till.cpp"]
  deps = ["prices", "pluss"]

  [target.prices_test]             # run by pluss test
  type = "test"
  sources = ["tests/prices.cpp"]
  deps = ["prices"]

TABLES
  [project]            name, standard (the C++ standard, 20 unless said), deps (given to every target) and
                       requires (the oldest pluss that can build it, such as "0.0.7")
  [all]                settings added to every target
  [target.name]        one library, program or test
  [programs.name]      one program or test for every file that matches
                       mains = true: only files that define main() are programs; the others are compiled once, as a
                       library every program of the group links
  [dependency.name]    something not built here: a prefix folder with libs, libraries to link, or a pkg-config name
  [generate.name]      a file made before compiling, from a template or by a command
  [profile.name]       a way of building, chosen with --profile name
  [option.name]        a part that can be left out, chosen with --with and --without
  [pack]               a download of ready-made third-party libraries
  [package]            what pluss package puts in a zip (see: pluss help package)

KEYS OF A TARGET
  type                 executable (the default), static, shared, module (a library another program loads by its own
                       name: name.so, name.pyd on Windows, such as a Python extension) or test
  sources, exclude     file patterns: * stays within a folder, ** crosses folders
  deps                 other targets, dependencies, and "pluss" for PlussII
  include, define, flags, link
                       settings for this target; the public- forms also reach whatever depends on it
  args, cwd            what pluss run and pluss test give the program, and where they run it
  needs                the [generate.name] tables to run first
  default              false: built only when named

  [target.name.macos], .linux and .windows add to a target on that system only.
  In values, ${project}, ${build}, ${gen}, ${env:NAME}, ${env:NAME:-fallback}, ${pack} and ${target:name} are filled in.

A PROFILE                            AN OPTION
  [profile.checked]                    [option.colour]
  flags = ["-O1", "-g"]                default = ["macos", "linux"]     # systems where it starts on
  link = []                            [target.app.colour]              # added when on
                                       define = ["COLOUR=1"]
  pluss run --project --profile checked  pluss run --project --without colour

SOURCE FROM ELSEWHERE                A dependency may be source that pluss builds with the project:
  [dependency.shapes]                  another project: its libraries are used, from its own plussmap.toml
  path = "../shapes"                 # deps = ["shapes"] takes them all, ["shapes.core"] one of them
  [dependency.json]                    a commit
  git = "https://example.org/json.git"
  rev = "0123456789abcdef0123456789abcdef01234567"      # the whole commit, so a later build is the same
  [dependency.lz]                      an archive (.tar.* or .zip), with the sources to compile
  url = "https://example.org/lz-1.0.tar.gz"
  sha256 = "<64 characters>"
  sources = ["src/*.c"]              # leave out for headers only, or when it has a plussmap.toml
  public-include = []                # written as for a target: see include below
  include = ["include"]              # paths are inside the downloaded or named folder

FEATURE CHECKS                       An option that is on when the machine has something
  [check.zstd]
  header = "zstd.h"                  # or a list, or code = "..." to compile
  link = ["-lzstd"]                  # also link with it
  [target.app.zstd]                  # added when found ([target.app.no-zstd] when not)
  define = ["HAVE_ZSTD=1"]
  link = ["-lzstd"]
  pluss build --project --without zstd         # an option can always be said by hand

TESTS                                In a test or program target
  timeout = 60                       # seconds; pluss test --timeout 300 limits the others
  expect-fail = true                 # passes by failing
  serial = true                      # run by itself; pluss test --test-jobs 4 limits how many run together
  pluss test parser lexer            # words pick the tests whose names hold them

SANITIZERS
  pluss test --profile asan          # also tsan and ubsan; a [profile.<name>] of yours comes first

A FILE OF YOUR OWN
  pluss run try.cpp --project ../shop    # built against that project's libraries, from anywhere

ANOTHER MACHINE
  [platform.board]
  system = "linux"                   # or "macos": which [x.<system>] tables apply
  compiler = "aarch64-linux-gnu-g++"
  c-compiler = "aarch64-linux-gnu-gcc"
  target = "aarch64-linux-gnu"       # for clang; leave out when the compiler already says it
  sysroot = "/opt/board/sysroot"
  runner = ["qemu-aarch64", "-L", "/usr/aarch64-linux-gnu"]   # for pluss run and pluss test
  pluss build --project --platform board
  A target that depends on "pluss" cannot be built this way: that download is for this machine.

A mistake in the file is reported with its line number before anything is built.
)"},
    {"kernel",
     "  pluss kernel install [options]                     add the PlussII C++ kernel to Jupyter and VS Code\n"
     "  pluss kernel install name                          another kernel beside the others, named (and shown as) name\n"
     "  pluss kernel check [--fix] [notebook ...]          check the kernel and VS Code, and the notebooks named\n"
     "  pluss kernel list                                  the installed kernels: name and path\n"
     "  pluss kernel rename old new                        give a kernel another name\n"
     "  pluss kernel remove name [name ...]                unregister kernels and delete their libraries\n"
     "  pluss kernel clean [--yes]                         remove kernels whose download is gone, after asking\n"
     "  pluss kernel prepare                               make what the kernels need from the download in use\n"
     "  pluss kernel purge [--yes]                         remove every PlussII kernel, after asking\n",
     R"(pluss kernel - run C++ cells with PlussII in Jupyter and VS Code (macOS and Linux)

USAGE
  pluss kernel install [name]            register a kernel                      (pluss help kernel install)
  pluss kernel check                     say what is wrong, and can fix it      (pluss help kernel check)
  pluss kernel list                      the installed kernels                  (pluss help kernel list)
  pluss kernel rename old new            give a kernel another name             (pluss help kernel rename)
  pluss kernel remove name [name ...]    remove the ones named                  (pluss help kernel remove)
  pluss kernel clean                     remove what can no longer start        (pluss help kernel clean)
  pluss kernel prepare                   build for the download in use          (pluss help kernel prepare)
  pluss kernel purge                     remove them all                        (pluss help kernel purge)

FIRST TIME
  1. pluss kernel install
  2. pluss kernel check --fix            sets up VS Code; reload its window afterwards
  3. open a .ipynb notebook and choose the kernel "pluss"

NEEDS
  Python 3 with jupyter_client (PLUSS_PYTHON picks which Python), and clang-repl.
)"},
    {"kernel install", "",
     R"(pluss kernel install - register a PlussII kernel with Jupyter and VS Code

USAGE
  pluss kernel install [name] [--pin] [--clang-repl path] [--sysroot path] [--extra-flags flags] [--yes]

  It registers the kernel with Jupyter, builds the shared library for the download in use into ~/.pluss/libs (the first
  time takes the longest; every kernel that follows the same download shares it), and then runs the same checks as
  pluss kernel check.

  A kernel follows the download pluss setup chose: a newer download needs no new kernel, only to be set up. The first
  start on a new download says so in the kernel's banner. --pin keeps one kernel on this download instead.

OPTIONS
  name                  the kernel's name, shown by Jupyter and VS Code (default: pluss; lower-cased).
                        Different names keep kernels side by side. --name name is the same.
  --pin                 keep this kernel on this download, whatever pluss setup chooses later
  --clang-repl path     the clang-repl to use, when it is not found by itself
  --sysroot path        the SDK to compile against (macOS), when clang-repl cannot read the default one
  --extra-flags flags   extra compiler flags for the kernel
  --yes                 also add the VS Code setting that turns on completions, without asking

EXAMPLES
  pluss kernel install
  pluss kernel install research --yes
)"},
    {"kernel check", "",
     R"(pluss kernel check - say what is wrong with a kernel or the editor, and fix it

USAGE
  pluss kernel check [--name name] [--fix] [notebook.ipynb ...]

  Checks that the kernel is installed, belongs to the download you are running, that clang-repl and the shared
  library work, and that VS Code is set up. Each line is [ok] or [FAIL] with what to run.

OPTIONS
  --name name           which kernel (default: pluss; see pluss kernel list)
  --fix                 make the repairs: add the VS Code extension and setting, and clean the notebooks named
                        (each original is saved beside it). Without --fix nothing is changed.
  notebook.ipynb ...    also look in these for tags an older kernel left, which stop cells running

EXIT CODE
  0 everything is fine; 1 there is something to fix.

EXAMPLES
  pluss kernel check
  pluss kernel check --fix analysis.ipynb
)"},
    {"kernel list", "",
     R"(pluss kernel list - show the installed PlussII kernels

USAGE
  pluss kernel list

  Prints each kernel's name and the download it runs, and marks one that cannot start.
)"},
    {"kernel rename", "",
     R"(pluss kernel rename - give a kernel another name, without building anything again

USAGE
  pluss kernel rename old new

  A notebook that used the old name asks for its kernel when it is opened again: pick the new one.

EXAMPLE
  pluss kernel rename research finance
)"},
    {"kernel remove", "",
     R"(pluss kernel remove - remove kernels by name

USAGE
  pluss kernel remove name [name ...]

  Unregisters each kernel and deletes the shared library built for it. Your download and your notebooks are not
  touched. See pluss kernel list for the names.

EXAMPLE
  pluss kernel remove research reports
)"},
    {"kernel clean", "",
     R"(pluss kernel clean - remove what is left behind

USAGE
  pluss kernel clean [--yes]

  Removes kernels whose download or library is gone, and library folders no kernel uses. It lists them and asks
  first; --yes does it without asking.
)"},
    {"kernel prepare", "",
     R"(pluss kernel prepare - make what the kernels need from the download in use

USAGE
  pluss kernel prepare

  Kernels follow the download pluss setup chose. This makes the shared library and the notebook engine that download
  needs, so no kernel waits for them when it starts, and puts the program kernels start with in ~/.pluss/kernel. It
  does nothing, and says nothing, when no kernel follows. pluss update runs it after installing.
)"},
    {"kernel purge", "",
     R"(pluss kernel purge - remove every PlussII kernel

USAGE
  pluss kernel purge [--yes]

  Removes all of them and their libraries, after asking; --yes does it without asking. Your download and notebooks
  are not touched.
)"},
    {"setup",
     "  pluss setup [--dir folder] [--remove]              make `pluss` a command in every new terminal, or undo that\n",
     R"(pluss setup - type `pluss` in any terminal

USAGE
  <download>/bin/pluss setup [--dir folder] [--no-path]
  pluss setup --remove

  Run it once from the download, by its path. It puts a link to this pluss (on Windows a pluss.cmd) in
  ~/.pluss/bin and adds that folder to your PATH: on macOS and Linux by a marked line in your shell's startup file,
  on Windows in your user PATH. Then open a new terminal. Running setup from a newer download moves the link to it.

OPTIONS
  --dir folder          use folder/bin instead of ~/.pluss/bin
  --no-path             make the link only; you add the folder to PATH yourself
  --remove              take the link and the PATH line away again; the download is not touched

EXIT CODE
  0 done; 1 something could not be written (the message says what to do by hand); 2 the command line is wrong.

EXAMPLES
  ~/Downloads/PlussII/bin/pluss setup
  pluss setup --remove
)"},
    {"doctor",
     "  pluss doctor                                       check that this machine can build\n",
     R"(pluss doctor - check that this machine can build and run PlussII programs

USAGE
  pluss doctor

  Finds the download and the C++ compiler, then builds and runs a small program against it. Each step is [ok] or
  [FAIL] with what to do. Run it after installing, and whenever a build fails for no clear reason.
  For notebooks use pluss kernel check.

  CMake is checked (3.28 or newer) only when programs are set to be built with it; otherwise it is needed just for
  folders with a CMakeLists.txt. The compiler is found by itself; CXX names another.

EXIT CODE
  0 everything needed is in place; 1 something is missing.
)"},
    {"environment", "",
     R"(Environment variables pluss reads

BUILDING
  CXX, CXXFLAGS, LDFLAGS     the C++ compiler and extra flags (on Windows the compiler is clang++)
  PLUSS_CACHE_DIR            where builds, documentation and kept failures are cached
                             (default: ~/Library/Caches/pluss on macOS, ~/.cache/pluss on Linux,
                             %LOCALAPPDATA%\pluss\cache on Windows)
  PLUSS_DEPS                 a folder of third-party libraries to use instead of the project's [pack]
  CMAKE_PREFIX_PATH          where libraries installed elsewhere are, such as a conda environment
  PLUSS_PREFIX               one folder where libraries are installed, used when plussmap.toml has no [project] prefix
  PKG_CONFIG_PATH            folders of .pc files, searched besides each library's own lib/pkgconfig
  PLUSS_USE_CMAKE=1          build programs with CMake
  PLUSS_CMAKE_ARGS           extra arguments for the CMake configure step (also selects CMake)
  CC, CFLAGS                 the C compiler and extra flags, for the C sources of a project (CXX and CXXFLAGS for C++)
  PLUSS_NVCC                 the CUDA compiler for a program that needs one (otherwise CUDA_HOME, CUDA_PATH or
                             CUDA_ROOT/bin/nvcc, then nvcc on PATH, then /usr/local/cuda)
  PLUSS_CUDNN_ROOT           where cuDNN is (otherwise CUDNN_ROOT, CUDNN_PATH, CUDNN_HOME, a folder of CPATH with
                             cudnn.h, then /usr)
  XDG_CACHE_HOME             where the cache is on Linux when PLUSS_CACHE_DIR is not set (then ~/.cache/pluss)
  HOME, USERPROFILE          the user's folder: ~/.pluss, the cache on macOS, and the shell's startup file for setup
  SHELL, ZDOTDIR             which startup file pluss setup adds the PATH line to (macOS and Linux)

ASK
  PLUSS_ASK_PROVIDER         ollama or openai
  PLUSS_ASK_MODEL            the model
  PLUSS_ASK_OLLAMA_URL       a local Ollama address
  OPENAI_API_KEY             your key, for the openai provider

OTHER
  PLUSS_DOCS_DIR             a folder of documentation sources for pluss doc to read
  PLUSS_PREFIX               the PlussII download to read, when pluss is not inside one
  PLUSS_PYTHON               the Python used by pluss kernel
  PLUSS_NO_CHRONICLE=1       keep no record of failures
  PLUSS_NO_UPDATE_CHECK=1    never ask whether a newer release exists (pluss version, pluss doctor)
  PLUSS_RELEASE_CHANNEL      the channel name pluss package records
  PLUSS_ASK_HOME             the folder pluss_ask reads its documentation from (the command-only build)

SET BY PLUSS
  PLUSS_NOTEBOOK=1           set for a program that pluss run --report or a notebook kernel starts: tables and plots
                             are handed back to pluss as HTML and SVG instead of opening windows
)"},
    {"version",
     "  pluss version                                      print the version\n",
     R"(pluss version - print the version and release channel of this download, and say when a newer one is available

USAGE
  pluss version
  pluss --version

WHAT IT PRINTS
  The first line, on standard output, is the version and the channel, for example "0.0.6 steady"; a Transient has no release number and gives its name, for example "transient-mps" (the flavour of the download follows "transient").
  After it, on the error stream, up to two notes:
    - the pluss command in your terminals runs a different download than this one. The note names that download and
      the command that switches to this one: <this download>/bin/pluss setup. Downloading a newer zip does not change
      which one your terminals run; setup does.
    - a newer release can be downloaded. A Steady download compares its version number with the published one; a
      Transient download compares the build it was made from with the published Transient. A download built from
      source is not compared.
  The published list (https://plussii.com/release-manifest.json) is asked for at most once a day and kept in the
  cache folder. Nothing but that request is sent, and nothing is said when there is no network.

ENVIRONMENT
  PLUSS_NO_UPDATE_CHECK=1       print the version line only: no note, and no request
)"},
    {"help",
     "  pluss help [command]                               show all commands or help for one command\n",
     R"(pluss help - the list of commands, or everything about one

USAGE
  pluss help                         every command, in brief
  pluss help <command>               one command in full
  pluss help kernel <subcommand>     one kernel command in full
  pluss <command> --help             the same as pluss help <command>

ALSO
  pluss help plussmap.toml              the project file
  pluss help environment             the environment variables
)"},
};

inline const Topic* find(std::string_view name) {
  for (const auto& topic : kTopics) {
    if (topic.name == name) return &topic;
  }
  return nullptr;
}

// Says whether the arguments after a command ask for its page: --help or -h first, or right after a kernel subcommand.
inline bool asked(const std::string& command, const std::vector<std::string>& args, std::string& topic) {
  const auto is_flag = [](const std::string& arg) { return arg == "--help" || arg == "-h"; };
  if (!args.empty() && is_flag(args[0])) {
    topic = command;
    return true;
  }
  if (command == "kernel" && args.size() > 1 && is_flag(args[1])) {
    topic = command + " " + args[0];
    return true;
  }
  return false;
}

}  // namespace pluss_cli::help
