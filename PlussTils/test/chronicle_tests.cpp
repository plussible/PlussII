// `pluss chronicle`: each kind of failure is read for what it is, and the page that comes out says where to begin.
#include "../tools/pluss_cli/chronicle.h"

#include <cstdlib>
#include <iostream>
#include <string>

namespace {

int failures = 0;

void require(bool condition, const std::string& message) {
  if (!condition) {
    std::cerr << "chronicle test failed: " << message << '\n';
    ++failures;
  }
}

namespace failure = pluss_cli::failure;

failure::Record record_of(const std::string& output, int code = 1, const std::string& stage = "") {
  failure::Record record;
  record.output = output;
  record.code = code;
  record.stage = stage;
  record.captured = true;
  record.command = "pluss run demo.cpp";
  record.source = "/work/demo.cpp";
  record.when = "2026-12-10T00:00:00Z";
  return record;
}

bool has_step(const failure::Finding& finding, const std::string& part) {
  for (const auto& step : finding.steps) {
    if (step.find(part) != std::string::npos) return true;
  }
  return false;
}

void compile_error_in_the_program() {
  const auto finding = failure::analyse(record_of(
      "/work/demo.cpp:7:9: error: no member named 'sumn' in 'pluss::Series'\n"
      "/work/demo.cpp:7:9: note: did you mean 'sum'?\n"
      "1 error generated.\n", 1, "build"));
  require(finding.kind == failure::Kind::Compile, "a compiler error is a compile error");
  require(finding.owner == failure::Owner::YourCode, "an error in the program's own file is the program's");
  require(finding.where == "/work/demo.cpp:7", "the first error's file and line are what to open");
  require(has_step(finding, "did you mean 'sum'"), "the compiler's own suggestion is passed on");
  require(has_step(finding, "API reference"), "a PlussII name that does not match points to the reference");
}

void compile_error_inside_the_library() {
  const auto finding = failure::analyse(record_of(
      "/opt/pluss/include/pluss/series.h:120:5: error: unknown type name 'Widget'\n", 1, "build"));
  require(finding.kind == failure::Kind::Compile, "an error in a header is still a compile error");
  require(finding.owner == failure::Owner::Library, "errors only inside PlussII's headers are the library's");
}

void plain_cpp_error_does_not_blame_pluss() {
  const auto finding = failure::analyse(record_of("bad.cpp:4:5: error: use of undeclared identifier 'x'\n", 1, "build"));
  require(!has_step(finding, "API reference"), "an error that never mentions PlussII is not sent to PlussII's reference");
  require(has_step(finding, "plain C++"), "it says the error is plain C++");
}

void msvc_error_without_a_column() {
  const auto diagnostics = failure::read_diagnostics("C:\\work\\forecast.cpp(14): error C2039: 'averge': is not a member of 'pluss::Series'\n");
  require(diagnostics.size() == 1 && diagnostics[0].line == 14 && diagnostics[0].column == 0, "MSVC's (line) form is read");
  const auto finding = failure::analyse(record_of("C:\\work\\forecast.cpp(14): error C2039: 'averge': is not a member of 'pluss::Series'\n", 2, "build"));
  require(finding.kind == failure::Kind::Compile, "an MSVC error is a compile error");
  require(!finding.evidence.empty() && finding.evidence.front().find(":14: error:") != std::string::npos &&
              finding.evidence.front().find(":0:") == std::string::npos,
          "a missing column is left out, not shown as 0");
}

void link_error() {
  const auto finding = failure::analyse(record_of(
      "Undefined symbols for architecture arm64:\n"
      "  \"pluss::table::DataFrame::load_parquet(std::string const&)\", referenced from:\n"
      "      _main in demo.o\n"
      "ld: symbol(s) not found for architecture arm64\n", 1, "build"));
  require(finding.kind == failure::Kind::Link, "missing symbols are a link error");
  require(finding.headline.find("load_parquet") != std::string::npos, "the missing symbol is named");
}

void configure_error() {
  const auto finding = failure::analyse(record_of("CMake Error: could not find a C++ compiler\n", 1, "configure"));
  require(finding.kind == failure::Kind::Configure, "a CMake failure is a setup failure");
  require(finding.owner == failure::Owner::Setup, "setup failures are the machine's");
  require(has_step(finding, "pluss doctor"), "it points to pluss doctor");

  // CMake's own sentences begin with a capital letter: "Could not find a package configuration file".
  const auto cmake = failure::analyse(record_of("CMake Error at CMakeLists.txt:3 (find_package):\n  Could not find a package configuration file provided by \"Arrow\"\n", 1, "configure"));
  bool found_sentence = false;
  for (const auto& line : cmake.evidence) found_sentence = found_sentence || line.find("Could not find a package") != std::string::npos;
  require(found_sentence, "the line that says what is missing is kept as evidence");
}

void runtime_error_with_traceback() {
  const std::string text =
      "Traceback (most recent call last):\n"
      "  File \"/work/demo.cpp\", line 12, in main\n"
      "    auto z = a.matmul(b);\n"
      "  File \"/src/PlussQit/src/CodeM/core/OpsInternal.cpp\", line 800, in pluss::Series::matmul\n"
      "    PLUSS_CHECK(false, \"matmul: inner dimensions differ\");\n"
      "pluss::Error: matmul: inner dimensions differ (3 vs 4)\n";
  const auto finding = failure::analyse(record_of(text, 134, "run"));
  require(finding.kind == failure::Kind::Runtime, "a traceback ending in pluss::Error is a run-time error");
  require(finding.where == "/work/demo.cpp:12", "the program's own frame is what to open first");
  require(finding.frames.size() == 2 && !finding.frames[0].library && finding.frames[1].library,
          "frames are split into the program's and the library's");
  require(finding.area == "the Series engine (PlussQit)", "the raising frame names the library area");
  require(finding.owner == failure::Owner::YourCode, "an error raised from the program's call is the program's to look at first");
  require(has_step(finding, "OpsInternal.cpp:800"), "the raise site is given as where to start if it is a library bug");
}

void runtime_error_without_a_program_frame() {
  const std::string text =
      "Traceback (most recent call last):\n"
      "  File \"/src/PlussAI/NodeK/nn.h\", line 9, in pluss::nn::Linear::forward\n"
      "pluss::Error: bad shape\n";
  const auto finding = failure::analyse(record_of(text, 134, "run"));
  require(finding.owner == failure::Owner::Library, "no frame of the program's own: the library's");
}

void optimised_build_folds_the_program_away() {
  // Real output of a program built with -O2: the program's own frame is gone and the library file is labelled main.
  const std::string text =
      "libc++abi: terminating due to uncaught exception of type pluss::exception::Error: Traceback (most recent call last):\n"
      "  File \"PlussQit/src/CodeM/native/cpu/Matmul.cpp\", line 93, in main\n"
      "pluss::Error: matmul: shape mismatch\n";
  const auto finding = failure::analyse(record_of(text, 134, "run"));
  require(finding.kind == failure::Kind::Runtime, "the traceback on the terminate line is read");
  require(finding.owner == failure::Owner::Unclear, "a folded frame does not blame the library");
  require(has_step(finding, "pluss run --debug"), "it asks for a build that keeps the lines");

  // A run that was already a --debug run is not told to do the same again.
  auto again = record_of(text, 134, "run");
  again.command = "pluss run --debug demo.cpp";
  const auto second = failure::analyse(again);
  require(!has_step(second, "Run again with `pluss run --debug`"), "a --debug run is not asked to run with --debug");
  require(has_step(second, "debugger"), "it points to a debugger instead");
}

void real_traceback_at_O0() {
  // Real output of a program built with -O0: the traceback starts on the terminate line.
  const std::string text =
      "libc++abi: terminating due to uncaught exception of type pluss::exception::Error: Traceback (most recent call last):\n"
      "  File \"/work/train.cpp\", line 13, in main\n"
      "    pluss::Series y = forward(x, w);\n"
      "                      ^^^^^^^^^^^^^\n"
      "  File \"PlussQit/src/CodeM/native/cpu/Matmul.cpp\", line 93, in forward(pluss::codem::Series const&, pluss::codem::Series const&)\n"
      "pluss::Error: matmul: shape mismatch\n";
  const auto finding = failure::analyse(record_of(text, 134, "run"));
  require(finding.where == "/work/train.cpp:13", "the program's line is what to open");
  require(finding.owner == failure::Owner::YourCode, "an error raised from the program's call is looked at in the program first");
  require(finding.frames.size() == 2, "both frames are read");
}

void uncaught_standard_exception() {
  const auto finding = failure::analyse(record_of(
      "libc++abi: terminating due to uncaught exception of type std::out_of_range: vector\n", 134, "run"));
  require(finding.kind == failure::Kind::Runtime, "an uncaught exception is a run-time error");
  require(finding.headline.find("std::out_of_range") != std::string::npos, "the exception type is named");
}

void crash_codes() {
  auto finding = failure::analyse(record_of("", 139, "run"));
  require(finding.kind == failure::Kind::Crash, "139 is a segmentation fault");
  require(finding.headline.find("SIGSEGV") != std::string::npos, "the signal is named");
  finding = failure::analyse(record_of("", 133, "run"));
  require(finding.headline.find("SIGTRAP") != std::string::npos, "133 is a trap and is named");
  finding = failure::analyse(record_of("", 137, "run"));
  require(has_step(finding, "memory"), "137 is likely out of memory");
}

void test_failures() {
  const auto finding = failure::analyse(record_of(
      "test cases: 12 | 11 passed | 1 failed\nFAILED:\n  REQUIRE( x == 3 )\n", 1, "test"));
  require(finding.kind == failure::Kind::Tests, "a failing test run is a test failure");
}

void an_exit_code_alone() {
  const auto finding = failure::analyse(record_of("", 3, "run"));
  require(finding.kind == failure::Kind::Exit || finding.kind == failure::Kind::Unknown, "an exit code with no output is not guessed at");
  require(finding.owner == failure::Owner::Unclear, "and nobody is blamed");
}

void the_page_hides_the_machine() {
  const auto record = record_of("/Users/example/work/demo.cpp:3:1: error: expected ';'\n", 1, "build");
  const auto page = failure::render(record, failure::analyse(record), false);
  require(page.find("/Users/example") == std::string::npos, "the home folder is replaced");
  require(page.find("~/work/demo.cpp") != std::string::npos, "the path keeps its shape under ~");
  require(page.find("Where to begin") != std::string::npos, "the page says where to begin");
  require(page.find("not included") != std::string::npos, "the page says the program's text is left out");
  require(page.find("Exit code: 1") != std::string::npos, "a recorded run shows its exit code");
  auto piped = record;
  piped.command = "(text piped to pluss chronicle)";
  require(failure::render(piped, failure::analyse(piped), false).find("not known") != std::string::npos,
          "piped text does not invent an exit code");

  // A command typed with a path under the home folder is shown without it.
  require(failure::redact("pluss run /Users/example/work/demo.cpp").find("example") == std::string::npos, "a command's path is redacted");

  // A Windows user name may hold a space.
  const std::string spaced = failure::redact("C:\\Users\\Ada Lovelace\\work\\forecast.cpp(14): error C2039");
  require(spaced.find("Lovelace") == std::string::npos && spaced.find("~\\work") != std::string::npos, "the whole user folder name is replaced");

  // A home path joined to another folder keeps the slash that separated them.
  const std::string joined = failure::redact("CMakeFiles/p_1.dir/Users/example/work/demo.cpp.o and (/home/user/x) and /Users/example\n");
  require(joined.find("p_1.dir/~/work/demo.cpp.o") != std::string::npos, "a joined path keeps its separator");
  require(joined.find("(~/x)") != std::string::npos, "a path after a bracket starts with ~");
  require(joined.find("example") == std::string::npos && joined.find("user") == std::string::npos, "no user name is left");
}

void records_round_trip() {
  const auto folder = std::filesystem::temp_directory_path() / "pluss_failure_report_test";
  std::filesystem::remove_all(folder);
  auto record = record_of("line one\nline two\n", 7, "run");
  record.advice = "first\nsecond";
  failure::save(folder, record);
  const auto loaded = failure::load_recent(folder);
  require(loaded.size() == 1, "one record was saved");
  require(!loaded.empty() && loaded[0].output == record.output && loaded[0].code == 7 && loaded[0].advice == record.advice &&
              loaded[0].command == record.command,
          "a record reads back as it was written");
  for (int i = 0; i < 40; ++i) {
    record.when = "2026-12-10T00:00:" + std::string(i < 10 ? "0" : "") + std::to_string(i % 60) + "Z";
    failure::save(folder, record);
  }
  require(failure::load_recent(folder).size() == failure::kKeepRecords, "only the newest records are kept");
  require(failure::clear(folder) == failure::kKeepRecords, "clear deletes what is kept");
  std::filesystem::remove_all(folder);
}

}  // namespace

int main() {
  compile_error_in_the_program();
  compile_error_inside_the_library();
  plain_cpp_error_does_not_blame_pluss();
  msvc_error_without_a_column();
  link_error();
  configure_error();
  runtime_error_with_traceback();
  runtime_error_without_a_program_frame();
  optimised_build_folds_the_program_away();
  real_traceback_at_O0();
  uncaught_standard_exception();
  crash_codes();
  test_failures();
  an_exit_code_alone();
  the_page_hides_the_machine();
  records_round_trip();
  if (failures != 0) {
    std::cerr << failures << " check(s) failed\n";
    return 1;
  }
  std::cout << "chronicle tests passed\n";
  return 0;
}
