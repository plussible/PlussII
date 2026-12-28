// pluss install: put the libraries of a project where other projects find them, as a package manager would.
//
//   <prefix>/include/...                     the headers of each library's public include folders
//   <prefix>/lib/<library file>              the library
//   <prefix>/lib/pkgconfig/<name>.pc         for pkg-config, and for a pluss project that names the prefix
//   <prefix>/lib/cmake/<name>/<name>Config.cmake   for CMake's find_package, with the imported target <name>::<name>
//
// A project that then writes `prefix = "<prefix>"` in a [dependency.<name>] table (or under [project]) uses the library
// without knowing how it was built.
#pragma once

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <set>
#include <string>
#include <vector>

#include "project_build.h"
#include "project_file.h"

namespace pluss_cli::install {

namespace fs = std::filesystem;

inline bool is_header(const fs::path& file) {
  static const std::set<std::string> names{".h", ".hpp", ".hh", ".hxx", ".inl", ".ipp", ".tpp", ".cuh"};
  return names.count(file.extension().string()) != 0;
}

inline void write(const fs::path& file, const std::string& text) {
  std::error_code ec;
  fs::create_directories(file.parent_path(), ec);
  std::ofstream out(file, std::ios::binary | std::ios::trunc);
  out << text;
  if (!out.flush()) throw project::Mistake{"could not write " + file.string()};
}

// What names a library for others: itself first, then what it needs, each library after the ones it uses.
inline std::vector<const project::Target*> with_what_they_use(const project::Project& project, const std::vector<std::string>& names) {
  std::vector<const project::Target*> out;
  std::set<std::string> seen;
  std::vector<std::string> trail;
  std::function<void(const project::Target&)> visit = [&](const project::Target& target) {
    if (!seen.insert(target.name).second) return;
    for (const auto& dep : target.deps) {
      const project::Target* inner = project.target(dep);
      if (inner != nullptr && (inner->type == "static" || inner->type == "shared")) visit(*inner);
    }
    out.push_back(&target);
  };
  for (const auto& name : names) {
    const project::Target* target = project.target(name);
    if (target == nullptr) throw project::Mistake{"'" + name + "' is not a target of this project"};
    if (target->type != "static" && target->type != "shared") {
      throw project::Mistake{"'" + name + "' is " + std::string(target->type == "executable" ? "a program" : "a " + target->type) + ", not a library: pluss install puts libraries (static or shared) in place"};
    }
    visit(*target);
  }
  return out;
}

inline std::string escaped(const std::string& text) {
  std::string out;
  for (const char c : text) {
    if (c == '"' || c == '\\') out += '\\';
    out += c;
  }
  return out;
}

// Copies the header files below `folder` into <prefix>/include, keeping the folders under it. Returns how many.
inline std::size_t copy_headers(const fs::path& folder, const fs::path& prefix) {
  std::size_t copied = 0;
  std::error_code ec;
  if (!fs::is_directory(folder, ec)) return 0;
  for (fs::recursive_directory_iterator it(folder, fs::directory_options::skip_permission_denied, ec), end; !ec && it != end; it.increment(ec)) {
    if (!it->is_regular_file(ec) || !is_header(it->path())) continue;
    const fs::path to = prefix / "include" / it->path().lexically_relative(folder);
    fs::create_directories(to.parent_path(), ec);
    fs::copy_file(it->path(), to, fs::copy_options::overwrite_existing, ec);
    if (ec) throw project::Mistake{"could not copy " + it->path().string() + " to " + to.string() + ": " + ec.message()};
    ++copied;
  }
  return copied;
}

// Lays the libraries of `names` (and the libraries they use) out under `prefix`. Prints what went where.
inline void make(const project::Project& project, const project::BuildOptions& options, const std::vector<project::Artifact>& artifacts,
                 const std::vector<std::string>& names, const fs::path& prefix, const std::string& version, std::ostream& say) {
  project::Planner planner(project, options);
  const auto libraries = with_what_they_use(project, names);
  std::set<std::string> installed;
  for (const auto* library : libraries) installed.insert(library->name);
  for (const auto* library : libraries) {
    const auto built = std::find_if(artifacts.begin(), artifacts.end(), [&](const project::Artifact& a) { return a.name == library->name; });
    if (built == artifacts.end()) throw project::Mistake{"'" + library->name + "' was not built"};
#if defined(_WIN32)
    if (library->type == "shared") {
      throw project::Mistake{"'" + library->name + "' is a shared library: pluss install puts static libraries in place on Windows"};
    }
#endif
    const std::string file = built->file.filename().string();
    std::error_code ec;
    fs::create_directories(prefix / "lib", ec);
    fs::copy_file(built->file, prefix / "lib" / file, fs::copy_options::overwrite_existing, ec);
    if (ec) throw project::Mistake{"could not copy " + built->file.string() + " to " + (prefix / "lib" / file).string() + ": " + ec.message()};

    std::size_t headers = 0;
    for (const auto& word : library->settings.public_include) {
      fs::path folder = planner.expanded_word(word);
      if (folder.is_relative()) folder = project.root / folder;
      headers += copy_headers(folder.lexically_normal(), prefix);
    }
    if (library->settings.public_include.empty()) {
      say << "pluss: note: " << library->name << " has no public-include, so no headers were installed for it\n";
    }

    std::vector<std::string> defines, words, used;
    for (const auto& word : project.all.public_define) defines.push_back(planner.expanded_word(word));
    for (const auto& word : library->settings.public_define) defines.push_back(planner.expanded_word(word));
    for (const auto* list : {&library->settings.link, &library->settings.public_link}) {
      for (const auto& word : *list) {
        const std::string text = planner.expanded_word(word);
        if (!text.empty() && text.front() != '-' && fs::path(text).is_absolute()) {
          throw project::Mistake{"cannot install '" + library->name + "': its link words name '" + text + "', a file of this machine; name a system library by its plain name"};
        }
        words.push_back(text);
      }
    }
    for (const auto& dep : library->deps) {
      if (installed.count(dep) != 0) used.push_back(dep);
      else if (project.dependency(dep) != nullptr) {
        say << "pluss: note: " << library->name << " also needs the dependency '" << dep << "': it is not installed with it\n";
      }
    }

    // pkg-config: the stem of the file is the name -l takes.
    std::string stem = fs::path(file).stem().string();
    if (stem.rfind("lib", 0) == 0) stem = stem.substr(3);
    // A space in a folder name is written with a backslash before it, as the file format asks: pkg-config prints the path from it.
    std::string folder = prefix.generic_string();
    for (std::size_t at = folder.find(' '); at != std::string::npos; at = folder.find(' ', at + 2)) folder.insert(at, "\\");
    std::string pc = "prefix=" + folder + "\nincludedir=${prefix}/include\nlibdir=${prefix}/lib\n\n";
    pc += "Name: " + library->name + "\nDescription: " + library->name + ", installed by pluss\nVersion: " + version + "\n";
    if (!used.empty()) {
      pc += "Requires:";
      for (const auto& dep : used) pc += " " + dep;
      pc += "\n";
    }
    pc += "Cflags: -I${includedir}";
    for (const auto& define : defines) pc += " -D" + define;
    pc += "\nLibs: -L${libdir} -l" + stem;
    for (const auto& word : words) pc += " " + word;
    pc += "\n";
    write(prefix / "lib" / "pkgconfig" / (library->name + ".pc"), pc);

    // CMake: an imported target, found from the folder of this file so the prefix can move.
    std::string cmake = "# Written by pluss install.\nget_filename_component(_pluss_prefix \"${CMAKE_CURRENT_LIST_DIR}/../../..\" ABSOLUTE)\n";
    for (const auto& dep : used) {
      cmake += "if(NOT TARGET " + dep + "::" + dep + ")\n  include(\"${CMAKE_CURRENT_LIST_DIR}/../" + dep + "/" + dep + "Config.cmake\")\nendif()\n";
    }
    cmake += "if(NOT TARGET " + library->name + "::" + library->name + ")\n";
    cmake += std::string("  add_library(") + library->name + "::" + library->name + " " + (library->type == "shared" ? "SHARED" : "STATIC") + " IMPORTED)\n";
    cmake += "  set_target_properties(" + library->name + "::" + library->name + " PROPERTIES\n";
    cmake += "    IMPORTED_LOCATION \"${_pluss_prefix}/lib/" + file + "\"\n    INTERFACE_INCLUDE_DIRECTORIES \"${_pluss_prefix}/include\"\n";
    if (!defines.empty()) {
      cmake += "    INTERFACE_COMPILE_DEFINITIONS \"";
      for (std::size_t i = 0; i < defines.size(); ++i) cmake += (i ? ";" : "") + escaped(defines[i]);
      cmake += "\"\n";
    }
    std::string links;
    for (const auto& dep : used) links += (links.empty() ? "" : ";") + dep + "::" + dep;
    for (const auto& word : words) {
      // CMake takes a system library by its plain name; "-lname" is not understood by every linker it drives.
      links += (links.empty() ? "" : ";") + escaped(word.rfind("-l", 0) == 0 ? word.substr(2) : word);
    }
    if (!links.empty()) cmake += "    INTERFACE_LINK_LIBRARIES \"" + links + "\"\n";
    cmake += "  )\nendif()\n";
    write(prefix / "lib" / "cmake" / library->name / (library->name + "Config.cmake"), cmake);

    say << "pluss: installed " << library->name << " (" << file << ", " << headers << " header" << (headers == 1 ? "" : "s") << ") in "
        << prefix.generic_string() << "\n";
  }
}

}  // namespace pluss_cli::install
