// A project with no build file: what its folders mean, written out as the plussmap.toml that would say the same.
//
//   src/          the program. Each file there with a main() is a program; the other files are shared by them and the tests.
//   lib/<name>/   a library of its own (files directly in lib/ are one library too).
//   include/      headers for everything.
//   tests/        each file with a main() is a test; the other files are helpers for the tests.
#pragma once
#include "letpp.h"

#include <algorithm>
#include <cctype>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <optional>
#include <set>
#include <string>
#include <vector>

namespace pluss_cli::layout {

namespace fs = std::filesystem;

inline bool is_source(const fs::path& file) {
  const std::string e = file.extension().string();
  return e == ".cpp" || e == ".cc" || e == ".cxx" || e == ".c" || e == ".cu" || e == ".pls";
}

inline bool is_header(const fs::path& file) {
  const std::string e = file.extension().string();
  return e == ".h" || e == ".hpp" || e == ".hh" || e == ".hxx" || e == ".inl" || e == ".ipp";
}

// The sources and headers below a folder, sorted, leaving hidden folders alone.
inline std::vector<fs::path> files_in(const fs::path& folder) {
  std::vector<fs::path> found;
  std::error_code ec;
  for (fs::recursive_directory_iterator it(folder, fs::directory_options::skip_permission_denied, ec), end; !ec && it != end; it.increment(ec)) {
    const std::string name = it->path().filename().string();
    if (!name.empty() && name.front() == '.') {
      if (it->is_directory(ec)) it.disable_recursion_pending();
      continue;
    }
    if (it->is_regular_file(ec) && (is_source(it->path()) || is_header(it->path()))) found.push_back(it->path());
  }
  std::sort(found.begin(), found.end());
  return found;
}

inline bool has_sources(const fs::path& folder) {
  const auto files = files_in(folder);
  return std::any_of(files.begin(), files.end(), [](const fs::path& file) { return is_source(file); });
}

// Whether `folder` is laid out as a project. The home folder and a drive's root are never taken for one.
inline bool is_project(const fs::path& folder) {
  std::error_code ec;
  const char* home = std::getenv("HOME");
  if (home == nullptr) home = std::getenv("USERPROFILE");
  if (folder == folder.root_path() || (home != nullptr && fs::equivalent(folder, home, ec))) return false;
  return has_sources(folder / "src") || has_sources(folder / "lib");
}

inline std::string text_of(const fs::path& file) {
  std::ifstream in(file, std::ios::binary);
  return {std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>()};
}

// The text with comments and string contents blanked, so that what is only mentioned is not taken for code.
inline std::string code_of(const std::string& text) {
  std::string out = text;
  for (std::size_t i = 0; i < out.size(); ++i) {
    if (out.compare(i, 2, "//") == 0) {
      while (i < out.size() && out[i] != '\n') out[i++] = ' ';
    } else if (out.compare(i, 2, "/*") == 0) {
      const std::size_t end = out.find("*/", i + 2);
      for (const std::size_t stop = end == std::string::npos ? out.size() : end + 2; i < stop; ++i) {
        if (out[i] != '\n') out[i] = ' ';
      }
      --i;
    } else if (out[i] == '"' || (out[i] == '\'' && (i == 0 || !std::isalnum(static_cast<unsigned char>(out[i - 1]))))) {
      const char quote = out[i];
      for (++i; i < out.size() && out[i] != quote && out[i] != '\n'; ++i) {
        if (out[i] == '\\' && i + 1 < out.size()) out[i++] = ' ';
        out[i] = ' ';
      }
    }
  }
  return out;
}

inline bool has_main(const fs::path& file) {
  const std::string code = code_of(text_of(file));
  const auto word = [](char c) { return std::isalnum(static_cast<unsigned char>(c)) || c == '_'; };
  for (std::size_t at = code.find("main"); at != std::string::npos; at = code.find("main", at + 4)) {
    if (at == 0 || word(code[at - 1]) || code[at - 1] == ':' || code[at - 1] == '.') continue;
    std::size_t after = at + 4;
    while (after < code.size() && std::isspace(static_cast<unsigned char>(code[after]))) ++after;
    if (after >= code.size() || code[after] != '(') continue;
    std::size_t before = at;
    while (before > 0 && std::isspace(static_cast<unsigned char>(code[before - 1]))) --before;
    const std::size_t end = before;
    while (before > 0 && word(code[before - 1])) --before;
    const std::string type = code.substr(before, end - before);
    if (type == "int" || type == "auto") return true;
  }
  return false;
}

// Whether a file includes a PlussII header (the include line is read from the text, as its path is a string).
inline bool uses_pluss(const fs::path& file) {
  if (letpp::is_source(file)) return true;
  const std::string text = text_of(file);
  const std::string code = code_of(text);
  for (std::size_t at = code.find('#'); at != std::string::npos; at = code.find('#', at + 1)) {
    const std::size_t end = text.find('\n', at);
    const std::string line = text.substr(at, end == std::string::npos ? std::string::npos : end - at);
    if (line.find("include") != std::string::npos && (line.find("<pluss/") != std::string::npos || line.find("\"pluss/") != std::string::npos)) return true;
  }
  return false;
}

inline std::string quoted(const std::string& text) {
  std::string out = "\"";
  for (const char c : text) {
    if (c == '"' || c == '\\') out += '\\';
    out += c;
  }
  return out + "\"";
}

inline std::string list_of(const std::vector<std::string>& items) {
  std::string out = "[";
  for (const auto& item : items) out += (out.size() > 1 ? ", " : "") + quoted(item);
  return out + "]";
}

// A name a target can have, and one no other target has taken.
inline std::string unused_name(std::string wanted, std::set<std::string>& taken, const std::string& kind) {
  for (char& c : wanted) {
    if (!std::isalnum(static_cast<unsigned char>(c)) && c != '_' && c != '-') c = '_';
  }
  if (wanted.empty()) wanted = kind;
  if (wanted == "pluss") wanted += "-" + kind;  // that word is the dependency on PlussII
  std::string name = wanted;
  if (taken.count(name) != 0) name = wanted + "-" + kind;
  for (int i = 2; taken.count(name) != 0; ++i) name = wanted + "-" + kind + std::to_string(i);
  taken.insert(name);
  return name;
}

// The plussmap.toml that describes the folder's layout. `named` is the project's name; the folder's when empty.
inline std::string describe(const fs::path& root, const std::string& named = "") {
  const auto relative = [&](const fs::path& file) { return file.lexically_relative(root).generic_string(); };
  // One pattern per kind of source present, so that a file added later is picked up without touching anything.
  const auto patterns = [&](const std::string& folder, const std::vector<fs::path>& files, const std::string& depth) {
    std::set<std::string> kinds;
    for (const auto& file : files) {
      if (is_source(file)) kinds.insert(file.extension().string());
    }
    std::vector<std::string> out;
    for (const auto& kind : kinds) out.push_back(folder + depth + "*" + kind);
    return out;
  };

  std::error_code ec;
  const std::string project = !named.empty() ? named : fs::weakly_canonical(root, ec).filename().string();
  const auto src = files_in(root / "src"), lib = files_in(root / "lib"), tests = files_in(root / "tests"), headers = files_in(root / "include");
  bool pluss = false;
  for (const auto* group : {&src, &lib, &tests, &headers}) {
    for (const auto& file : *group) pluss = pluss || uses_pluss(file);
  }
  const auto deps = [&](std::vector<std::string> names) {
    if (pluss) names.push_back("pluss");
    return list_of(names);
  };

  std::set<std::string> taken;
  std::vector<std::string> includes, libraries;
  std::string targets;
  for (const char* folder : {"include", "src", "lib"}) {
    if (fs::is_directory(root / folder, ec)) includes.push_back(folder);
  }

  std::vector<fs::path> folders;
  for (fs::directory_iterator it(root / "lib", ec), end; !ec && it != end; it.increment(ec)) {
    if (it->is_directory(ec) && it->path().filename().string().front() != '.') folders.push_back(it->path());
  }
  std::sort(folders.begin(), folders.end());
  const auto library = [&](const std::string& wanted, const std::vector<std::string>& sources) {
    const std::string name = unused_name(wanted, taken, "lib");
    libraries.push_back(name);
    targets += "\n[target." + name + "]\ntype = \"static\"\nsources = " + list_of(sources) + "\ndeps = " + deps({}) + "\n";
  };
  for (const auto& folder : folders) {
    if (fs::is_directory(folder / "include", ec)) includes.push_back(relative(folder / "include"));
    else includes.push_back(relative(folder));
    const auto sources = patterns(relative(folder), files_in(folder), "/**/");
    if (!sources.empty()) library(folder.filename().string(), sources);
  }
  std::vector<fs::path> loose;
  for (const auto& file : lib) {
    if (file.parent_path() == root / "lib") loose.push_back(file);
  }
  if (const auto sources = patterns("lib", loose, "/"); !sources.empty()) library(project, sources);

  std::vector<fs::path> mains, shared;
  for (const auto& file : src) {
    if (is_source(file)) (has_main(file) ? mains : shared).push_back(file);
  }
  std::vector<std::string> used = libraries, main_names;
  for (const auto& file : mains) main_names.push_back(relative(file));
  // The programs take their names first, so that `pluss run` and the folder agree.
  std::vector<std::string> programs;
  for (const auto& file : mains) programs.push_back(unused_name(mains.size() == 1 ? project : file.stem().string(), taken, "app"));
  if (!shared.empty()) {
    const std::string core = unused_name(project + "-core", taken, "lib");
    targets += "\n[target." + core + "]\ntype = \"static\"\nsources = " + list_of(patterns("src", src, "/**/")) + "\n";
    if (!main_names.empty()) targets += "exclude = " + list_of(main_names) + "\n";
    targets += "deps = " + deps(libraries) + "\n";
    used.insert(used.begin(), core);
  }
  for (std::size_t i = 0; i < mains.size(); ++i) {
    // The only program of a src/ holding nothing else takes the folder, so a file added beside it is part of it.
    const auto sources = mains.size() == 1 && shared.empty() ? patterns("src", src, "/**/") : std::vector<std::string>{relative(mains[i])};
    targets += "\n[target." + programs[i] + "]\nsources = " + list_of(sources) + "\ndeps = " + deps(used) + "\n";
  }

  std::vector<fs::path> checks;
  std::vector<std::string> helpers;
  for (const auto& file : tests) {
    if (!is_source(file)) continue;
    if (has_main(file)) checks.push_back(file);
    else helpers.push_back(relative(file));
  }
  if (!checks.empty()) includes.push_back("tests");
  for (const auto& file : checks) {
    std::vector<std::string> sources{relative(file)};
    sources.insert(sources.end(), helpers.begin(), helpers.end());
    const std::string name = unused_name(file.stem().string(), taken, "test");
    targets += "\n[target." + name + "]\ntype = \"test\"\nsources = " + list_of(sources) + "\ndeps = " + deps(used) + "\n";
  }

  std::string out = "[project]\nname = " + quoted(project) + "\n";
  if (!includes.empty()) out += "\n[all]\ninclude = " + list_of(includes) + "\n";
  return out + targets;
}

}  // namespace pluss_cli::layout
