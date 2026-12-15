// `pluss chronicle`: what went wrong, where, and where to begin.
//
// When `pluss run`, `pluss check`, `pluss build` or `pluss test` fails, the command keeps a small record of the failure
// in the cache folder: the command, the stage it stopped at, the exit code and whatever the tools printed. `pluss chronicle`
// reads the newest record (or text piped to it) and writes one Markdown page that says
//
//   - what happened, in one line,
//   - where: the file and line, and for a run-time error the frames split into the program's own and the library's,
//   - where to begin: numbered steps, and whose problem it most likely is (the program, the library, the setup),
//   - how to reproduce it, and the output.
//
// Nothing is sent anywhere. The page replaces the home folder and the user name with "~", and leaves the program's text
// out unless it is asked for. The analysis works on plain text, so a failure from any program (or from CMake) can be
// piped in: `./program 2>&1 | pluss chronicle -`.

#pragma once

#include <algorithm>
#include <cctype>
#include <chrono>
#include <cstdlib>
#include <ctime>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <iterator>
#include <optional>
#include <regex>
#include <sstream>
#include <string>
#include <string_view>
#include <vector>

namespace pluss_cli::failure {

namespace fs = std::filesystem;

// ---- what the compiler and linker said -----------------------------------------------------------------------------

struct Diagnostic {
  std::string file, severity, message;
  int line = 0, column = 0;
};

// The compiler's and linker's complaints, from what the build printed: "file:line:col: error: message" (clang, GCC),
// "file(line,col): error ...: message" (MSVC) and the linker's missing symbols.
inline std::vector<Diagnostic> read_diagnostics(const std::string& output) {
  static const std::regex unix_style(R"(^(.+?):(\d+):(\d+): (fatal error|error|warning|note): (.*)$)");
  static const std::regex msvc_style(R"(^(.+?)\((\d+)(?:,(\d+))?\): (fatal error|error|warning|note) [A-Z]*\d*: (.*)$)");
  static const std::regex linker(R"((undefined reference to .*|Undefined symbols for architecture .*|unresolved external symbol .*|ld: .*|lld-link: error: .*))");
  // Apple's linker names each missing symbol on a line of its own, under a heading that names none.
  static const std::regex apple_symbol(R"re(^\s+"(.+)", referenced from:$)re");
  static const std::regex apple_summary(R"(Undefined symbols for architecture|ld: symbol\(s\) not found)");
  const bool apple_named = output.find("\", referenced from:") != std::string::npos;
  std::vector<Diagnostic> found;
  std::istringstream lines(output);
  std::string line;
  while (std::getline(lines, line)) {
    if (!line.empty() && line.back() == '\r') line.pop_back();
    std::smatch m;
    if (apple_named) {
      if (std::regex_match(line, m, apple_symbol)) {
        found.push_back({.file = "", .severity = "error", .message = "undefined symbol: " + m[1].str()});
        continue;
      }
      if (std::regex_search(line, apple_summary)) continue;
    }
    if (std::regex_match(line, m, unix_style) || std::regex_match(line, m, msvc_style)) {
      Diagnostic d;
      d.file = m[1];
      d.line = std::stoi(m[2]);
      d.column = m[3].matched ? std::stoi(m[3]) : 0;
      d.severity = m[4] == "fatal error" ? "error" : std::string(m[4]);
      d.message = m[5];
      found.push_back(std::move(d));
    } else if (std::regex_search(line, m, linker)) {
      found.push_back({.file = "", .severity = "error", .message = m[1]});
    }
  }
  return found;
}

// ---- the record a failed command leaves ----------------------------------------------------------------------------

struct Record {
  std::string when;      // UTC, ISO 8601
  std::string command;   // what was typed, for example "pluss run hello.cpp"
  std::string version;   // "0.0.7 transient"
  std::string platform;  // "macOS arm64"
  std::string stage;     // "configure", "build", "run", "test" or "" when it is not known
  std::string source;    // the program's main file, when there is one
  std::string advice;    // what pluss already said about it in words, if anything
  std::string output;    // what the tools or the program printed, when it was captured
  int code = 0;
  bool captured = false;
};

inline std::string now_utc() {
  const std::time_t t = std::time(nullptr);
  std::tm parts{};
#if defined(_WIN32)
  gmtime_s(&parts, &t);
#else
  gmtime_r(&t, &parts);
#endif
  std::ostringstream out;
  out << std::put_time(&parts, "%Y-%m-%dT%H:%M:%SZ");
  return out.str();
}

inline std::string platform_name() {
#if defined(__APPLE__)
  std::string os = "macOS";
#elif defined(_WIN32)
  std::string os = "Windows";
#elif defined(__linux__)
  std::string os = "Linux";
#else
  std::string os = "unknown OS";
#endif
#if defined(__aarch64__) || defined(_M_ARM64)
  return os + " arm64";
#elif defined(__x86_64__) || defined(_M_X64)
  return os + " x86_64";
#else
  return os;
#endif
}

namespace detail {

inline std::string one_line(std::string text) {
  std::string out;
  for (const char c : text) {
    if (c == '\n') out += "\\n";
    else if (c == '\r') continue;
    else out += c;
  }
  return out;
}

inline std::string many_lines(const std::string& text) {
  std::string out;
  for (std::size_t i = 0; i < text.size(); ++i) {
    if (text[i] == '\\' && i + 1 < text.size() && text[i + 1] == 'n') {
      out += '\n';
      ++i;
    } else {
      out += text[i];
    }
  }
  return out;
}

inline std::vector<fs::path> files_newest_first(const fs::path& folder) {
  std::vector<fs::path> files;
  std::error_code ec;
  if (!fs::is_directory(folder, ec)) return files;
  for (const auto& entry : fs::directory_iterator(folder, ec)) {
    if (entry.is_regular_file() && entry.path().extension() == ".txt") files.push_back(entry.path());
  }
  std::sort(files.begin(), files.end(), [](const fs::path& a, const fs::path& b) { return a.filename() > b.filename(); });
  return files;
}

}  // namespace detail

// Keeps the newest few records; older ones are deleted so the folder cannot grow without bound.
inline constexpr std::size_t kKeepRecords = 25;

inline void save(const fs::path& folder, const Record& record) {
  std::error_code ec;
  fs::create_directories(folder, ec);
  std::string stamp = record.when;
  stamp.erase(std::remove_if(stamp.begin(), stamp.end(), [](char c) { return c == '-' || c == ':'; }), stamp.end());
  fs::path file = folder / (stamp + ".txt");
  for (int n = 1; fs::exists(file, ec) && n < 1000; ++n) file = folder / (stamp + "-" + std::to_string(n) + ".txt");
  std::ofstream out(file, std::ios::binary);
  out << "pluss-failure-record 1\n"
      << "when: " << record.when << "\n"
      << "command: " << detail::one_line(record.command) << "\n"
      << "version: " << detail::one_line(record.version) << "\n"
      << "platform: " << detail::one_line(record.platform) << "\n"
      << "stage: " << detail::one_line(record.stage) << "\n"
      << "source: " << detail::one_line(record.source) << "\n"
      << "advice: " << detail::one_line(record.advice) << "\n"
      << "code: " << record.code << "\n"
      << "captured: " << (record.captured ? "yes" : "no") << "\n"
      << "--- output ---\n"
      << record.output;
  out.close();
  const auto files = detail::files_newest_first(folder);
  for (std::size_t i = kKeepRecords; i < files.size(); ++i) fs::remove(files[i], ec);
}

inline std::optional<Record> read_record(const fs::path& file) {
  std::ifstream in(file, std::ios::binary);
  std::string line;
  if (!std::getline(in, line) || line != "pluss-failure-record 1") return std::nullopt;
  Record record;
  while (std::getline(in, line)) {
    if (line == "--- output ---") {
      record.output.assign(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
      break;
    }
    const auto colon = line.find(": ");
    if (colon == std::string::npos) continue;
    const std::string key = line.substr(0, colon), value = line.substr(colon + 2);
    if (key == "when") record.when = value;
    else if (key == "command") record.command = detail::many_lines(value);
    else if (key == "version") record.version = value;
    else if (key == "platform") record.platform = value;
    else if (key == "stage") record.stage = value;
    else if (key == "source") record.source = value;
    else if (key == "advice") record.advice = detail::many_lines(value);
    else if (key == "code") record.code = std::atoi(value.c_str());
    else if (key == "captured") record.captured = value == "yes";
  }
  return record;
}

inline std::vector<Record> load_recent(const fs::path& folder) {
  std::vector<Record> records;
  for (const auto& file : detail::files_newest_first(folder)) {
    if (auto record = read_record(file)) records.push_back(std::move(*record));
  }
  return records;
}

inline std::size_t clear(const fs::path& folder) {
  std::size_t removed = 0;
  std::error_code ec;
  for (const auto& file : detail::files_newest_first(folder)) removed += fs::remove(file, ec) ? 1 : 0;
  return removed;
}

// ---- reading a failure --------------------------------------------------------------------------------------------

enum class Kind { Compile, Link, Configure, Runtime, Crash, Tests, Exit, Unknown };
enum class Owner { YourCode, Library, Setup, Unclear };

struct Frame {
  std::string file, function, source;
  int line = 0;
  bool library = false;  // inside PlussII, not the program
};

struct Finding {
  Kind kind = Kind::Unknown;
  Owner owner = Owner::Unclear;
  std::string headline;                 // the whole failure in one line
  std::string where;                    // "file:line" to open first, or empty
  std::string area;                     // which part of PlussII, when a library frame says so
  std::vector<std::string> evidence;    // the lines that matter, verbatim
  std::vector<Frame> frames;            // a run-time error's frames, oldest first
  std::vector<std::string> steps;       // where to begin
};

namespace detail {

inline bool contains(std::string_view text, std::string_view part) { return text.find(part) != std::string_view::npos; }

inline std::vector<std::string> split_lines(const std::string& text) {
  std::vector<std::string> lines;
  std::istringstream in(text);
  std::string line;
  while (std::getline(in, line)) {
    if (!line.empty() && line.back() == '\r') line.pop_back();
    lines.push_back(line);
  }
  return lines;
}

inline std::string slashes(std::string path) {
  std::replace(path.begin(), path.end(), '\\', '/');
  return path;
}

// Where in PlussII a file belongs, or empty when it is not PlussII's. The folder names are the libraries' own.
inline std::string library_area(const std::string& file) {
  const std::string path = slashes(file);
  struct Area {
    std::string_view folder, name;
  };
  static const Area areas[] = {
      {"PlussQit/", "the Series engine (PlussQit)"}, {"CodeM", "the Series engine (PlussQit)"},
      {"CodeN", "the text engine (PlussQit)"},       {"PlussMa/", "the numerical modules (PlussMa)"},
      {"PlussAI/", "machine learning (PlussAI)"},    {"PlussMic/", "tables and data (PlussMic)"},
      {"PlussPl/", "plotting (PlussPl)"},            {"PlussTils/", "the tools and kit (PlussTils)"},
      {"include/pluss/", "PlussII's headers"},
  };
  for (const auto& area : areas) {
    if (contains(path, area.folder)) return std::string(area.name);
  }
  return {};
}

inline bool same_file(const std::string& a, const std::string& b) {
  if (a.empty() || b.empty()) return false;
  const std::string x = slashes(a), y = slashes(b);
  if (x == y) return true;
  const auto tail = [](const std::string& p) { return p.substr(p.find_last_of('/') == std::string::npos ? 0 : p.find_last_of('/') + 1); };
  return tail(x) == tail(y);
}

inline std::string signal_meaning(int code) {
  switch (code) {
    case 132: return "an illegal instruction (SIGILL)";
    case 133: return "a trap (SIGTRAP): a deliberate trap or a bad memory write that the compiler turned into one";
    case 134: return "an abort (SIGABRT): the program called abort(), or an exception was not caught";
    case 135:
    case 138: return "a bus error (SIGBUS): a bad memory access";
    case 136: return "an arithmetic error (SIGFPE)";
    case 137: return "being killed (SIGKILL), most often by the system because the program ran out of memory";
    case 139: return "a segmentation fault (SIGSEGV): the program used memory it does not own";
    case 143: return "being stopped (SIGTERM)";
    case -1073741819: return "an access violation: the program used memory it does not own";
    case -1073740791: return "a fast-fail abort (the program or the runtime stopped itself)";
    case -1073741571: return "a stack overflow: usually unbounded recursion";
    default: return {};
  }
}

inline bool is_crash_code(int code) {
  return !signal_meaning(code).empty() || (code > 128 && code < 160) || code < -1000000000;
}

inline std::string trim(std::string text) {
  const auto begin = text.find_first_not_of(" \t\r\n");
  if (begin == std::string::npos) return {};
  const auto end = text.find_last_not_of(" \t\r\n");
  return text.substr(begin, end - begin + 1);
}

// The last "Traceback (most recent call last):" block and the error that ends it, as pluss::Error prints them.
inline bool read_traceback(const std::vector<std::string>& lines, const std::string& source, Finding& finding, std::string& message) {
  static const std::regex frame_line(R"re(^\s*File "(.*)", line (\d+), in (.*)$)re");
  static const std::regex file_only(R"re(^\s*File "(.*)", in (.*)$)re");
  std::size_t start = lines.size();
  for (std::size_t i = 0; i < lines.size(); ++i) {
    if (contains(lines[i], "Traceback (most recent call last):")) start = i;
  }
  if (start == lines.size()) return false;
  bool ended = false;
  for (std::size_t i = start + 1; i < lines.size(); ++i) {
    std::smatch m;
    if (lines[i].rfind("pluss::Error: ", 0) == 0) {
      message = lines[i].substr(14);
      for (std::size_t j = i + 1; j < lines.size() && !lines[j].empty(); ++j) message += "\n" + lines[j];
      ended = true;
      break;
    }
    if (std::regex_match(lines[i], m, frame_line)) {
      Frame frame;
      frame.file = m[1];
      frame.line = std::stoi(m[2]);
      frame.function = m[3];
      if (i + 1 < lines.size() && !std::regex_match(lines[i + 1], m, frame_line) && lines[i + 1].rfind("    ", 0) == 0 &&
          lines[i + 1].find_first_not_of(" ^") != std::string::npos && !contains(lines[i + 1], "File \"")) {
        frame.source = trim(lines[i + 1]);
      }
      frame.library = !library_area(frame.file).empty() && !same_file(frame.file, source);
      finding.frames.push_back(std::move(frame));
    } else if (std::regex_match(lines[i], m, file_only)) {
      Frame frame;
      frame.file = m[1];
      frame.function = m[2];
      frame.library = !library_area(frame.file).empty();
      finding.frames.push_back(std::move(frame));
    }
  }
  return ended || !finding.frames.empty();
}

}  // namespace detail

inline std::string describe_code(int code) {
  const std::string meaning = detail::signal_meaning(code);
  return meaning.empty() ? std::to_string(code) : std::to_string(code) + ", " + meaning;
}

// Reads one failure: what kind it is, where to look, and where to begin. It works from the text alone, so the same
// reading serves a saved record and text piped in.
inline Finding analyse(const Record& record) {
  Finding finding;
  const std::string& output = record.output;
  const auto lines = detail::split_lines(output);
  const std::string source_name = record.source.empty() ? std::string() : fs::path(record.source).filename().string();

  // 1. An error the program raised: a traceback ending in pluss::Error, or any other exception that was not caught.
  std::string message;
  const bool traced = detail::read_traceback(lines, record.source, finding, message);
  static const std::regex uncaught(R"(terminating due to uncaught exception of type (.+?): (.*)$)");
  static const std::regex uncaught_gnu(R"(terminate called after throwing an instance of '(.+)')");
  std::string other_type, other_what;
  for (std::size_t i = 0; i < lines.size(); ++i) {
    std::smatch m;
    if (std::regex_search(lines[i], m, uncaught)) {
      other_type = m[1];
      other_what = m[2];
    } else if (std::regex_search(lines[i], m, uncaught_gnu)) {
      other_type = m[1];
      for (std::size_t j = i + 1; j < lines.size() && j < i + 3; ++j) {
        if (detail::contains(lines[j], "what():")) other_what = detail::trim(lines[j].substr(lines[j].find("what():") + 7));
      }
    }
  }
  if (traced && !message.empty()) {
    finding.kind = Kind::Runtime;
    const auto& frames = finding.frames;
    const Frame* raised = frames.empty() ? nullptr : &frames.back();
    const Frame* call = nullptr;  // the newest frame that is the program's own
    for (auto it = frames.rbegin(); it != frames.rend(); ++it) {
      if (!it->library && it->line > 0) {
        call = &*it;
        break;
      }
    }
    const auto first_line = message.substr(0, message.find('\n'));
    finding.headline = "The program stopped with an error from PlussII: " + first_line;
    if (call != nullptr) finding.where = call->file + ":" + std::to_string(call->line);
    else if (raised != nullptr && raised->line > 0) finding.where = raised->file + ":" + std::to_string(raised->line);
    if (raised != nullptr) finding.area = detail::library_area(raised->file);
    finding.evidence.push_back("pluss::Error: " + message);
    // The library's own advice ("Did you mean ...", "Give it a value ...") sits in the message: say it first.
    const bool library_advice = detail::contains(message, "Did you mean") || detail::contains(message, "It has no value") ||
                                detail::contains(message, "counts from 0") || detail::contains(message, "Pass a function");
    if (call != nullptr) {
      finding.owner = Owner::YourCode;
      finding.steps.push_back("Open " + finding.where + (call->function.empty() ? std::string() : " (in " + call->function + ")") +
                              (call->source.empty() ? std::string() : ": `" + call->source + "`") +
                              ". It is the last line of your program before the library raised the error.");
    } else {
      // An optimised build folds the program's calls into the library's frames, so the traceback carries a library file
      // labelled "main". That says nothing about whose fault it is: ask for a build that keeps the lines.
      const bool folded = raised != nullptr && (raised->function == "main" || raised->function.empty());
      finding.owner = folded ? Owner::Unclear : Owner::Library;
      const bool already_debug = detail::contains(record.command, "--debug");
      finding.steps.push_back(folded ? (already_debug
                                            ? "None of the frames is your program's own: the library is built optimised, so the "
                                              "line that called it is folded into the library's. Find the call by the message below "
                                              "and by stepping through the program in a debugger (`lldb` or `gdb`)."
                                            : "None of the frames is your program's own: an optimised build folded your calls into the "
                                              "library's. Run again with `pluss run --debug` (or compile with -O0 -g) to get your line.")
                                     : "None of the frames is your program's own. If the program is a few lines, the error came "
                                       "from inside PlussII.");
    }
    if (library_advice) {
      finding.steps.push_back("PlussII's message already says what to change: " + first_line + " Apply that first.");
    } else {
      finding.steps.push_back("Read the message as what PlussII was asked to do and what it found: \"" + first_line +
                              "\". Check the values reaching that call (shapes, names, an empty or moved-from variable).");
    }
    if (raised != nullptr && !raised->file.empty() && raised->line > 0) {
      finding.steps.push_back("If your call matches the documentation and the values are right, this is a library bug. It was "
                              "raised at " + raised->file + ":" + std::to_string(raised->line) +
                              (raised->function.empty() || (call == nullptr && raised->function == "main") ? std::string()
                                                                                                           : " in " + raised->function) +
                              (finding.area.empty() ? std::string() : ", in " + finding.area) + ". Start there.");
    }
    bool missing_lines = false;
    for (const auto& line : lines) missing_lines = missing_lines || detail::contains(line, "built without debug information");
    if (missing_lines) finding.steps.push_back("Some frames have no line numbers. Run again with `pluss run --debug` to get them.");
    return finding;
  }
  if (!other_type.empty()) {
    finding.kind = Kind::Runtime;
    finding.owner = Owner::Unclear;
    finding.headline = "The program stopped with an uncaught " + other_type + (other_what.empty() ? "" : ": " + other_what);
    finding.evidence.push_back(other_type + (other_what.empty() ? "" : ": " + other_what));
    const bool ours = detail::contains(other_type, "pluss::");
    finding.steps.push_back(std::string(ours ? "This PlussII error carries no traceback (an older PlussII, or the trace is switched off "
                                               "with PLUSS_ERROR_TRACE=off)."
                                             : "The exception is not a pluss::Error, so it carries no traceback.") +
                            " Run the program under a debugger and stop where it is thrown (`lldb` or `gdb`: catch throw), or wrap "
                            "the failing call in try/catch and print `e.what()` to find which call raised it.");
    finding.steps.push_back("Find the call in your program that leads to it. Report it as a library bug only if the call matches "
                            "the documentation.");
    return finding;
  }

  // 2. The compiler or the linker.
  const auto diagnostics = read_diagnostics(output);
  const bool configure_failed = record.stage == "configure" || detail::contains(output, "CMake Error");
  std::vector<const Diagnostic*> errors;
  for (const auto& d : diagnostics) {
    if (d.severity == "error") errors.push_back(&d);
  }
  const auto is_link = [](const Diagnostic& d) { return d.file.empty(); };
  if (configure_failed && errors.empty()) {
    finding.kind = Kind::Configure;
    finding.owner = Owner::Setup;
    finding.headline = "The build could not be set up (before any of your code was compiled).";
    for (const auto& line : lines) {
      std::string lower = line;
      std::transform(lower.begin(), lower.end(), lower.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
      if (detail::contains(lower, "cmake error") || detail::contains(lower, "not found") || detail::contains(lower, "could not") ||
          detail::contains(lower, "cannot find") || detail::contains(lower, "no such file")) {
        finding.evidence.push_back(line);
        if (finding.evidence.size() >= 6) break;
      }
    }
    finding.steps.push_back("Run `pluss doctor`. It builds and runs a small program and says which part of the setup is missing.");
    finding.steps.push_back("If it reports a missing compiler or CMake, install it and run your command again.");
    finding.steps.push_back("If `pluss doctor` passes and this still fails, the problem is in this project's CMake or plussmap.toml: "
                            "attach this report.");
    return finding;
  }
  if (!errors.empty()) {
    const bool link = std::all_of(errors.begin(), errors.end(), [&](const Diagnostic* d) { return is_link(*d); });
    const Diagnostic& first = *errors.front();
    if (link) {
      finding.kind = Kind::Link;
      finding.owner = Owner::Unclear;
      finding.headline = "The program compiled but could not be linked: " + first.message;
      for (std::size_t i = 0; i < errors.size() && i < 5; ++i) finding.evidence.push_back(errors[i]->message);
      if (!record.advice.empty()) finding.steps.push_back(record.advice);
      finding.steps.push_back("A missing `pluss::` symbol means the program uses a part of PlussII that is not in the libraries it "
                              "was linked with. Check that the download matches the headers (`pluss version`, `pluss doctor`).");
      finding.steps.push_back("A missing symbol that is your own function means a .cpp file defining it was not built: name it, or "
                              "put its declaration in a header that the program includes.");
      return finding;
    }
    finding.kind = Kind::Compile;
    const bool in_library = !detail::library_area(first.file).empty() && !detail::same_file(first.file, record.source);
    bool user_error = false;
    for (const auto* d : errors) user_error = user_error || (!d->file.empty() && detail::library_area(d->file).empty());
    finding.where = first.file + ":" + std::to_string(first.line);
    finding.headline = "The program does not compile: " + first.message;
    if (in_library && !user_error) {
      finding.owner = Owner::Library;
      finding.area = detail::library_area(first.file);
    } else {
      finding.owner = Owner::YourCode;
    }
    for (std::size_t i = 0; i < errors.size() && i < 4; ++i) {
      finding.evidence.push_back(errors[i]->file + ":" + std::to_string(errors[i]->line) +
                                 (errors[i]->column > 0 ? ":" + std::to_string(errors[i]->column) : std::string()) +
                                 ": error: " + errors[i]->message);
    }
    if (finding.owner == Owner::Library) {
      finding.steps.push_back("Every error is inside PlussII's own headers, starting at " + finding.where + ". If the program is "
                              "small and uses PlussII as documented, this is a library bug: attach this report.");
      finding.steps.push_back("Check that the compiler is one PlussII supports (C++20; `pluss doctor` shows what was found).");
    } else {
      finding.steps.push_back("Open " + finding.where + (source_name.empty() ? "" : " (in " + source_name + " or a file it includes)") +
                              " and fix the first error only: " + first.message + ". Later errors are often caused by it.");
      const std::string& m = first.message;
      // The compiler's own suggestion, when it made one, is the cheapest fix.
      for (const auto& d : diagnostics) {
        if (d.severity == "note" && detail::contains(d.message, "did you mean")) {
          finding.steps.push_back("The compiler suggests a fix: " + d.message + (d.file.empty() ? "" : " (" + d.file + ":" + std::to_string(d.line) + ")"));
          break;
        }
      }
      const bool about_pluss = detail::contains(output, "pluss");
      if (!about_pluss) {
        finding.steps.push_back("Nothing in these errors mentions PlussII, so this is most likely plain C++ in the program itself.");
      }
      if (about_pluss && (detail::contains(m, "undeclared identifier") || detail::contains(m, "was not declared") || detail::contains(m, "has not been declared"))) {
        finding.steps.push_back("A name is not known here. Start with `#include <pluss/pluss.h>`, and check the namespace: free "
                                "functions are in `pluss::series`, `pluss::note`, `pluss::timeline`; types such as `pluss::Series` "
                                "are in `pluss`.");
      }
      if (about_pluss && (detail::contains(m, "no matching") || detail::contains(m, "no viable") || detail::contains(m, "no member named") ||
          detail::contains(m, "no type named") || detail::contains(m, "cannot convert") || detail::contains(m, "no known conversion"))) {
        finding.steps.push_back("The name or the argument types do not match what PlussII offers. Look the function up in the API "
                                "reference (https://plussible.org/docs/api) and compare the arguments. Method names are one or "
                                "two lowercase words.");
      }
      if (about_pluss) {
        finding.steps.push_back("If the code matches the documentation and still does not compile, report it as a library bug: attach "
                                "this report and the smallest program that fails.");
      }
    }
    return finding;
  }

  // 3. A test run that failed.
  static const std::regex failed_tests(R"((\d+) (?:tests? )?failed|FAILED|Failure:|REQUIRE\(|CHECK\()");
  std::vector<std::string> failing;
  for (const auto& line : lines) {
    if (std::regex_search(line, failed_tests) && !detail::contains(line, "0 failed") && failing.size() < 8) failing.push_back(line);
  }
  if (!failing.empty() && record.stage != "run" && (record.stage == "test" || detail::contains(output, "test cases"))) {
    finding.kind = Kind::Tests;
    finding.owner = Owner::Unclear;
    finding.headline = "Tests failed: " + detail::trim(failing.front());
    finding.evidence = failing;
    finding.steps.push_back("Run only the failing test by name (`pluss test <name>`) so the output is short.");
    finding.steps.push_back("Read the expected and actual values in the first failure. Decide whether the test's expectation or the "
                            "code is wrong before changing either.");
    finding.steps.push_back("If the test is the library's own, attach this report as a bug.");
    return finding;
  }

  // 4. The program died or exited with a code, and said nothing that can be read.
  if (detail::is_crash_code(record.code)) {
    finding.kind = Kind::Crash;
    finding.owner = Owner::Unclear;
    finding.headline = "The program crashed: it ended with " + describe_code(record.code) + ".";
    finding.steps.push_back("Run it again with `pluss run --debug " + (source_name.empty() ? std::string("<file>") : source_name) +
                            "` so the crash has file and line numbers, and under a debugger (`lldb` or `gdb`) to see where it stops.");
    if (record.code == 137) {
      finding.steps.push_back("If it is out of memory, reduce the data or the batch size and watch memory while it runs.");
    }
    if (record.code == 139 || record.code == -1073741819) {
      finding.steps.push_back("Common causes in a program: a handle used after `std::move`, an index past the end of a container, or "
                              "a reference to a temporary that is gone. A crash inside PlussII with a valid program is a library bug.");
    }
    if (!record.captured) {
      finding.steps.push_back("Nothing the program printed was captured. Run `<program> 2>&1 | pluss chronicle -` to include it.");
    }
    return finding;
  }
  if (record.code != 0 || !output.empty()) {
    finding.kind = record.captured ? Kind::Exit : Kind::Unknown;
    finding.owner = Owner::Unclear;
    finding.headline = record.code != 0 ? "The command ended with exit code " + std::to_string(record.code) + "."
                                        : "A failure was recorded without a recognisable error.";
    if (!record.captured) {
      finding.steps.push_back("What the program printed was not captured here. Run it again and pipe it in: "
                              "`pluss run <file> 2>&1 | pluss chronicle -` (or `<program> 2>&1 | pluss chronicle -`).");
    } else {
      finding.steps.push_back("The output contains no compiler error, error trace or crash code to point at. Read its last lines first.");
    }
    finding.steps.push_back("If the program decided to exit with that code, look for the `return` or `exit` that chose it.");
  }
  return finding;
}

// ---- the page --------------------------------------------------------------------------------------------------------

// The home folder and the user name replaced by "~", so a report can be shared without showing whose machine it came from.
inline std::string redact(std::string text) {
  static const std::regex unix_home_start(R"((^|[\s"'`(=:\[])(/Users|/home)/[^/\s"'`:]+)");
  static const std::regex unix_home(R"((/Users|/home)/[^/\s"'`:]+)");
  static const std::regex windows_home(R"(([A-Za-z]:)[\\/]+Users[\\/]+[^\\/"'`:\r\n]+)");
  text = std::regex_replace(text, unix_home_start, "$1~");  // a path that begins here: "/Users/example/x" -> "~/x"
  text = std::regex_replace(text, unix_home, "/~");          // a path joined to another ("dir/Users/example/x") keeps its slash
  text = std::regex_replace(text, windows_home, "~");
  for (const char* variable : {"HOME", "USERPROFILE"}) {
    if (const char* home = std::getenv(variable); home != nullptr && std::string_view(home).size() > 3) {
      std::size_t at = 0;
      const std::string needle = home;
      while ((at = text.find(needle, at)) != std::string::npos) {
        text.replace(at, needle.size(), "~");
        ++at;
      }
    }
  }
  return text;
}

namespace detail {

inline const char* kind_name(Kind kind) {
  switch (kind) {
    case Kind::Compile: return "compile error";
    case Kind::Link: return "link error";
    case Kind::Configure: return "build setup";
    case Kind::Runtime: return "run-time error";
    case Kind::Crash: return "crash";
    case Kind::Tests: return "failing tests";
    case Kind::Exit: return "non-zero exit";
    default: return "unknown";
  }
}

inline const char* owner_text(Owner owner) {
  switch (owner) {
    case Owner::YourCode: return "most likely the program (start there)";
    case Owner::Library: return "most likely PlussII (a library bug, if the program is minimal)";
    case Owner::Setup: return "this machine's setup";
    default: return "not clear from the output alone";
  }
}

// A page's text must not close its own code fence.
inline std::string fenced(const std::string& text, std::size_t first_lines, std::size_t last_lines) {
  auto lines = split_lines(text);
  std::vector<std::string> kept;
  if (lines.size() > first_lines + last_lines + 1) {
    kept.assign(lines.begin(), lines.begin() + static_cast<std::ptrdiff_t>(first_lines));
    kept.push_back("... " + std::to_string(lines.size() - first_lines - last_lines) + " lines omitted ...");
    kept.insert(kept.end(), lines.end() - static_cast<std::ptrdiff_t>(last_lines), lines.end());
  } else {
    kept = lines;
  }
  std::string body;
  for (auto line : kept) {
    std::size_t at = 0;
    while ((at = line.find("```", at)) != std::string::npos) line.replace(at, 3, "'''");
    body += line + "\n";
  }
  return "```text\n" + body + "```\n";
}

}  // namespace detail

inline std::string render(const Record& record, const Finding& finding, bool include_source) {
  std::ostringstream page;
  page << "# PlussII failure report\n\n";
  page << "**What happened:** " << (finding.headline.empty() ? "a failure was recorded" : finding.headline) << "\n\n";
  if (!finding.where.empty()) page << "**Open first:** `" << finding.where << "`\n\n";
  page << "**Kind:** " << detail::kind_name(finding.kind) << "  \n"
       << "**Whose problem:** " << detail::owner_text(finding.owner);
  if (!finding.area.empty()) page << " (library area: " << finding.area << ")";
  page << "\n\n";

  page << "## Where to begin\n\n";
  if (finding.steps.empty()) page << "1. Read the output below, from the last line upward.\n";
  for (std::size_t i = 0; i < finding.steps.size(); ++i) page << (i + 1) << ". " << finding.steps[i] << "\n";
  page << "\n";

  if (!finding.evidence.empty()) {
    page << "## The lines that matter\n\n";
    std::string text;
    for (const auto& line : finding.evidence) text += line + "\n";
    page << detail::fenced(text, 40, 40) << "\n";
  }

  if (!finding.frames.empty()) {
    page << "## Frames, oldest first\n\n| | Where | In | Source |\n| --- | --- | --- | --- |\n";
    for (const auto& frame : finding.frames) {
      page << "| " << (frame.library ? "PlussII" : "program") << " | `" << frame.file << (frame.line > 0 ? ":" + std::to_string(frame.line) : "")
           << "` | `" << frame.function << "` | " << (frame.source.empty() ? "" : "`" + frame.source + "`") << " |\n";
    }
    page << "\n";
  }

  page << "## About this run\n\n"
       << "- Command: `" << record.command << "`\n"
       << "- Stage: " << (record.stage.empty() ? "unknown" : record.stage) << "\n"
       << "- Exit code: " << (!record.command.empty() && record.command.front() == '(' ? std::string("not known (the text was piped in)") : describe_code(record.code)) << "\n"
       << "- PlussII: " << (record.version.empty() ? "unknown" : record.version) << "\n"
       << "- Platform: " << (record.platform.empty() ? "unknown" : record.platform) << "\n"
       << "- When: " << record.when << "\n\n";

  page << "## Reproduce\n\n";
  if (!record.command.empty() && record.command.front() != '(') page << "Run `" << record.command << "` from the same folder.\n\n";
  page << "Run `pluss doctor` and add its output if this is about building.\n\n";

  if (!record.output.empty()) {
    page << "## Output\n\n" << detail::fenced(record.output, 60, 140) << "\n";
  } else {
    page << "## Output\n\nNothing was captured.\n\n";
  }

  if (include_source && !record.source.empty()) {
    std::ifstream in(record.source, std::ios::binary);
    const std::string text((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    if (!text.empty()) page << "## Program (" << fs::path(record.source).filename().string() << ")\n\n" << detail::fenced(text, 200, 200) << "\n";
  }

  page << "---\n\n"
       << "To send this: open an issue at https://github.com/plussible/PlussII/issues and attach this file. "
       << "It was made on this machine and nothing was sent anywhere. The home folder and user name were replaced by `~`";
  page << (include_source ? ", and the program's text is included as you asked.\n" : ". The program's text is not included; add `--include-source` to include it.\n");
  return redact(page.str());
}

// ---- the command ---------------------------------------------------------------------------------------------------

inline int command(const fs::path& folder, const std::vector<std::string>& args, const std::string& version) {
  bool list = false, to_stdout = false, include_source = false, from_stdin = false, wipe = false;
  std::size_t which = 1;
  fs::path out = "pluss-chronicle.md";
  for (std::size_t i = 0; i < args.size(); ++i) {
    const std::string& arg = args[i];
    if (arg == "--list") list = true;
    else if (arg == "--stdout") to_stdout = true;
    else if (arg == "--include-source") include_source = true;
    else if (arg == "--clear") wipe = true;
    else if (arg == "-") from_stdin = true;
    else if (arg == "--out" && i + 1 < args.size()) out = args[++i];
    else if (!arg.empty() && std::all_of(arg.begin(), arg.end(), [](unsigned char c) { return std::isdigit(c) != 0; })) which = std::stoul(arg);
    else {
      if (arg == "--out") std::cerr << "pluss chronicle: --out needs a file name\n";
      else std::cerr << "pluss chronicle: unknown option '" << arg << "'\n";
      std::cerr << "usage: pluss chronicle [N] [--out file] [--stdout] [--include-source]\n"
                   "       pluss chronicle -            analyse text piped in, for example: program 2>&1 | pluss chronicle -\n"
                   "       pluss chronicle --list       the failures kept on this machine\n"
                   "       pluss chronicle --clear      delete them\n";
      return 2;
    }
  }
  if (wipe) {
    const std::size_t removed = clear(folder);
    std::cout << "pluss chronicle: deleted " << removed << " saved failure" << (removed == 1 ? "" : "s") << "\n";
    return 0;
  }
  Record record;
  if (from_stdin) {
    record.output.assign(std::istreambuf_iterator<char>(std::cin), std::istreambuf_iterator<char>());
    record.when = now_utc();
    record.command = "(text piped to pluss chronicle)";
    record.version = version;
    record.platform = platform_name();
    record.captured = true;
    record.code = 1;
  } else {
    const auto records = load_recent(folder);
    if (list) {
      if (records.empty()) std::cout << "No failures are kept on this machine.\n";
      for (std::size_t i = 0; i < records.size(); ++i) {
        const Finding found = analyse(records[i]);
        std::cout << (i + 1) << ". " << records[i].when << "  " << redact(records[i].command) << "\n   " << redact(found.headline) << "\n";
      }
      return 0;
    }
    if (records.empty()) {
      std::cout << "No failure is kept on this machine. Failures of `pluss run`, `pluss check`, `pluss build` and `pluss test` are "
                   "saved as they happen.\nTo analyse text from anywhere else: program 2>&1 | pluss chronicle -\n";
      return 0;
    }
    if (which < 1 || which > records.size()) {
      std::cerr << "pluss chronicle: " << which << " is not a saved failure; " << records.size() << (records.size() == 1 ? " is" : " are")
                << " kept, numbered 1" << (records.size() == 1 ? "" : "-" + std::to_string(records.size())) << " (see: pluss chronicle --list)\n";
      return 2;
    }
    record = records[which - 1];
  }
  const Finding finding = analyse(record);
  const std::string page = render(record, finding, include_source);
  if (to_stdout) {
    std::cout << page;
    return 0;
  }
  {
    std::ofstream file(out, std::ios::binary);
    file << page;
    file.flush();
    if (!file) {
      std::cerr << "pluss chronicle: cannot write " << out.string() << " (does the folder exist, and may it be written to?). "
                << "Use --stdout to print the report instead.\n";
      return 1;
    }
  }
  std::cout << redact(finding.headline) << "\n";
  if (!finding.where.empty()) std::cout << "Open first: " << redact(finding.where) << "\n";
  for (std::size_t i = 0; i < finding.steps.size() && i < 2; ++i) std::cout << "  " << (i + 1) << ". " << redact(finding.steps[i]) << "\n";
  std::cout << "\nThe full report is in " << out.string() << ". Read it, then attach it to an issue. Nothing was sent.\n";
  return 0;
}

}  // namespace pluss_cli::failure
