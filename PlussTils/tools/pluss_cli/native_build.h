// Builds single programs against a PlussII download without CMake.
//
// Everything CMake used to work out for `pluss run program.cpp` is already written down in the download: the files under
// lib/cmake record, for each library, where it is, what it needs defined, which headers it adds and what it links. This
// reads those records, compiles each source only when it or a header it includes has changed (the compiler's own
// dependency file says which headers those are), several at a time, and links. Nothing is generated for another tool to
// build, and nothing outside the C++ compiler is run.
//
// A download whose records name something this does not know how to find is refused with the name, and the caller keeps
// the CMake path for it.
//
// On Windows the download is built with ClangCL, so programs are built with clang++ (Visual Studio's "C++ Clang tools" or
// LLVM) in its ordinary command-line form, against the same Microsoft C++ runtime as the libraries.
#pragma once

#include "cuda_toolkit.h"

#include <algorithm>
#include <atomic>
#include <cctype>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <functional>
#include <iostream>
#include <iterator>
#include <map>
#include <mutex>
#include <optional>
#include <set>
#include <sstream>
#include <string>
#include <string_view>
#include <thread>
#include <unordered_map>
#include <vector>

namespace pluss_cli::native {

namespace fs = std::filesystem;

struct ToolResult {
  int code{-1};
  std::string output;
};
// Runs a program with these arguments (no shell) and returns what it printed.
using Runner = std::function<ToolResult(const std::vector<std::string>&)>;

// What every program built against a download is compiled and linked with.
struct Sdk {
  std::vector<std::string> definitions;  // NAME or NAME=value
  std::vector<std::string> includes;     // searched as system headers
  std::vector<std::string> libraries;    // in link order: each before the ones it needs
  std::vector<std::string> system;       // system libraries and frameworks, after them
  std::vector<std::string> toolkits;     // "cuda", "cudnn": what the download was built with and this machine must have
  std::string stamp;                     // changes when any of the libraries does
};

inline std::string text_of(const fs::path& path) {
  std::ifstream in(path, std::ios::binary);
  return {std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>()};
}

inline std::string digest(std::string_view text) {  // FNV-1a, 64-bit: names cache entries and tells changed files apart
  std::uint64_t h = 1469598103934665603ULL;
  for (const char c : text) {
    h ^= static_cast<unsigned char>(c);
    h *= 1099511628211ULL;
  }
  char out[17];
  std::snprintf(out, sizeof out, "%016llx", static_cast<unsigned long long>(h));
  return out;
}

inline std::string replace_all(std::string text, const std::string& from, const std::string& to) {
  for (std::size_t at = text.find(from); at != std::string::npos; at = text.find(from, at + to.size())) text.replace(at, from.size(), to);
  return text;
}

inline std::vector<std::string> split(const std::string& text, char separator) {
  std::vector<std::string> parts;
  std::string part;
  std::istringstream stream(text);
  while (std::getline(stream, part, separator)) {
    if (!part.empty()) parts.push_back(part);
  }
  return parts;
}

// ---- the compiler ----------------------------------------------------------------------------------

struct Compiler {
  std::string cxx, c, archiver;  // archiver is used on Windows, where it sits beside the compiler
  std::string version;           // what `cxx --version` says
};

// CXX when it is set; else the system's c++. On Windows: clang++ from the path, from LLVM's own folder, or the one that
// comes with Visual Studio.
inline std::optional<Compiler> find_compiler(const Runner& run, std::string& why) {
  const auto variable = [](const char* name) {
    const char* value = std::getenv(name);
    return std::string(value != nullptr ? value : "");
  };
  std::vector<std::string> candidates;
  if (!variable("CXX").empty()) {
    candidates = {variable("CXX")};
  } else {
#if defined(_WIN32)
    candidates = {"clang++"};
    const std::string programs = variable("ProgramFiles"), programs86 = variable("ProgramFiles(x86)");
    if (!programs.empty()) candidates.push_back(programs + "/LLVM/bin/clang++.exe");
    if (!programs86.empty()) {
      const ToolResult found = run({programs86 + "/Microsoft Visual Studio/Installer/vswhere.exe", "-latest", "-products", "*", "-property", "installationPath"});
      std::string folder = found.code == 0 ? found.output.substr(0, found.output.find_first_of("\r\n")) : std::string();
      if (!folder.empty()) candidates.push_back(folder + "/VC/Tools/Llvm/x64/bin/clang++.exe");
    }
#else
    candidates = {"c++"};
#endif
  }
  for (const auto& candidate : candidates) {
    const ToolResult version = run({candidate, "--version"});
    if (version.code != 0) continue;
    Compiler compiler{candidate, variable("CC"), "ar", version.output};
#if defined(_WIN32)
    if (version.output.find("clang") == std::string::npos || version.output.find("windows-msvc") == std::string::npos) {
      why = "'" + candidate + "' is not clang++ for the Microsoft runtime, which this download needs";
      continue;
    }
    const fs::path path(candidate);
    const bool placed = path.has_parent_path();
    if (compiler.c.empty()) compiler.c = placed ? (path.parent_path() / "clang.exe").string() : "clang";
    compiler.archiver = placed ? (path.parent_path() / "llvm-ar.exe").string() : "llvm-ar";
#else
    if (compiler.c.empty()) compiler.c = "cc";
#endif
    return compiler;
  }
  if (why.empty() && !variable("CXX").empty()) {
    why = "no C++ compiler: '" + candidates.front() + "' does not run (set CXX, or --compiler, to one that does)";
  }
  if (why.empty()) {
#if defined(_WIN32)
    why = "no clang++ was found: run `winget install LLVM.LLVM`, or add \"C++ Clang tools for Windows\" in the Visual Studio "
          "Installer, or set CXX";
#else
    why = "no C++ compiler: '" + candidates.front() + "' does not run (set CXX to one that does)";
#endif
  }
  return std::nullopt;
}

// Flags every compile and link needs on this system.
inline std::vector<std::string> system_flags() {
#if defined(_WIN32)
  return {"-fms-runtime-lib=dll"};  // the runtime the download's libraries use
#else
  return {};
#endif
}

// And what every link needs besides: clang++ names the static C runtime on its own, which must not be linked beside the DLL
// one the objects and libraries ask for.
inline std::vector<std::string> system_link_flags() {
#if defined(_WIN32)
  return {"-Wl,/NODEFAULTLIB:libcmt", "-Wl,/INCREMENTAL:NO"};  // programs are linked afresh under a staging name
#elif defined(__linux__)
  return {"-pthread", "-ldl"};  // part of the C library on new systems, separate libraries on older ones
#else
  return {};
#endif
}

// Windows looks for a program's DLLs beside it, so the download's are copied there.
inline void copy_download_dlls(const fs::path& prefix, const fs::path& folder) {
#if defined(_WIN32)
  std::error_code ec;
  fs::create_directories(folder, ec);
  for (const auto& entry : fs::directory_iterator(prefix / "bin", ec)) {
    if (entry.path().extension() == ".dll") fs::copy_file(entry.path(), folder / entry.path().filename(), fs::copy_options::update_existing, ec);
  }
#else
  (void)prefix, (void)folder;
#endif
}

// ---- the download's records ------------------------------------------------------------------------

struct Target {
  std::map<std::string, std::vector<std::string>> properties;
};

// The `set_target_properties(name PROPERTIES KEY "value" ...)` blocks of one exported file.
inline void read_targets(const std::string& text, const std::string& prefix, std::map<std::string, Target>& targets) {
  const std::string opening = "set_target_properties(";
  for (std::size_t at = text.find(opening); at != std::string::npos; at = text.find(opening, at + 1)) {
    std::size_t i = at + opening.size();
    const auto word = [&]() {
      while (i < text.size() && std::isspace(static_cast<unsigned char>(text[i]))) ++i;
      const std::size_t start = i;
      while (i < text.size() && !std::isspace(static_cast<unsigned char>(text[i])) && text[i] != ')' && text[i] != '"') ++i;
      return text.substr(start, i - start);
    };
    const std::string name = word();
    if (word() != "PROPERTIES") continue;
    while (i < text.size()) {
      const std::string key = word();
      if (key.empty()) break;
      while (i < text.size() && std::isspace(static_cast<unsigned char>(text[i]))) ++i;
      if (i >= text.size() || text[i] != '"') break;
      std::string value;
      for (++i; i < text.size() && text[i] != '"'; ++i) {
        if (text[i] == '\\' && i + 1 < text.size()) ++i;
        value += text[i];
      }
      ++i;
      targets[name].properties[key] = split(replace_all(value, "${_IMPORT_PREFIX}", prefix), ';');
    }
  }
}

// The static libraries the download carries for its own use (Arrow, Parquet, libzip, ...).
inline std::vector<std::string> read_bundle(const std::string& text, const std::string& folder) {
  std::vector<std::string> items;
  const std::string opening = "list(APPEND _pluss_native_libs ";
  for (std::size_t at = text.find(opening); at != std::string::npos; at = text.find(opening, at + 1)) {
    std::size_t start = at + opening.size();
    const std::size_t end = text.find('\n', start);
    std::string item = text.substr(start, end == std::string::npos ? std::string::npos : end - start);
    while (!item.empty() && (item.back() == ')' || std::isspace(static_cast<unsigned char>(item.back())))) item.pop_back();
    if (item.rfind("[==[", 0) == 0 && item.size() >= 8) item = item.substr(4, item.size() - 8);
    else if (item.size() >= 2 && item.front() == '"') item = item.substr(1, item.size() - 2);
    items.push_back(replace_all(item, "${_pluss_native_dir}", folder));
  }
  return items;
}

class SdkReader {
 public:
  // The description, or why it cannot be built from here.
  static std::optional<Sdk> read(const fs::path& prefix, std::string& why) {
    SdkReader reader;
    reader.prefix_ = prefix.generic_string();
    if (const fs::path description = prefix / "share" / "pluss" / "sdk.txt"; fs::is_regular_file(description)) {
      return reader.finish(reader.describe(text_of(description)), why);
    }
    const fs::path cmake = prefix / "lib" / "cmake";
    std::error_code ec;
    for (const fs::path folder : {cmake / "Pluss", cmake / "PlussQit"}) {
      std::vector<fs::path> files;
      for (const auto& entry : fs::directory_iterator(folder, ec)) files.push_back(entry.path());
      std::sort(files.begin(), files.end());
      for (const auto& file : files) {
        const std::string name = file.filename().string();
        if (name.find("Targets") != std::string::npos) read_targets(text_of(file), reader.prefix_, reader.targets_);
        if (name == "PlussNativeBundle.cmake") reader.bundle_ = read_bundle(text_of(file), reader.prefix_ + "/lib/pluss-native");
      }
    }
    if (reader.targets_.count("Pluss::pluss") == 0) {
      why = "the download's library records (lib/cmake) were not found";
      return std::nullopt;
    }
    for (const char* root : {"Pluss::pluss", "Pluss::PlussMic", "Pluss::PlussPl"}) {
      if (reader.targets_.count(root) != 0 && !reader.visit(root)) {
        why = reader.why_;
        return std::nullopt;
      }
    }
    // Libraries were recorded as their needs were finished with, so the reverse order puts each before what it needs.
    std::reverse(reader.sdk_.libraries.begin(), reader.sdk_.libraries.end());
    return reader.finish(true, why);
  }

 private:
  // share/pluss/sdk.txt, written by `pluss package`: one "kind value" a line, in link order, paths from the prefix.
  bool describe(const std::string& text) {
    std::istringstream lines(text);
    for (std::string line; std::getline(lines, line);) {
      while (!line.empty() && (line.back() == '\r' || line.back() == ' ')) line.pop_back();
      const std::size_t space = line.find(' ');
      if (line.empty() || line.front() == '#' || space == std::string::npos) continue;
      const std::string kind = line.substr(0, space), value = line.substr(space + 1);
      if (kind == "define") sdk_.definitions.push_back(value);
      else if (kind == "include") sdk_.includes.push_back(prefix_ + "/" + value);
      else if (kind == "library") sdk_.libraries.push_back(prefix_ + "/" + value);
      else if (kind == "system") sdk_.system.push_back(value);
      else if (kind == "toolkit") sdk_.toolkits.push_back(value);
    }
    return !sdk_.libraries.empty();
  }

  std::optional<Sdk> finish(bool ok, std::string& why) {
    if (!ok) {
      why = "the download's description (share/pluss/sdk.txt) names no library";
      return std::nullopt;
    }
    if (!add_toolkits(why)) return std::nullopt;
    std::error_code ec;
    std::string stamp;
    for (const auto& library : sdk_.libraries) {
      const auto size = fs::file_size(library, ec);
      if (ec) {
        why = "a library of the download is missing: " + library;
        return std::nullopt;
      }
      stamp += library + " " + std::to_string(size) + " " + std::to_string(static_cast<long long>(fs::last_write_time(library, ec).time_since_epoch().count())) + "\n";
    }
    sdk_.stamp = digest(stamp);
    sdk_.definitions.push_back("PLUSS_SDK_PREFIX=\"" + prefix_ + "\"");
    return sdk_;
  }

  // A download built for NVIDIA GPUs carries neither CUDA nor cuDNN: its programs take this machine's. CUDA must be
  // there; without cuDNN they still build, and say at run time that it is unavailable.
  bool add_toolkits(std::string& why) {
    for (const auto& name : sdk_.toolkits) {
      std::string missing;
      if (name == "cuda") {
        const auto cuda = toolkit::find_cuda(missing);
        if (!cuda) {
          why = "this download is built for NVIDIA GPUs, and " + missing;
          return false;
        }
        if (!cuda->include.empty()) add_once(sdk_.includes, cuda->include);
        for (const auto& word : cuda->link) add_once(sdk_.system, word);
      } else if (name == "cudnn") {
        if (const auto cudnn = toolkit::find_cudnn(missing)) {
          if (!cudnn->include.empty()) add_once(sdk_.includes, cudnn->include);
          for (const auto& word : cudnn->link) add_once(sdk_.system, word);
        }
      }
    }
    return true;
  }

  static void add_once(std::vector<std::string>& list, const std::string& item) {
    if (std::find(list.begin(), list.end(), item) == list.end()) list.push_back(item);
  }

  bool visit(const std::string& name) {
    if (!seen_.insert(name).second) return true;
    const auto found = targets_.find(name);
    const auto& properties = found->second.properties;
    const auto property = [&](const std::string& key) {
      const auto it = properties.find(key);
      return it == properties.end() ? std::vector<std::string>{} : it->second;
    };
    for (const auto& definition : property("INTERFACE_COMPILE_DEFINITIONS")) add_once(sdk_.definitions, definition);
    for (const auto& include : property("INTERFACE_INCLUDE_DIRECTORIES")) add_once(sdk_.includes, include);
    for (const auto& item : property("INTERFACE_LINK_LIBRARIES")) {
      if (!link(item)) return false;
    }
    // A DLL is linked through its import library; everything else is the library file itself.
    for (const char* wanted : {"IMPORTED_IMPLIB", "IMPORTED_LOCATION"}) {
      const auto located = std::find_if(properties.begin(), properties.end(),
                                        [&](const auto& entry) { return entry.first.rfind(wanted, 0) == 0 && !entry.second.empty(); });
      if (located != properties.end()) {
        add_once(sdk_.libraries, located->second.front());
        break;
      }
    }
    return true;
  }

  bool link(std::string item) {
    if (item.rfind("$<LINK_ONLY:", 0) == 0 && item.back() == '>') item = item.substr(12, item.size() - 13);
    if (item.empty()) return true;
    if (targets_.count(item) != 0 || load_external_target(item)) return visit(item);
    if (item == "Pluss::NativeBundle") {
      if (!seen_.insert(item).second) return true;
      // Recorded needed-first, so after the final reversal they come out in the bundle's own order.
      for (auto it = bundle_.rbegin(); it != bundle_.rend(); ++it) {
        if (!link(*it)) return false;
      }
      return true;
    }
    if (item.rfind("-framework ", 0) == 0) {
      const std::string framework = item.substr(11);
      if (seen_.insert(item).second) sdk_.system.insert(sdk_.system.end(), {"-framework", framework});
      return true;
    }
#if defined(_WIN32)
    if (item == "Threads::Threads" || item == "pthread" || item == "dl" || item == "m" || item == "rt") return true;
    // A Windows download carries curl and SQLite itself.
    if (!bundle_.empty() && (item == "CURL::libcurl" || item == "CURL::libcurl_static" || item == "SQLite3::SQLite3" || item == "SQLite::SQLite3" ||
                             item == "Pluss::Zip")) {
      return link("Pluss::NativeBundle");
    }
    if (item.front() == '/' && item.find(':') != std::string::npos) return add_system("-Wl," + item);  // a linker option
    if (item.front() != '-' && item.find("::") == std::string::npos && !fs::path(item).is_absolute()) {  // a system library by name
      std::string name = item;
      if (name.size() > 4 && (name.compare(name.size() - 4, 4, ".lib") == 0 || name.compare(name.size() - 4, 4, ".LIB") == 0)) name.resize(name.size() - 4);
      return add_system("-l" + name);
    }
#elif defined(__APPLE__)
    if (item == "Threads::Threads" || item == "pthread") return true;
#else
    if (item == "Threads::Threads" || item == "pthread") return add_system("-pthread");
#endif
    if (item == "dl" || item == "m") return add_system("-l" + item);
    if (item == "CURL::libcurl" || item == "CURL::libcurl_static") return add_system("-lcurl");
    if (item == "SQLite3::SQLite3" || item == "SQLite::SQLite3") return add_system("-lsqlite3");
    if (item == "X11::X11") return add_system("-lX11");
    if (item == "X11::Xi") return add_system("-lXi");
    if (item == "Freetype::Freetype") return add_system("-lfreetype");
    if (item == "Pluss::Zip") return bundle_.empty() ? add_system("-lzip") : link("Pluss::NativeBundle");
    if (item == "Pluss::Unistring") {
      std::error_code ec;
      for (const auto& entry : fs::directory_iterator(fs::path(prefix_) / "lib", ec)) {
        if (entry.path().filename().string().rfind("libunistring", 0) == 0) {
          add_once(sdk_.libraries, entry.path().generic_string());
          return true;
        }
      }
      return add_system("-lunistring");
    }
    if (item.front() == '-') return add_system(item);
    if (fs::path(item).is_absolute()) {
      add_once(sdk_.libraries, item);
      return true;
    }
    // A bare name is a system library, as it is to CMake; a name with :: is a target only CMake could look up.
    if (item.find_first_of(":/\\$<> ") == std::string::npos) return add_system("-l" + item);
    why_ = "the download links '" + item + "', which only CMake knows how to find";
    return false;
  }

  // Imported dependencies are often already installed beside a user's C++
  // environment. Read their exported target records directly, using the same
  // small parser as the PlussII download; this does not invoke CMake.
  bool load_external_target(const std::string& name) {
    const std::size_t separator = name.find("::");
    if (separator == std::string::npos) return false;
    const std::string package = name.substr(0, separator);
    if (package.empty() || package.find_first_not_of("ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789_-") != std::string::npos)
      return false;
    std::vector<fs::path> prefixes;
    const auto append_env = [&](const char* key) {
      const char* value = std::getenv(key);
      if (!value) return;
#if defined(_WIN32)
      constexpr char separator_char = ';';
#else
      constexpr char separator_char = ':';
#endif
      for (const auto& part : split(value, separator_char)) prefixes.emplace_back(part);
    };
    append_env("CMAKE_PREFIX_PATH");
    append_env("CONDA_PREFIX");
    std::error_code ec;
    for (const auto& prefix : prefixes) {
      for (const auto& base : {prefix / "lib" / "cmake", prefix / "lib64" / "cmake"}) {
        const fs::path folder = base / package;
        std::vector<fs::path> files;
        for (const auto& entry : fs::directory_iterator(folder, ec)) {
          const std::string filename = entry.path().filename().string();
          if (filename.find("Targets") != std::string::npos && entry.path().extension() == ".cmake") files.push_back(entry.path());
        }
        ec.clear();
        std::sort(files.begin(), files.end());
        for (const auto& file : files) read_targets(text_of(file), prefix.generic_string(), targets_);
        if (targets_.count(name) != 0) {
          const fs::path library_dir = base.parent_path();
          add_once(sdk_.system, "-L" + library_dir.generic_string());
#if !defined(_WIN32)
          add_once(sdk_.system, "-Wl,-rpath," + library_dir.generic_string());
#endif
          return true;
        }
      }
    }
    return false;
  }

  bool add_system(const std::string& flag) {
    add_once(sdk_.system, flag);
    return true;
  }

  std::string prefix_, why_;
  std::map<std::string, Target> targets_;
  std::vector<std::string> bundle_;
  std::set<std::string> seen_;
  Sdk sdk_;
};

// ---- compiling and linking --------------------------------------------------------------------------

struct Program {
  std::string id, stem;
  std::vector<fs::path> sources;
  std::vector<std::vector<fs::path>> include_dirs;  // for each source, the folders its own headers are looked for in
};

struct Options {
  fs::path prefix;
  fs::path work;      // this build profile's cache folder
  std::string type;   // RelWithDebInfo, Release or Debug
  std::string compiler;
  unsigned jobs = 1;
  bool verbose = false;
  Runner run;
};

struct Result {
  bool ok = false;
  fs::path binary;
  std::string output;  // everything the compiler and linker said
};

inline std::vector<std::string> words_of_variable(const char* name) {
  std::vector<std::string> words;
  if (const char* raw = std::getenv(name)) {
    std::istringstream stream(raw);
    std::string word;
    while (stream >> word) words.push_back(word);
  }
  return words;
}

// The words of CXXFLAGS (or CFLAGS) for a compile, without an optimisation level (-O0, -O1, -O2, -O3, -Os, -Og, -Oz, -Ofast): the
// build's profile sets that, and a level from the environment (conda sets -O2) would otherwise come last and win. Said once.
inline std::vector<std::string> compile_words_of_variable(const char* name) {
  std::vector<std::string> words;
  static bool said = false;
  for (const auto& word : words_of_variable(name)) {
    const bool level = word.size() >= 2 && word.compare(0, 2, "-O") == 0 &&
                       (word.size() == 2 || word == "-Ofast" || (word.size() == 3 && std::string("0123sgz").find(word[2]) != std::string::npos));
    if (!level) { words.push_back(word); continue; }
    if (!said) {
      said = true;
      std::cerr << "pluss: note: " << name << " has " << word << ", which is left out: the build's profile sets the optimisation level (--profile, or a [profile.name] with flags)\n";
    }
  }
  return words;
}

// A command's arguments written to a file the tool reads instead (@file). Forward slashes need no escaping.
inline std::vector<std::string> in_response_file(const std::vector<std::string>& command, const fs::path& file) {
  std::ofstream out(file, std::ios::binary | std::ios::trunc);
  for (std::size_t i = 1; i < command.size(); ++i) {
    std::string word = command[i];
    std::replace(word.begin(), word.end(), '\\', '/');
    out << '"' << replace_all(word, "\"", "\\\"") << "\"\n";
  }
  return {command.front(), "@" + file.string()};
}

// The files a compiler's dependency file (-MMD -MF) names: "object: file file \<newline> file", spaces escaped.
inline std::vector<std::string> dependencies_in(const std::string& text) {
  std::vector<std::string> files;
  const std::size_t colon = text.find(": ");
  if (colon == std::string::npos) return files;
  std::string file;
  for (std::size_t i = colon + 2; i < text.size(); ++i) {
    const char c = text[i];
    if (c == '\\' && i + 1 < text.size() && (text[i + 1] == ' ' || text[i + 1] == '#')) {
      file += text[++i];
    } else if (c == '\\' && i + 1 < text.size() && (text[i + 1] == '\n' || text[i + 1] == '\r')) {
      ++i;
    } else if (std::isspace(static_cast<unsigned char>(c))) {
      if (!file.empty()) files.push_back(file);
      file.clear();
    } else {
      file += c;
    }
  }
  if (!file.empty()) files.push_back(file);
  return files;
}

// Moves a file into place. On Windows a file that was just written can be held for a moment by a scanner or an indexer, and the
// move is refused; it is tried again a few times before it is called a failure.
inline std::error_code move_into_place(const fs::path& from, const fs::path& to) {
  std::error_code ec;
  for (int attempt = 0; attempt < 40; ++attempt) {
    ec.clear();
    fs::rename(from, to, ec);
    if (!ec) return ec;
    std::this_thread::sleep_for(std::chrono::milliseconds(25));
  }
  return ec;
}

// What built things were made from, and whether they still are. Shared by the program builder and the project builder, with
// each file looked at once per run however many objects include it.
class Records {
 public:
  Records(std::string library_prefix, fs::path sets) : library_prefix_(std::move(library_prefix)), sets_(std::move(sets)) {}

  static fs::path key_of(const fs::path& built) { return fs::path(built.string() + ".key"); }

  // Something built is current when every file it was made from still is as it was. A file whose time or size moved is read
  // and compared, so saving a file without changing it rebuilds nothing. For a library's or the system's header an unmoved
  // time and size is taken as unchanged without reading it; so is the user's own file that was written more than two seconds before the record, and one written later is read. A build's library headers
  // are mostly the same ones for every object, so they are kept once as a set, which is looked at once per run.
  bool current(const fs::path& built) {
    std::error_code ec;
    if (!fs::is_regular_file(built, ec)) return false;
    const std::string text = text_of(key_of(built));
    if (text.empty()) return false;
    // When the record was made: a file last written well before that, and unchanged in time and size since, is the file the
    // record was made from, so it is not read again. One written within two seconds of the record is read, the way Git
    // treats a file that was written as its index was.
    const auto made = fs::last_write_time(key_of(built), ec);
    return lines_current(text, ec ? 0 : static_cast<long long>(made.time_since_epoch().count()));
  }

  // Called before something is made again: its old record goes, so an interrupted run cannot leave it beside a new file,
  // and the file system's own time is taken, to tell afterwards which inputs were written while the work ran.
  static fs::file_time_type start(const fs::path& built) {
    std::error_code ec;
    fs::remove(key_of(built), ec);
    const fs::path mark(built.string() + ".start");
    std::ofstream(mark, std::ios::trunc) << '\n';
    const auto time = fs::last_write_time(mark, ec);
    fs::remove(mark, ec);
    return time;
  }

  // The file system's own time now, taken the way start() takes it.
  static fs::file_time_type clock_now(const fs::path& built) {
    std::error_code ec;
    const fs::path mark(built.string() + ".end");
    std::ofstream(mark, std::ios::trunc) << '\n';
    const auto time = fs::last_write_time(mark, ec);
    fs::remove(mark, ec);
    return time;
  }

  // An input written after `started` may not be what the work read, so it is recorded as changed and the next run does the
  // work again. Only a time between the start and now says that: a file dated later than the clock (a download whose files
  // carry the time of the machine that made it, unpacked west of it) was not written while the work ran, and is recorded as
  // it is, or everything made from it would be made again on every run.
  void remember(const fs::path& built, const fs::path& source, std::vector<std::string> files, fs::file_time_type started) {
    if (files.empty()) files.push_back(source.string());
    const auto ended = clock_now(built);
    std::string own, shared;
    for (const auto& file : files) {
      const State now = state(file);
      if (!now.exists) continue;
      std::string& out = of_a_library(file) ? shared : own;
      std::error_code ec;
      const auto written = fs::last_write_time(file, ec);
      if (!ec && written > started && written <= ended) {
        out += "0\t0\tchanged\t" + file + "\n";
        std::cerr << "pluss: note: " + file + " was written while " + built.filename().string() + " was being made, so it is made again next time\n";
        continue;
      }
      out += now.time + "\t" + now.size + "\t" + digest_of(file) + "\t" + file + "\n";
    }
    if (!shared.empty()) {
      const std::string name = digest(shared);
      const fs::path set = sets_ / name;
      std::error_code ec;
      if (!fs::is_regular_file(set, ec)) {
        fs::create_directories(sets_, ec);
        const fs::path staged = sets_ / (name + "." + digest(built.string()) + ".tmp");
        std::ofstream(staged, std::ios::binary | std::ios::trunc) << shared;
        ec = move_into_place(staged, set);
      }
      own += "set\t" + name + "\n";
    }
    const fs::path staged(key_of(built).string() + ".tmp");
    std::ofstream(staged, std::ios::binary | std::ios::trunc) << own;
    std::error_code ec;
    ec = move_into_place(staged, key_of(built));
    if (ec) std::cerr << "pluss: note: could not save what " + built.filename().string() + " was made from (" + ec.message() + "), so it is made again next time\n";
    forget(key_of(built).string());
  }

  // What a file holds now, as a digest.
  std::string digest_of(const std::string& file) {
    {
      const std::lock_guard<std::mutex> lock(mutex_);
      const auto found = states_.find(file);
      if (found != states_.end() && !found->second.digest.empty()) return found->second.digest;
    }
    const std::string value = digest(text_of(file));
    const std::lock_guard<std::mutex> lock(mutex_);
    states_[file].digest = value;
    return value;
  }

  // A file that was just written is looked at again.
  void forget(const std::string& file) {
    const std::lock_guard<std::mutex> lock(mutex_);
    states_.erase(file);
  }

 private:
  struct State {
    bool looked = false, exists = false;
    std::string time, size, digest;
  };

  bool lines_current(const std::string& text, long long recorded_at) {
    const long long margin = std::chrono::duration_cast<fs::file_time_type::duration>(std::chrono::seconds(2)).count();
    for (std::size_t start = 0; start < text.size();) {
      std::size_t end = text.find('\n', start);
      if (end == std::string::npos) end = text.size();
      const std::string_view line(text.data() + start, end - start);
      start = end + 1;
      if (line.rfind("set\t", 0) == 0) {
        if (!set_current(std::string(line.substr(4)))) return false;
        continue;
      }
      const std::size_t first = line.find('\t');
      const std::size_t second = first == std::string_view::npos ? first : line.find('\t', first + 1);
      const std::size_t third = second == std::string_view::npos ? second : line.find('\t', second + 1);
      if (third == std::string_view::npos) return false;
      const std::string file(line.substr(third + 1));
      const State now = state(file);
      if (!now.exists) return false;
      const bool unmoved = line.substr(0, first) == now.time && line.substr(first + 1, second - first - 1) == now.size;
      // An unmoved file is trusted when it is a library's, or when it was written long enough before the record was made.
      const bool settled = unmoved && recorded_at != 0 && std::strtoll(std::string(line.substr(0, first)).c_str(), nullptr, 10) + margin < recorded_at;
      if (!(unmoved && of_a_library(file)) && !settled && digest_of(file) != line.substr(second + 1, third - second - 1)) return false;
    }
    return true;
  }

  bool set_current(const std::string& name) {
    {
      const std::lock_guard<std::mutex> lock(mutex_);
      const auto found = set_results_.find(name);
      if (found != set_results_.end()) return found->second;
    }
    const std::string text = text_of(sets_ / name);
    const bool result = !text.empty() && lines_current(text, 0);  // a set holds a library's files only, trusted when unmoved
    const std::lock_guard<std::mutex> lock(mutex_);
    set_results_[name] = result;
    return result;
  }

  State state(const std::string& file) {
    {
      const std::lock_guard<std::mutex> lock(mutex_);
      const auto found = states_.find(file);
      if (found != states_.end() && found->second.looked) return found->second;
    }
    State now;
    now.looked = true;
    std::error_code ec;
    const auto time = fs::last_write_time(file, ec);
    if (!ec) {
      const auto size = fs::file_size(file, ec);
      if (!ec) {
        now.exists = true;
        now.time = std::to_string(static_cast<long long>(time.time_since_epoch().count()));
        now.size = std::to_string(size);
      }
    }
    const std::lock_guard<std::mutex> lock(mutex_);
    State& stored = states_[file];
    now.digest = stored.digest;
    stored = now;
    return now;
  }

  bool of_a_library(const std::string& name) const {
#if defined(_WIN32)
    std::string file = name;
    std::replace(file.begin(), file.end(), '\\', '/');
    if (file.size() > 2 && file.compare(1, 2, ":/") == 0 && file.find("/Program Files") == 2) return true;
#else
    const std::string& file = name;
#endif
    for (const std::string_view start : {std::string_view(library_prefix_), std::string_view("/Library/"), std::string_view("/Applications/"),
                                         std::string_view("/usr/"), std::string_view("/opt/")}) {
      if (!start.empty() && file.rfind(start, 0) == 0) return true;
    }
    return false;
  }

  std::string library_prefix_;
  fs::path sets_;
  std::mutex mutex_;
  std::unordered_map<std::string, State> states_;
  std::unordered_map<std::string, bool> set_results_;
};

class Builder {
 public:
  Builder(Options options, Sdk sdk, std::string compiler_version)
      : options_(std::move(options)),
        sdk_(std::move(sdk)),
        clang_(compiler_version.find("clang") != std::string::npos),
        records_(options_.prefix.generic_string() + "/", options_.work / "sets") {
    flags_ = {"-std=c++20"};
    for (const auto& flag : system_flags()) flags_.push_back(flag);
    if (options_.type == "Release") flags_.insert(flags_.end(), {"-O3", "-DNDEBUG"});
    else if (options_.type == "Debug") flags_.push_back("-g");
    else flags_.insert(flags_.end(), {"-O2", "-g", "-DNDEBUG"});
    for (const auto& word : compile_words_of_variable("CXXFLAGS")) flags_.push_back(word);
    for (const auto& definition : sdk_.definitions) flags_.push_back("-D" + definition);
    for (const auto& include : sdk_.includes) flags_.insert(flags_.end(), {"-isystem", include});
    std::string identity = options_.compiler + "\n" + compiler_version + "\n" + sdk_.stamp;
    for (const auto& flag : flags_) identity += "\n" + flag;
    identity_ = digest(identity);
  }

  // Builds every program, compiling their sources together. A program that fails does not stop the others.
  std::vector<Result> build(const std::vector<Program>& programs) {
    std::error_code ec;
    fs::create_directories(options_.work / "obj", ec);
    std::vector<Result> results(programs.size());
    const fs::path header = precompiled_header();
    const std::string header_made = header.empty() ? std::string("no header") : digest(text_of(Records::key_of(fs::path(header.string() + (clang_ ? ".pch" : ".gch")))));
    struct Compile {
      fs::path source, object;
      std::vector<fs::path> include_dirs;
      std::vector<std::size_t> programs;
      bool needed = false, failed = false;
      std::string output;
    };
    std::vector<Compile> compiles;
    std::map<std::string, std::size_t> by_object;
    std::vector<std::vector<std::size_t>> parts(programs.size());
    for (std::size_t p = 0; p < programs.size(); ++p) {
      const Program& program = programs[p];
      for (std::size_t s = 0; s < program.sources.size(); ++s) {
        std::string name = program.sources[s].generic_string() + "\n" + identity_ + "\n" + header_made;
        for (const auto& dir : program.include_dirs[s]) name += "\n" + dir.generic_string();
        const fs::path object = options_.work / "obj" / (digest(name) + ".o");
        const auto [it, fresh] = by_object.emplace(object.string(), compiles.size());
        if (fresh) compiles.push_back({program.sources[s], object, program.include_dirs[s], {}, !records_.current(object), false, {}});
        compiles[it->second].programs.push_back(p);
        parts[p].push_back(it->second);
      }
    }

    std::vector<std::size_t> needed;
    for (std::size_t i = 0; i < compiles.size(); ++i) {
      if (compiles[i].needed) needed.push_back(i);
    }
    std::atomic<std::size_t> next{0};
    std::mutex printing;
    const auto work = [&] {
      for (std::size_t n = next++; n < needed.size(); n = next++) {
        Compile& compile = compiles[needed[n]];
        std::vector<std::string> command{options_.compiler};
        command.insert(command.end(), flags_.begin(), flags_.end());
        for (const auto& dir : compile.include_dirs) command.push_back("-I" + dir.string());
        if (!header.empty()) command.insert(command.end(), {"-Winvalid-pch", "-include", header.string()});
        const fs::path listed = fs::path(compile.object).replace_extension(".d");
        const fs::path staged = fs::path(compile.object).replace_extension(".tmp.o");
        command.insert(command.end(), {"-MD", "-MF", listed.string(), "-c", compile.source.string(), "-o", staged.string()});
        say(printing, "compiling " + compile.source.filename().string(), command);
        const auto started = Records::start(compile.object);
        const ToolResult done = options_.run(command);
        compile.output = done.output;
        if (options_.verbose && !done.output.empty()) {
          const std::lock_guard<std::mutex> lock(printing);
          std::cerr << done.output;
        }
        std::error_code ignored;
        if (done.code != 0) {
          compile.failed = true;
          if (compile.output.empty()) compile.output = "the compiler failed on " + compile.source.string() + "\n";
          fs::remove(staged, ignored);
          fs::remove(compile.object, ignored);
          continue;
        }
        if (const auto moved = move_into_place(staged, compile.object); moved) {
          compile.failed = true;
          compile.output = "could not put " + compile.object.string() + " in place: " + moved.message() + "\n";
          continue;
        }
        records_.forget(compile.object.string());
        records_.remember(compile.object, compile.source, dependencies_in(text_of(listed)), started);
      }
    };
    std::vector<std::thread> workers;
    const unsigned count = std::max(1u, std::min<unsigned>(options_.jobs, static_cast<unsigned>(needed.size())));
    for (unsigned i = 1; i < count; ++i) workers.emplace_back(work);
    work();
    for (auto& worker : workers) worker.join();

    for (std::size_t p = 0; p < programs.size(); ++p) {
      Result& result = results[p];
      bool failed = false;
      std::vector<fs::path> objects;
      for (const std::size_t c : parts[p]) {
        result.output += compiles[c].output;
        failed = failed || compiles[c].failed;
        objects.push_back(compiles[c].object);
      }
      if (!failed) link(programs[p], objects, result);
    }
    return results;
  }

 private:
  void say(std::mutex& printing, const std::string& what, const std::vector<std::string>& command) const {
    if (!options_.verbose) return;
    const std::lock_guard<std::mutex> lock(printing);
    std::cerr << "pluss: " << what << "\n ";
    for (const auto& word : command) std::cerr << " " << word;
    std::cerr << "\n";
  }

  // What a file was when something was made from it: its time, size and a digest of its text.
  static std::string record_of(const fs::path& file) {
    std::error_code ec;
    const auto time = fs::last_write_time(file, ec);
    const auto size = fs::file_size(file, ec);
    if (ec) return {};
    return std::to_string(static_cast<long long>(time.time_since_epoch().count())) + "\t" + std::to_string(size) + "\t" +
           digest(text_of(file)) + "\t" + file.string();
  }

  // <pluss/pluss.h> parsed once per profile and reused by every source; without it each source parses it again. It records
  // every header it was made from and is made again when one of them changes: the compiler itself does not look at the
  // headers of a library again, and would go on using what it read before.
  fs::path precompiled_header() {
    const fs::path folder = options_.work / "pch" / identity_;
    const fs::path header = folder / "pluss_pch.hxx";
    const fs::path built = folder / (clang_ ? "pluss_pch.hxx.pch" : "pluss_pch.hxx.gch");
    if (records_.current(built)) return header;
    std::error_code ec;
    fs::create_directories(folder, ec);
    std::ofstream(header, std::ios::trunc) << "#include <pluss/pluss.h>\n";
    const fs::path staged = folder / "pluss_pch.tmp";
    const fs::path listed = folder / "pluss_pch.d";
    std::vector<std::string> command{options_.compiler};
    command.insert(command.end(), flags_.begin(), flags_.end());
    command.insert(command.end(), {"-MD", "-MF", listed.string(), "-x", "c++-header", header.string(), "-o", staged.string()});
    std::mutex printing;
    say(printing, "preparing the PlussII headers (once for this download and build type)", command);
    const auto started = Records::start(built);
    if (options_.run(command).code != 0) {
      fs::remove(staged, ec);
      fs::remove(built, ec);
      return {};  // the sources are compiled without it, and report whatever is wrong
    }
    fs::rename(staged, built, ec);
    if (ec) return {};
    records_.remember(built, header, dependencies_in(text_of(listed)), started);
    return header;
  }

  void link(const Program& program, const std::vector<fs::path>& objects, Result& result) {
    const fs::path folder = options_.work / "bin" / program.id;
#if defined(_WIN32)
    result.binary = folder / (program.stem + ".exe");
#else
    result.binary = folder / program.stem;
#endif
    std::vector<std::string> command{options_.compiler};
    // The compile-only flags mean nothing to the link; the optimisation, debug and target ones do.
    for (const auto& flag : flags_) {
      if (flag.rfind("-O", 0) == 0 || flag == "-g" || flag.rfind("-f", 0) == 0 || flag.rfind("-m", 0) == 0) command.push_back(flag);
    }
    for (const auto& object : objects) command.push_back(object.string());
#if defined(_WIN32)
    command.insert(command.end(), sdk_.libraries.begin(), sdk_.libraries.end());
#elif defined(__APPLE__)
    command.insert(command.end(), {"-Wl,-search_paths_first", "-Wl,-headerpad_max_install_names"});
    command.insert(command.end(), sdk_.libraries.begin(), sdk_.libraries.end());
#else
    command.push_back("-Wl,--start-group");
    command.insert(command.end(), sdk_.libraries.begin(), sdk_.libraries.end());
    command.push_back("-Wl,--end-group");
#endif
    command.insert(command.end(), sdk_.system.begin(), sdk_.system.end());
    for (const auto& flag : system_link_flags()) command.push_back(flag);
#if !defined(_WIN32)
    command.push_back("-Wl,-rpath," + (options_.prefix / "lib").string());
#endif
    for (const auto& word : words_of_variable("LDFLAGS")) command.push_back(word);

    std::string wanted = identity_;
    for (const auto& word : command) wanted += "\n" + word;
    for (const auto& object : objects) wanted += "\n" + object.string() + "\n" + text_of(Records::key_of(object));
    wanted = digest(wanted);
    std::error_code ec;
    const fs::path key = folder / (program.stem + ".linked");
    if (fs::is_regular_file(result.binary, ec) && text_of(key) == wanted) {
      result.ok = true;
      return;
    }
    fs::create_directories(folder, ec);
    const fs::path staged = folder / (program.stem + ".tmp");
    command.insert(command.end(), {"-o", staged.string()});
    std::mutex printing;
    say(printing, "linking " + program.stem, command);
#if defined(_WIN32)
    // The objects and libraries are more than a Windows command line holds, so they are handed over in a file.
    command = in_response_file(command, folder / (program.stem + ".rsp"));
    copy_download_dlls(options_.prefix, folder);
#endif
    const ToolResult done = options_.run(command);
    result.output += done.output;
    if (done.code != 0) {
      fs::remove(staged, ec);
      fs::remove(result.binary, ec);
      return;
    }
    fs::remove(key, ec);
    fs::rename(staged, result.binary, ec);
    if (ec) {
      result.output += "could not put the program at " + result.binary.string() + ": " + ec.message() + "\n";
      return;
    }
    std::ofstream(key, std::ios::trunc) << wanted;
    result.ok = true;
  }

  Options options_;
  Sdk sdk_;
  bool clang_;
  std::vector<std::string> flags_;
  std::string identity_;
  Records records_;
};


// What to tell a user whose compiler is too old for this download, from what the compiler printed; empty when the output shows
// no such problem. A compiler that does not know C++20 says so about -std=c++20; a compiler whose C++ library is older than the
// one the download was built with fails at the link step on a function the library does not have.
inline std::string toolchain_advice(const std::string& output) {
  const auto has = [&](const char* text) { return output.find(text) != std::string::npos; };
  if (has("unrecognized command line option '-std=c++20'") || has("unrecognized command-line option '-std=c++20'") ||
      has("invalid value 'c++20' in '-std=c++20'") || has("unknown argument: '-std=c++20'")) {
    return "this compiler is too old for C++20. PlussII needs GCC 11 or newer (or a recent clang). On the Red Hat family of systems "
           "(Rocky, Alma, RHEL 8) install gcc-toolset-13 and start a shell with it (scl enable gcc-toolset-13 bash); on a cluster, load "
           "a newer GCC module; on Ubuntu or Debian install a newer g++. Then run pluss doctor.";
  }
  if (has("_M_replace_cold") || (has("undefined reference to `std::") && has("libplussqit")) || has("GLIBCXX_3.4.3")) {
    return "the C++ library of this compiler is older than the one this download was built with, so the link step cannot find a "
           "function it needs. Use a newer GCC (on the Red Hat family of systems install gcc-toolset-13 and start a shell with it, "
           "scl enable gcc-toolset-13 bash; on a cluster, load a newer GCC module; on Ubuntu or Debian install a newer g++). "
           "Then run pluss doctor.";
  }
  return {};
}

}  // namespace pluss_cli::native
