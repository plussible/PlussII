// plussmap.toml: what a project is made of. A reader for the part of TOML a project file needs (tables, strings, numbers,
// booleans, arrays, inline tables) and the checks that turn it into a project, with every mistake named by its line.
#pragma once

#include "project_layout.h"

#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <functional>
#include <iterator>
#include <map>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <string_view>
#include <vector>

namespace pluss_cli::project {

namespace fs = std::filesystem;

// A mistake in the project file or in what it asks for.
struct Mistake {
  std::string what;
};

struct Value {
  enum class Kind { string, integer, boolean, array, table };
  Kind kind = Kind::table;
  std::string text;
  long long number = 0;
  bool flag = false;
  std::vector<Value> items;
  std::vector<std::pair<std::string, std::shared_ptr<Value>>> entries;
  int line = 0;

  Value* get(const std::string& key) const {
    for (const auto& [name, value] : entries) {
      if (name == key) return value.get();
    }
    return nullptr;
  }
};

class TomlReader {
 public:
  TomlReader(std::string text, std::string name) : text_(std::move(text)), name_(std::move(name)) {}

  Value read() {
    Value root;
    Value* table = &root;
    while (true) {
      skip(true);
      if (at_ >= text_.size()) break;
      if (text_[at_] == '[') {
        ++at_;
        if (at_ < text_.size() && text_[at_] == '[') fail("lists of tables ([[name]]) are not used in a project file");
        const std::vector<std::string> path = key_path();
        expect(']');
        table = &root;
        for (std::size_t i = 0; i < path.size(); ++i) {
          Value* next = table->get(path[i]);
          if (next == nullptr) {
            auto created = std::make_shared<Value>();
            created->line = line_;
            next = created.get();
            table->entries.emplace_back(path[i], std::move(created));
          } else if (next->kind != Value::Kind::table) {
            fail("'" + path[i] + "' is already a value, not a table");
          } else if (i + 1 == path.size() && !defined_.insert(next).second) {
            fail("the table [" + path[i] + "] appears twice");
          }
          table = next;
        }
        defined_.insert(table);
        end_of_line();
        continue;
      }
      pair(*table);
      end_of_line();
    }
    return root;
  }

 private:
  [[noreturn]] void fail(const std::string& what) const { throw Mistake{name_ + ":" + std::to_string(line_) + ": " + what}; }

  void skip(bool newlines) {
    while (at_ < text_.size()) {
      const char c = text_[at_];
      if (c == '#') {
        while (at_ < text_.size() && text_[at_] != '\n') ++at_;
      } else if (c == ' ' || c == '\t' || c == '\r') {
        ++at_;
      } else if (c == '\n' && newlines) {
        ++at_;
        ++line_;
      } else {
        break;
      }
    }
  }

  void expect(char c) {
    skip(false);
    if (at_ >= text_.size() || text_[at_] != c) fail(std::string("expected '") + c + "'");
    ++at_;
  }

  void end_of_line() {
    skip(false);
    if (at_ < text_.size() && text_[at_] != '\n') fail("unexpected text after the value");
  }

  std::string key() {
    skip(false);
    if (at_ < text_.size() && (text_[at_] == '"' || text_[at_] == '\'')) return string();
    const std::size_t start = at_;
    while (at_ < text_.size() && (std::isalnum(static_cast<unsigned char>(text_[at_])) || text_[at_] == '_' || text_[at_] == '-')) ++at_;
    if (start == at_) fail("expected a name");
    return text_.substr(start, at_ - start);
  }

  std::vector<std::string> key_path() {
    std::vector<std::string> path{key()};
    skip(false);
    while (at_ < text_.size() && text_[at_] == '.') {
      ++at_;
      path.push_back(key());
      skip(false);
    }
    return path;
  }

  std::string string() {
    const char quote = text_[at_++];
    std::string out;
    while (true) {
      if (at_ >= text_.size() || text_[at_] == '\n') fail("a string is not closed");
      const char c = text_[at_++];
      if (c == quote) return out;
      if (c == '\\' && quote == '"') {
        if (at_ >= text_.size()) fail("a string is not closed");
        const char e = text_[at_++];
        if (e == 'n') out += '\n';
        else if (e == 't') out += '\t';
        else if (e == '"' || e == '\\') out += e;
        else fail(std::string("unknown escape \\") + e + " (use '...' for text with backslashes)");
      } else {
        out += c;
      }
    }
  }

  Value value() {
    skip(false);
    Value out;
    out.line = line_;
    if (at_ >= text_.size()) fail("expected a value");
    const char c = text_[at_];
    if (c == '"' || c == '\'') {
      out.kind = Value::Kind::string;
      out.text = string();
    } else if (c == '[') {
      out.kind = Value::Kind::array;
      ++at_;
      while (true) {
        skip(true);
        if (at_ < text_.size() && text_[at_] == ']') break;
        out.items.push_back(value());
        skip(true);
        if (at_ < text_.size() && text_[at_] == ',') {
          ++at_;
          continue;
        }
        break;
      }
      skip(true);
      expect(']');
    } else if (c == '{') {
      ++at_;
      while (true) {
        skip(false);
        if (at_ < text_.size() && text_[at_] == '}') break;
        pair(out);
        skip(false);
        if (at_ < text_.size() && text_[at_] == ',') {
          ++at_;
          continue;
        }
        break;
      }
      expect('}');
    } else if (text_.compare(at_, 4, "true") == 0) {
      at_ += 4;
      out.kind = Value::Kind::boolean;
      out.flag = true;
    } else if (text_.compare(at_, 5, "false") == 0) {
      at_ += 5;
      out.kind = Value::Kind::boolean;
    } else if (std::isdigit(static_cast<unsigned char>(c)) || c == '-') {
      const std::size_t start = at_++;
      while (at_ < text_.size() && std::isdigit(static_cast<unsigned char>(text_[at_]))) ++at_;
      out.kind = Value::Kind::integer;
      out.number = std::strtoll(text_.substr(start, at_ - start).c_str(), nullptr, 10);
    } else {
      fail("a value is a \"string\", a number, true, false, a [list] or a { table }");
    }
    return out;
  }

  void pair(Value& table) {
    const int line = line_;
    const std::vector<std::string> path = key_path();
    expect('=');
    Value* target = &table;
    for (std::size_t i = 0; i + 1 < path.size(); ++i) {
      Value* next = target->get(path[i]);
      if (next == nullptr) {
        auto created = std::make_shared<Value>();
        created->line = line;
        next = created.get();
        target->entries.emplace_back(path[i], std::move(created));
      }
      target = next;
    }
    if (target->get(path.back()) != nullptr) fail("'" + path.back() + "' is given twice");
    auto stored = std::make_shared<Value>(value());
    stored->line = line;
    target->entries.emplace_back(path.back(), std::move(stored));
  }

  std::string text_, name_;
  std::size_t at_ = 0;
  int line_ = 1;
  std::set<const Value*> defined_;
};

// ---- the project ------------------------------------------------------------------------------------

// What a target or a dependency adds to a compile or a link. `public_` parts also reach whatever depends on it.
struct Settings {
  std::vector<std::string> include, public_include, define, public_define, flags, public_flags, objcxx_flags, cuda_flags, link, public_link;
};

struct Target {
  std::string name, type = "executable", standard, pch, cwd;
  std::vector<std::string> sources, exclude, deps, needs, args;
  Settings settings;
  bool has_pch_key = false;
  // false: left out of a bare `pluss build` and `pluss test`; built when named (or, for a test, matched by a word).
  bool by_default = true;
  // For pluss test: seconds after which the program is stopped (0: the run's own limit), and a test that must fail.
  long long timeout = 0;
  bool expect_fail = false;
  bool serial = false;  // run by itself, not beside other tests
  std::vector<std::string> proto;  // .proto files: the target is built with the C++ that protoc writes for them
  std::string option;              // a target an option switches on: built only when that option is on
  int line = 0;
};

struct Dependency {
  std::string name, pkg_config, version;
  // An installed library folder (`prefix`, ${env:NAME} allowed): its include/ and lib/ are used, and `libs` names what to link.
  std::string prefix;
  std::vector<std::string> libs;
  std::vector<std::string> components;  // compiled parts of a large library found in `prefix` (boost: filesystem, system)
  bool optional = false;  // missing: switched off (PLUSS_HAVE_<NAME>=0) instead of stopping the build
  Settings settings;  // all of it reaches what depends on the dependency
  // Source taken from somewhere else: a folder (`path`), a commit (`git` and `rev`) or an archive (`url` and `sha256`).
  std::string path, git, rev, url, sha256;
  std::vector<std::string> sources;  // compiled into a library, when the source has no plussmap.toml of its own
  bool from_source() const { return !path.empty() || !git.empty() || !url.empty(); }
  int line = 0;
};

struct Generator {
  std::string name, template_file;
  std::vector<std::string> command, inputs, outputs;
  std::map<std::string, std::string> values;
  int line = 0;
};

// [pack]: the ready-made third-party libraries the project is built against, fetched when PLUSS_DEPS does not name them.
struct Pack {
  std::string name, url;                       // ${host} in the url is the system, such as Linux-x86_64
  std::map<std::string, std::string> sha256;  // by host
};

// [check.<name>]: something the machine may or may not have, tried by compiling. It becomes an option that is on when the
// code compiles (and links, when `link` says what with).
struct Check {
  std::string name, code;
  std::vector<std::string> flags, link;  // ready for the command line
};

// [platform.<name>]: another machine to build for, chosen with --platform.
struct Platform {
  std::string system, compiler, c_compiler, archiver, target, sysroot;
  std::vector<std::string> flags, link, runner;  // runner: what runs a built program here, such as an emulator
};

// [package]: what `pluss package` puts into a download.
struct Package {
  std::string name, version;
  std::vector<std::string> targets, include;             // what is shipped, and the include folders its users get
  std::map<std::string, std::string> rename, templates;  // program names in bin/; destination = template file
  std::vector<std::pair<std::string, std::vector<std::string>>> files;  // folder in the download = file patterns
};

// What reading a project needs from the machine. Without them a file that asks for either is refused.
struct Machine {
  std::function<fs::path(const Dependency&)> fetch;  // the folder holding a git or url dependency
  std::function<bool(const Check&)> probe;           // whether a [check] compiles
};

struct Project {
  std::map<std::string, bool> options;  // [option.<name>]: whether this build has it
  std::optional<Pack> pack;
  std::optional<Package> package;
  fs::path root, file;
  std::string name, standard = "c++20";
  std::string prefix;                    // [project] prefix: where a dependency no other key places is installed
  std::string compiler;                  // [project] compiler: the C++ compiler to build with (CXX and --compiler come first)
  std::vector<std::string> includes;     // [project] include: folders (or patterns of folders) that hold a plussmap.toml of their own
  std::vector<std::string> unlisted_ok;  // [project] unlisted-ok: files that no target builds on purpose (patterns), left out of --unlisted
  Settings all;  // added to every target
  std::vector<Target> targets;
  std::vector<Dependency> dependencies;
  std::vector<Generator> generators;
  std::map<std::string, Settings> profiles;
  std::vector<std::string> empty_patterns;  // "[programs.x] pattern": a pattern of a group that matches no file (yet), so that a mistyped one is seen

  const Target* target(const std::string& wanted) const {
    for (const auto& t : targets) {
      if (t.name == wanted) return &t;
    }
    return nullptr;
  }
  const Dependency* dependency(const std::string& wanted) const {
    for (const auto& d : dependencies) {
      if (d.name == wanted) return &d;
    }
    return nullptr;
  }
};

// ---- file patterns ----------------------------------------------------------------------------------

// '*' and '?' stay inside one folder; '**' crosses any number of them.
inline bool matches(std::string_view pattern, std::string_view path) {
  if (pattern.empty()) return path.empty();
  if (pattern.size() >= 2 && pattern[0] == '*' && pattern[1] == '*') {
    std::string_view rest = pattern.substr(2);
    if (!rest.empty() && rest.front() == '/') {
      rest.remove_prefix(1);
      if (matches(rest, path)) return true;
      for (std::size_t i = 0; i < path.size(); ++i) {
        if (path[i] == '/' && matches(rest, path.substr(i + 1))) return true;
      }
      return false;
    }
    for (std::size_t i = 0; i <= path.size(); ++i) {
      if (matches(rest, path.substr(i))) return true;
    }
    return false;
  }
  if (pattern.front() == '*') {
    for (std::size_t i = 0; i <= path.size(); ++i) {
      if (matches(pattern.substr(1), path.substr(i))) return true;
      if (i < path.size() && path[i] == '/') break;
    }
    return false;
  }
  if (path.empty()) return false;
  if (pattern.front() != path.front() && !(pattern.front() == '?' && path.front() != '/')) return false;
  return matches(pattern.substr(1), path.substr(1));
}

class ProjectReader {
 public:
  // `platform` is "macos", "linux" or "windows": a [x.<platform>] table adds to [x] on that system only. `chosen` is
  // what --with and --without said about the project's options: [x.<option>] adds to [x] with it, [x.no-<option>] without.
  static Project read(const fs::path& file, const std::string& text, std::string platform,
                      const std::map<std::string, bool>& chosen = {}, const Machine& machine = {}, int depth = 0, bool part = false) {
    ProjectReader reader;
    reader.part_ = part;
    reader.machine_ = &machine;
    reader.root_ = file.parent_path();
    reader.name_ = file.filename().string();
    reader.platform_ = std::move(platform);
    const Value root = TomlReader(text, reader.name_).read();
    // Said first: a file written for a newer pluss may hold keys this one does not know.
    if (const Value* head = root.get("project"); head != nullptr && head->kind == Value::Kind::table) {
      const std::string needed = reader.string_of(*head, "requires", "");
      if (!needed.empty() && older(PLUSS_VERSION_STRING, needed, reader, *head)) {
        throw Mistake{reader.name_ + ": this project needs pluss " + needed + " or newer, and this is pluss " + PLUSS_VERSION_STRING +
                      (std::filesystem::is_regular_file(file.parent_path() / "tools" / "bootstrap_pluss.py")
                           ? " (pluss update, or build this project's own: python3 tools/bootstrap_pluss.py, then tool/pluss)"
                           : " (pluss update)")};
      }
    }
    Project project;
    project.file = file;
    project.root = file.parent_path();
    reader.only(root, {"project", "all", "option", "check", "platform", "target", "programs", "dependency", "generate", "profile", "pack", "package", "libraries", "executables", "tests"}, "the file");
    reader.options_of(root, chosen, project);
    std::vector<std::string> everywhere;  // [project] deps: what every target depends on
    if (const Value* head = root.get("project")) {
      reader.only(*head, {"name", "standard", "deps", "requires", "unlisted-ok", "include", "compiler", "prefix"}, "[project]");
      reader.list_into(*head, "include", project.includes);
      reader.list_into(*head, "deps", everywhere);
      reader.list_into(*head, "unlisted-ok", project.unlisted_ok);
      project.name = reader.string_of(*head, "name", "");
      project.compiler = reader.string_of(*head, "compiler", "");
      project.prefix = reader.string_of(*head, "prefix", "");
      project.standard = reader.standard_of(*head, project.standard);
    }
    if (project.name.empty()) project.name = project.root.filename().string();
    if (const Value* all = root.get("all")) {
      reader.settings_of(*all, project.all, "[all]");
      reader.only(*all, reader.setting_keys({}), "[all]");
    }
    reader.each(root, "target", [&](const std::string& name, const Value& table) { project.targets.push_back(reader.target_of(name, table)); });
    reader.each(root, "programs", [&](const std::string& name, const Value& table) { reader.programs_of(name, table, project); });
    reader.each(root, "dependency", [&](const std::string& name, const Value& table) { project.dependencies.push_back(reader.dependency_of(name, table)); });
    reader.each(root, "generate", [&](const std::string& name, const Value& table) { project.generators.push_back(reader.generator_of(name, table)); });
    reader.each(root, "profile", [&](const std::string& name, const Value& table) {
      reader.only(table, reader.setting_keys({}), "[profile." + name + "]");
      reader.settings_of(table, project.profiles[name], "[profile." + name + "]");
    });
    reader.compact_targets(root, "libraries", "static", "src", project);
    reader.compact_targets(root, "executables", "executable", "app", project);
    reader.compact_targets(root, "tests", "test", "tests", project);
    reader.proto_targets(project);
    reader.option_targets(project, chosen);
    if (const Value* pack = root.get("pack")) project.pack = reader.pack_of(*pack);
    if (const Value* package = root.get("package")) project.package = reader.package_of(*package, project);
    // A file that names no target takes them from the folders, as a folder with no file at all does.
    if (project.targets.empty() && project.includes.empty() && root.get("target") == nullptr && root.get("programs") == nullptr && root.get("libraries") == nullptr &&
        root.get("executables") == nullptr && root.get("tests") == nullptr &&
        (pluss_cli::layout::has_sources(project.root / "src") || pluss_cli::layout::has_sources(project.root / "lib"))) {
      const Value found = TomlReader(pluss_cli::layout::describe(project.root, project.name), reader.name_).read();
      reader.each(found, "target", [&](const std::string& name, const Value& table) { project.targets.push_back(reader.target_of(name, table)); });
      if (const Value* all = found.get("all")) {
        std::vector<std::string> folders;
        reader.list_into(*all, "include", folders);
        for (const auto& folder : folders) {
          if (std::find(project.all.include.begin(), project.all.include.end(), folder) == project.all.include.end()) project.all.include.push_back(folder);
        }
      }
    }
    // include/ is the project's headers, however the file names its targets: one entry reaches every folder below it.
    std::error_code no_folder;
    if (fs::is_directory(project.root / "include", no_folder) &&
        std::find(project.all.include.begin(), project.all.include.end(), "include") == project.all.include.end()) {
      project.all.include.push_back("include");
    }
    if (project.targets.empty() && project.includes.empty()) {
      throw Mistake{reader.name_ + ": the project has no [target.<name>] or [programs.<name>], and no source files in src/ or lib/ to make them from"};
    }
    for (Target& target : project.targets) {
      for (const auto& dep : everywhere) {
        if (dep != target.name && std::find(target.deps.begin(), target.deps.end(), dep) == target.deps.end()) target.deps.push_back(dep);
      }
    }
    reader.default_prefix(project);
    reader.include_files(project, chosen, depth);
    reader.import_sources(project, depth);
    reader.check(project);
    return project;
  }

  // The files the targets build, and the patterns they leave out; the folders of the tests among them go to `folders` when it is given.
  static void listed_files(const Project& project, std::set<std::string>& listed, std::set<std::string>& excluded, std::set<std::string>* folders) {
    std::map<std::string, std::vector<std::string>> found;  // a pattern is walked once, however many targets use it
    for (const Target& target : project.targets) {
      for (const auto& pattern : target.sources) {
        std::vector<std::string> named{pattern};
        if (pattern.find_first_of("*?") != std::string::npos) {
          auto at = found.find(pattern);
          if (at == found.end()) at = found.emplace(pattern, files_matching(project.root, pattern)).first;
          named = at->second;
        }
        for (const auto& file : named) {
          listed.insert(file);
          if (folders != nullptr && target.type == "test") folders->insert(fs::path(file).parent_path().generic_string());
        }
      }
      excluded.insert(target.exclude.begin(), target.exclude.end());
    }
  }

  // Files that look like tests, lie in a folder a test comes from, and belong to no target: nothing builds them.
  static std::vector<std::string> unlisted_tests(const Project& project) {
    std::set<std::string> folders, listed, excluded;
    listed_files(project, listed, excluded, &folders);
    std::vector<std::string> out;
    for (const auto& folder : folders) {
      std::error_code ec;
      for (fs::directory_iterator it(folder.empty() ? project.root : project.root / folder, ec), end; !ec && it != end; it.increment(ec)) {
        const fs::path name = it->path().filename();
        const std::string stem = name.stem().string(), file = folder.empty() ? name.string() : folder + "/" + name.string();
        const auto ends = [&](const std::string& end_of) {
          return stem.size() >= end_of.size() && stem.compare(stem.size() - end_of.size(), end_of.size(), end_of) == 0;
        };
        if (name.extension() != ".cpp" || (stem.rfind("test_", 0) != 0 && !ends("_test") && !ends("_tests"))) continue;
        if (listed.count(file) != 0 || std::any_of(excluded.begin(), excluded.end(), [&](const std::string& e) { return matches(e, file); })) continue;
        if (std::any_of(project.unlisted_ok.begin(), project.unlisted_ok.end(), [&](const std::string& e) { return matches(e, file); })) continue;
        out.push_back(file);
      }
    }
    std::sort(out.begin(), out.end());
    return out;
  }

  // Source files in a folder called examples, test or tests, below the project, that no target builds: they are written but nothing compiles them.
  static std::vector<std::string> unlisted_sources(const Project& project) {
    std::set<std::string> listed, excluded;
    listed_files(project, listed, excluded, nullptr);
    std::vector<std::string> out;
    std::error_code ec;
    for (fs::recursive_directory_iterator it(project.root, fs::directory_options::skip_permission_denied, ec), end; !ec && it != end; it.increment(ec)) {
      const std::string leaf = it->path().filename().string();
      if (it->is_directory(ec)) {
        if (leaf == ".git" || leaf == "ExLibs" || leaf == "third_party" || leaf == "node_modules" || leaf == "_build" || leaf.rfind("build", 0) == 0) it.disable_recursion_pending();
        continue;
      }
      if (it->path().extension() != ".cpp") continue;
      const std::string file = it->path().lexically_relative(project.root).generic_string();
      const bool wanted = ("/" + file).find("/examples/") != std::string::npos || ("/" + file).find("/test/") != std::string::npos || ("/" + file).find("/tests/") != std::string::npos;
      if (!wanted || listed.count(file) != 0 || std::any_of(project.unlisted_ok.begin(), project.unlisted_ok.end(), [&](const std::string& e) { return matches(e, file); }) || std::any_of(excluded.begin(), excluded.end(), [&](const std::string& e) { return matches(e, file); })) continue;
      out.push_back(file);
    }
    std::sort(out.begin(), out.end());
    return out;
  }

  // The [platform.<name>] tables, read before the rest: the system one builds for decides what the file means.
  // [project] compiler, read before the rest of the file: the compiler has to be known before anything is probed with it.
  static std::string compiler_of(const fs::path& file, const std::string& text) {
    ProjectReader reader;
    reader.name_ = file.filename().string();
    const Value root = TomlReader(text, reader.name_).read();
    const Value* head = root.get("project");
    return head != nullptr ? reader.string_of(*head, "compiler", "") : std::string();
  }

  static std::map<std::string, Platform> platforms(const fs::path& file, const std::string& text) {
    ProjectReader reader;
    reader.name_ = file.filename().string();
    const Value root = TomlReader(text, reader.name_).read();
    std::map<std::string, Platform> out;
    reader.each(root, "platform", [&](const std::string& name, const Value& table) {
      const std::string where = "[platform." + name + "]";
      reader.only(table, {"system", "compiler", "c-compiler", "archiver", "target", "sysroot", "flags", "link", "runner"}, where);
      Platform platform;
      platform.system = reader.string_of(table, "system", "");
      if (platform.system != "linux" && platform.system != "macos") reader.fail(table, where + ": 'system' is \"linux\" or \"macos\"");
      platform.compiler = reader.string_of(table, "compiler", "");
      platform.c_compiler = reader.string_of(table, "c-compiler", "");
      platform.archiver = reader.string_of(table, "archiver", "");
      platform.target = reader.string_of(table, "target", "");
      platform.sysroot = reader.string_of(table, "sysroot", "");
      reader.list_into(table, "flags", platform.flags);
      reader.list_into(table, "link", platform.link);
      reader.list_into(table, "runner", platform.runner);
      out[name] = std::move(platform);
    });
    return out;
  }

 private:
  [[noreturn]] void fail(const Value& at, const std::string& what) const { throw Mistake{name_ + ":" + std::to_string(at.line) + ": " + what}; }

  std::set<std::string> setting_keys(std::set<std::string> more) const {
    for (const char* key : {"include", "public-include", "define", "public-define", "flags", "public-flags", "objcxx-flags", "cuda-flags", "link", "public-link"}) {
      more.insert(key);
    }
    return sectioned(std::move(more));
  }

  std::set<std::string> sectioned(std::set<std::string> keys) const {
    keys.insert(sections_.begin(), sections_.end());
    return keys;
  }

  void options_of(const Value& root, const std::map<std::string, bool>& chosen, Project& project) {
    sections_ = {"macos", "linux", "windows"};
    here_ = {platform_};
    const std::set<std::string> taken = setting_keys({"type", "sources", "exclude", "each", "mains", "name", "deps", "needs", "args", "cwd", "standard", "pch",
                                                      "default", "timeout", "expect-fail", "serial", "header", "code", "path", "git", "rev", "url", "sha256", "framework", "pkg-config", "version", "targets", "rename", "templates", "files"});
    each(root, "option", [&](const std::string& option, const Value& table) {
      const std::string where = "[option." + option + "]";
      only(table, {"default"}, where);
      if (taken.count(option) != 0 || option.rfind("no-", 0) == 0) fail(table, where + ": the name is already a key of the project file; pick another");
      std::vector<std::string> on;
      list_into(table, "default", on);
      const auto said = chosen.find(option);
      project.options[option] = said != chosen.end() ? said->second : std::find(on.begin(), on.end(), platform_) != on.end();
    });
    each(root, "check", [&](const std::string& name, const Value& table) {
      const std::string where = "[check." + name + "]";
      only(table, {"header", "code", "flags", "include", "link"}, where);
      if (taken.count(name) != 0 || project.options.count(name) != 0 || name.rfind("no-", 0) == 0) {
        fail(table, where + ": the name is already an option or a key of the project file; pick another");
      }
      const auto said = chosen.find(name);
      project.options[name] = said != chosen.end() ? said->second : probe_of(table, name, where);
    });
    if (const Value* targets = root.get("target")) {  // an option a target names is an option, off unless it is said to be on
      for (const auto& [name, table] : targets->entries) {
        const Value* named = table->kind == Value::Kind::table ? table->get("option") : nullptr;
        if (named != nullptr && named->kind == Value::Kind::string && project.options.count(named->text) == 0) {
          const auto said = chosen.find(named->text);
          project.options[named->text] = said != chosen.end() && said->second;
        }
      }
    }
    for (const auto& [option, value] : chosen) {
      if (project.options.count(option) == 0) throw Mistake{name_ + ": there is no [option." + option + "] to turn " + (value ? "on" : "off")};
    }
    for (const auto& [option, value] : project.options) {
      sections_.insert(sections_.end(), {option, "no-" + option});
      here_.push_back(value ? option : "no-" + option);
    }
  }

  bool probe_of(const Value& table, const std::string& name, const std::string& where) const {
    Check check;
    check.name = name;
    std::vector<std::string> headers, include;
    if (const Value* one = table.get("header"); one != nullptr && one->kind == Value::Kind::string) headers.push_back(one->text);
    else list_into(table, "header", headers);
    for (const auto& header : headers) check.code += "#include <" + header + ">\n";
    const std::string code = string_of(table, "code", "");
    if (headers.empty() && code.empty()) fail(table, where + " needs 'header' or 'code'");
    check.code += code + "\n";
    list_into(table, "flags", check.flags);
    list_into(table, "link", check.link);
    list_into(table, "include", include);
    for (const auto& folder : include) check.flags.push_back("-I" + (root_ / folder).lexically_normal().string());
    if (!check.link.empty() && check.code.find("main") == std::string::npos) check.code += "int main() {}\n";
    return machine_->probe && machine_->probe(check);
  }

  // [libraries], [executables] and [tests]: a target for each name, its source the file of that name in `folder`, its dependencies
  // the list written after it. `folder` and `extension` are the only words that are not names.
  void compact_targets(const Value& root, const std::string& group, const std::string& type, const std::string& fallback, Project& project) const {
    const Value* table = root.get(group);
    if (table == nullptr) return;
    if (table->kind != Value::Kind::table) fail(*table, "[" + group + "] is a table: name = [\"dependencies\"]");
    std::string folder = fallback, extension = ".cpp";
    for (const auto& [key, value] : table->entries) {
      if (key == "folder" || key == "extension") {
        if (value->kind != Value::Kind::string) fail(*value, "[" + group + "] '" + key + "' is a string");
        (key == "folder" ? folder : extension) = value->text;
      }
    }
    for (const auto& [key, value] : table->entries) {
      if (key == "folder" || key == "extension") continue;
      if (value->kind != Value::Kind::array) fail(*value, "[" + group + "] " + key + " is a list of what it depends on, as in " + key + " = [\"core\"]");
      Target target;
      target.name = key;
      target.type = type;
      target.line = value->line;
      for (const auto& item : value->items) {
        if (item.kind != Value::Kind::string) fail(item, "[" + group + "] " + key + ": a dependency is a string");
        target.deps.push_back(item.text);
      }
      target.sources.push_back((folder.empty() ? "" : folder + "/") + key + extension);
      project.targets.push_back(std::move(target));
    }
  }

  // A target with `proto` is built with the C++ protoc writes for those files: a generator makes it, and the target compiles it.
  void proto_targets(Project& project) const {
    for (Target& target : project.targets) {
      if (target.proto.empty()) continue;
      Generator generator;
      generator.name = target.name + "_proto";
      generator.line = target.line;
      generator.command = {"${env:PROTOC:-protoc}"};
      std::set<std::string> folders;
      for (const auto& file : target.proto) {
        const fs::path path(file);
        folders.insert(path.has_parent_path() ? path.parent_path().generic_string() : ".");
      }
      for (const auto& folder : folders) generator.command.push_back("--proto_path=" + folder);
      generator.command.push_back("--cpp_out=${gen}");
      for (const auto& file : target.proto) {
        generator.command.push_back(file);
        generator.inputs.push_back(file);
        const std::string stem = fs::path(file).stem().string();
        generator.outputs.push_back(stem + ".pb.cc");
        generator.outputs.push_back(stem + ".pb.h");
        target.sources.push_back("${gen}/" + stem + ".pb.cc");
      }
      target.needs.push_back(generator.name);
      target.settings.public_include.push_back("${gen}");
      if (std::find(target.deps.begin(), target.deps.end(), "protobuf") == target.deps.end()) target.deps.push_back("protobuf");
      project.generators.push_back(std::move(generator));
    }
  }

  // A target with `option` is built only when that option is on; the option is off unless it is said to be on.
  void option_targets(Project& project, const std::map<std::string, bool>& chosen) const {
    for (Target& target : project.targets) {
      if (target.option.empty()) continue;
      if (project.options.count(target.option) == 0) {
        const auto said = chosen.find(target.option);
        project.options[target.option] = said != chosen.end() && said->second;
      }
      target.by_default = project.options[target.option];
    }
  }

  // [project] prefix: a name in `deps` that is no target and no dependency is a library installed in that folder.
  void default_prefix(Project& project) const {
    if (project.prefix.empty()) {  // the file names no folder: PLUSS_PREFIX does
      const char* named = std::getenv("PLUSS_PREFIX");
      if (named != nullptr) project.prefix = named;
    }
    if (project.prefix.empty() || part_) return;
    std::set<std::string> known{"pluss", "cuda", "cudnn"};
    for (const auto& target : project.targets) known.insert(target.name);
    for (const auto& dependency : project.dependencies) known.insert(dependency.name);
    std::string text;
    std::set<std::string> added;
    for (const auto& target : project.targets) {
      for (const auto& dep : target.deps) {
        if (known.count(dep) != 0 || added.count(dep) != 0) continue;
        added.insert(dep);
        std::string quoted;
        for (const char c : project.prefix) quoted += (c == '"' || c == '\\' ? std::string("\\") : std::string()) + c;
        text += "[dependency." + dep + "]\nprefix = \"" + quoted + "\"\n";
      }
    }
    if (text.empty()) return;
    const Value made = TomlReader(text, name_).read();
    each(made, "dependency", [&](const std::string& name, const Value& table) { project.dependencies.push_back(dependency_of(name, table)); });
  }

  // ---- source taken from elsewhere

  static std::string put_in(std::string text, const std::string& root) {
    for (std::size_t at = text.find("${project}"); at != std::string::npos; at = text.find("${project}", at + root.size())) {
      text.replace(at, 10, root);
    }
    return text;
  }

  // A folder as that project wrote it, made to mean the same from anywhere.
  static std::string folder_from(const std::string& text, const fs::path& root) {
    const std::string put = put_in(text, root.generic_string());
    if (put.rfind("${", 0) == 0 || fs::path(put).is_absolute()) return put;
    return (root / put).lexically_normal().generic_string();
  }

  static Settings settings_from(const Settings& in, const fs::path& root) {
    Settings out = in;
    for (auto* list : {&out.include, &out.public_include}) {
      for (auto& item : *list) item = folder_from(item, root);
    }
    for (auto* list : {&out.define, &out.public_define, &out.flags, &out.public_flags, &out.objcxx_flags, &out.cuda_flags, &out.link, &out.public_link}) {
      for (auto& item : *list) item = put_in(item, root.generic_string());
    }
    return out;
  }

  static void append(Settings& to, const Settings& from) {
    const auto add = [](std::vector<std::string>& list, const std::vector<std::string>& more) { list.insert(list.end(), more.begin(), more.end()); };
    add(to.include, from.include);
    add(to.public_include, from.public_include);
    add(to.define, from.define);
    add(to.public_define, from.public_define);
    add(to.flags, from.flags);
    add(to.public_flags, from.public_flags);
    add(to.objcxx_flags, from.objcxx_flags);
    add(to.cuda_flags, from.cuda_flags);
    add(to.link, from.link);
    add(to.public_link, from.public_link);
  }

  // The source files a target of another project names, each as a whole path.
  static std::vector<std::string> files_from(const fs::path& root, const std::vector<std::string>& patterns, const std::vector<std::string>& excluded) {
    std::vector<std::string> out;
    for (const auto& pattern : patterns) {
      for (const auto& file : files_matching(root, pattern)) {
        if (std::any_of(excluded.begin(), excluded.end(), [&](const std::string& e) { return matches(e, file); })) continue;
        out.push_back((root / file).lexically_normal().generic_string());
      }
    }
    return out;
  }

  // [project] include: each folder named (a pattern such as "libs/*" names many) holds a plussmap.toml that describes its own
  // targets, with paths written from its own folder. They join this project: a library's folder, its sources and its
  // include/ travel with it, and what the file's [all] gives its targets stays with them. A name used twice is refused, with
  // both files.
  void include_files(Project& project, const std::map<std::string, bool>& chosen, int depth) const {
    if (project.includes.empty()) return;
    if (depth >= 16) throw Mistake{name_ + ": project files include one another more than 16 deep; do they go round in a circle?"};
    std::vector<fs::path> files;
    for (const auto& entry : project.includes) {
      const bool is_file = entry.size() > 5 && entry.compare(entry.size() - 5, 5, ".toml") == 0;
      const std::string pattern = is_file ? entry : (entry.empty() || entry.back() == '/' ? entry : entry + "/") + "plussmap.toml";
      std::vector<std::string> found = files_matching(project.root, pattern);
      std::sort(found.begin(), found.end());
      if (found.empty()) throw Mistake{name_ + ": [project] include '" + entry + "' names no plussmap.toml"};
      for (const auto& file : found) files.push_back((project.root / file).lexically_normal());
    }
    std::map<std::string, fs::path> made_by;  // target or dependency name -> the file that made it
    for (const auto& target : project.targets) made_by[target.name] = project.file;
    for (const auto& dependency : project.dependencies) made_by[dependency.name] = project.file;
    const auto shown = [&](const fs::path& file) { return fs::relative(file, project.root).generic_string(); };
    std::set<std::string> seen;
    for (const fs::path& file : files) {
      if (!seen.insert(file.generic_string()).second) continue;
      std::ifstream in(file, std::ios::binary);
      const std::string text((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
      Project other;
      try {
        other = read(file, text, platform_, chosen, *machine_, depth + 1, true);
      } catch (const Mistake& mistake) {
        throw Mistake{shown(file) + " (included by " + name_ + "): " + mistake.what};
      }
      if (!other.generators.empty()) throw Mistake{shown(file) + ": [generate] belongs in the project's own plussmap.toml, not in an included one"};
      const auto claim = [&](const std::string& name, const char* kind) {
        const auto [at, fresh] = made_by.emplace(name, file);
        if (!fresh) {
          throw Mistake{std::string("two ") + kind + " are called '" + name + "': one in " + shown(at->second.empty() ? project.file : at->second) + " and one in " + shown(file) +
                        ". Give one of them another name"};
        }
      };
      for (const Dependency& theirs : other.dependencies) {
        claim(theirs.name, "dependencies");
        Dependency copy = theirs;
        copy.settings = settings_from(theirs.settings, other.root);
        if (!copy.prefix.empty() && copy.prefix.rfind("${", 0) != 0) copy.prefix = folder_from(copy.prefix, other.root);
        project.dependencies.push_back(std::move(copy));
      }
      for (const Target& theirs : other.targets) {
        claim(theirs.name, "targets");
        if (!theirs.needs.empty()) throw Mistake{shown(file) + ": target '" + theirs.name + "' has a generated file, which is not supported in an included file"};
        Target copy = theirs;
        copy.sources = files_from(other.root, theirs.sources, theirs.exclude);
        copy.exclude.clear();
        copy.settings = settings_from(theirs.settings, other.root);
        Settings all = settings_from(other.all, other.root);
        if (theirs.type == "static" || theirs.type == "shared") {
          // Its headers reach whatever uses the library, as the include/ of a library does in any layout.
          copy.settings.public_include.insert(copy.settings.public_include.end(), all.include.begin(), all.include.end());
          all.include.clear();
        }
        append(copy.settings, all);
        if (!copy.cwd.empty()) copy.cwd = folder_from(copy.cwd, other.root);
        if (!copy.pch.empty() && copy.pch != "none" && copy.pch != "pluss") copy.pch = folder_from(copy.pch, other.root);
        if (copy.standard.empty()) copy.standard = other.standard;
        project.targets.push_back(std::move(copy));
      }
      for (const auto& pattern : other.empty_patterns) project.empty_patterns.push_back(shown(file) + ": " + pattern);
      for (const auto& pattern : other.unlisted_ok) project.unlisted_ok.push_back((fs::relative(other.root, project.root) / pattern).generic_string());
    }
    if (project.targets.empty()) throw Mistake{name_ + ": the included files have no [target.<name>] or [programs.<name>]"};
  }

  // Replaces each dependency that is source with targets of this project: its own libraries, when it has a plussmap.toml
  // (named <dependency>.<library>), or one library of the sources the dependency names.
  void import_sources(Project& project, int depth) const {
    std::map<std::string, std::vector<std::string>> stands_for;  // "x" in deps: these
    std::vector<Dependency> kept;
    std::vector<Target> added;
    for (const Dependency& dependency : project.dependencies) {
      if (!dependency.from_source()) {
        kept.push_back(dependency);
        continue;
      }
      const std::string at = name_ + ":" + std::to_string(dependency.line) + ": [dependency." + dependency.name + "]";
      if (depth >= 16) throw Mistake{at + ": projects use one another more than 16 deep; do they go round in a circle?"};
      fs::path folder;
      if (!dependency.path.empty()) {
        folder = (root_ / dependency.path).lexically_normal();
      } else {
        if (!machine_->fetch) throw Mistake{at + " has to be downloaded, which this command does not do; run pluss build first"};
        folder = machine_->fetch(dependency);
      }
      std::error_code ec;
      if (!fs::is_directory(folder, ec)) throw Mistake{at + ": there is no folder " + folder.string()};
      folder = fs::weakly_canonical(folder, ec);
      const fs::path file = folder / "plussmap.toml";
      if (dependency.sources.empty() && fs::is_regular_file(file, ec)) {
        std::ifstream in(file, std::ios::binary);
        const std::string text((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
        const Project other = read(file, text, platform_, {}, *machine_, depth + 1);
        const auto renamed = [&](const std::string& name) {
          return other.target(name) != nullptr || other.dependency(name) != nullptr ? dependency.name + "." + name : name;
        };
        for (const Dependency& theirs : other.dependencies) {
          Dependency copy = theirs;
          copy.name = dependency.name + "." + theirs.name;
          copy.settings = settings_from(theirs.settings, other.root);
          kept.push_back(std::move(copy));
        }
        for (const Target& theirs : other.targets) {
          if (theirs.type != "static" && theirs.type != "shared") continue;
          if (!theirs.needs.empty()) throw Mistake{at + ": its library '" + theirs.name + "' has a generated file, which is not supported from another project"};
          Target copy = theirs;
          copy.name = dependency.name + "." + theirs.name;
          copy.line = dependency.line;
          copy.sources = files_from(other.root, theirs.sources, theirs.exclude);
          copy.exclude.clear();
          copy.settings = settings_from(theirs.settings, other.root);
          Settings all = settings_from(other.all, other.root);
          // What that project gives every target of its own reaches its users too, as far as headers go.
          copy.settings.public_include.insert(copy.settings.public_include.end(), all.include.begin(), all.include.end());
          all.include.clear();
          append(copy.settings, all);
          if (copy.standard.empty()) copy.standard = other.standard;
          if (!copy.pch.empty() && copy.pch != "none") copy.pch = folder_from(copy.pch, other.root);
          for (auto& dep : copy.deps) dep = renamed(dep);
          if (theirs.by_default) stands_for[dependency.name].push_back(copy.name);
          copy.by_default = false;  // built when something here depends on it
          added.push_back(std::move(copy));
        }
        if (stands_for[dependency.name].empty()) throw Mistake{at + ": " + file.string() + " has no library to use"};
      } else if (!dependency.sources.empty()) {
        Target target;
        target.name = dependency.name;
        target.type = "static";
        target.line = dependency.line;
        target.pch = "none";
        target.has_pch_key = true;
        target.by_default = false;
        target.sources = files_from(folder, dependency.sources, {});
        if (target.sources.empty()) throw Mistake{at + ": no file in " + folder.string() + " matches 'sources'"};
        target.settings = settings_from(dependency.settings, folder);
        added.push_back(std::move(target));
      } else {
        // Headers only: nothing to compile.
        Dependency headers = dependency;
        headers.settings = settings_from(dependency.settings, folder);
        if (headers.settings.public_include.empty()) {
          headers.settings.public_include.push_back(fs::is_directory(folder / "include", ec) ? (folder / "include").generic_string() : folder.generic_string());
        }
        kept.push_back(std::move(headers));
      }
    }
    project.dependencies = std::move(kept);
    for (auto& target : added) {
      for (const auto& present : project.targets) {
        if (present.name == target.name) throw Mistake{name_ + ": two targets are called '" + target.name + "'"};
        if (!present.sources.empty() && present.sources == target.sources && target.sources.front().find('*') == std::string::npos) {
          throw Mistake{name_ + ": '" + present.name + "' and '" + target.name + "' are the same source taken twice; name it once"};
        }
      }
      project.targets.push_back(std::move(target));
    }
    for (auto& target : project.targets) {
      std::vector<std::string> deps;
      for (const auto& dep : target.deps) {
        const auto found = stands_for.find(dep);
        if (found == stands_for.end()) deps.push_back(dep);
        else deps.insert(deps.end(), found->second.begin(), found->second.end());
      }
      target.deps = std::move(deps);
    }
  }

  void only(const Value& table, const std::set<std::string>& known, const std::string& where) const {
    if (table.kind != Value::Kind::table) fail(table, where + " must be a table");
    for (const auto& [key, value] : table.entries) {
      if (known.count(key) == 0) {
        std::string list;
        for (const auto& k : known) list += (list.empty() ? "" : ", ") + k;
        fail(*value, "unknown key '" + key + "' in " + where + " (it takes: " + list + "; a newer pluss may know it: pluss update)");
      }
    }
  }

  // Whether version `have` comes before `needed`, both "major.minor.patch" (parts left out are 0).
  static bool older(const std::string& have, const std::string& needed, const ProjectReader& reader, const Value& where) {
    const auto parts = [](const std::string& text, int (&out)[3]) {
      std::size_t at = 0;
      for (int i = 0; i < 3 && at < text.size(); ++i) {
        const std::size_t digits = text.find_first_not_of("0123456789", at);
        if (digits == at) return false;
        out[i] = std::stoi(text.substr(at, digits - at));
        if (digits == std::string::npos) return true;
        if (text[digits] != '.') return i == 2;  // a suffix such as the "a" of 0.0.7a
        at = digits + 1;
      }
      return !text.empty() && at >= text.size() && text.back() != '.';
    };
    int mine[3] = {0, 0, 0}, wanted[3] = {0, 0, 0};
    if (!parts(needed, wanted)) reader.fail(where, "'requires' is a pluss version such as \"0.0.7\"");
    parts(have, mine);
    return std::lexicographical_compare(mine, mine + 3, wanted, wanted + 3);
  }

  template <class F>
  void each(const Value& root, const std::string& group, F&& take) const {
    const Value* tables = root.get(group);
    if (tables == nullptr) return;
    for (const auto& [name, table] : tables->entries) {
      if (table->kind != Value::Kind::table) fail(*table, "[" + group + "." + name + "] must be a table");
      take(name, *table);
    }
  }

  std::string string_of(const Value& table, const std::string& key, std::string otherwise) const {
    const Value* value = table.get(key);
    if (value == nullptr) return otherwise;
    if (value->kind != Value::Kind::string) fail(*value, "'" + key + "' must be a \"string\"");
    return value->text;
  }

  std::string standard_of(const Value& table, std::string otherwise) const {
    const Value* value = table.get("standard");
    if (value == nullptr) return otherwise;
    if (value->kind == Value::Kind::integer) return "c++" + std::to_string(value->number);
    if (value->kind == Value::Kind::string) return value->text;
    fail(*value, "'standard' is a number such as 20, or a string such as \"gnu++20\"");
  }

  void list_into(const Value& table, const std::string& key, std::vector<std::string>& out) const {
    const auto take = [&](const Value& holder) {
      const Value* value = holder.get(key);
      if (value == nullptr) return;
      if (value->kind != Value::Kind::array) fail(*value, "'" + key + "' must be a list: [\"...\"]");
      for (const auto& item : value->items) {
        if (item.kind != Value::Kind::string) fail(item, "'" + key + "' is a list of strings");
        out.push_back(item.text);
      }
    };
    take(table);
    for (const auto& section : here_) {
      if (const Value* here = table.get(section)) take(*here);
    }
  }

  void settings_of(const Value& table, Settings& out, const std::string&) const {
    list_into(table, "include", out.include);
    list_into(table, "public-include", out.public_include);
    list_into(table, "define", out.define);
    list_into(table, "public-define", out.public_define);
    list_into(table, "flags", out.flags);
    list_into(table, "public-flags", out.public_flags);
    list_into(table, "objcxx-flags", out.objcxx_flags);
    list_into(table, "cuda-flags", out.cuda_flags);
    list_into(table, "link", out.link);
    list_into(table, "public-link", out.public_link);
  }

  void check_platform_tables(const Value& table, const std::set<std::string>& known, const std::string& where) const {
    for (const auto& name : sections_) {
      if (const Value* section = table.get(name)) {
        std::set<std::string> inner = known;
        for (const auto& other : sections_) inner.erase(other);
        only(*section, inner, where + "." + name);
      }
    }
  }

  Target target_of(const std::string& name, const Value& table) const {
    const std::string where = "[target." + name + "]";
    const auto known = setting_keys({"type", "sources", "exclude", "deps", "needs", "args", "cwd", "standard", "pch", "default", "timeout", "expect-fail", "serial", "proto", "option"});
    only(table, known, where);
    check_platform_tables(table, known, "target." + name);
    Target target;
    target.name = name;
    target.line = table.line;
    target.type = string_of(table, "type", "executable");
    if (target.type != "executable" && target.type != "static" && target.type != "shared" && target.type != "module" && target.type != "test") {
      fail(table, where + ": type is \"executable\", \"static\", \"shared\", \"module\" or \"test\"");
    }
    common_of(table, target, where);
    list_into(table, "sources", target.sources);
    list_into(table, "exclude", target.exclude);
    list_into(table, "proto", target.proto);
    target.option = string_of(table, "option", "");
    if (target.sources.empty() && target.proto.empty()) fail(table, where + " has no sources");
    return target;
  }

  // What a [target] and each program of a [programs] group take alike.
  void common_of(const Value& table, Target& target, const std::string& where) const {
    target.standard = standard_of(table, "");
    target.has_pch_key = table.get("pch") != nullptr;
    target.pch = string_of(table, "pch", "");
    target.cwd = string_of(table, "cwd", "");
    list_into(table, "deps", target.deps);
    list_into(table, "needs", target.needs);
    list_into(table, "args", target.args);
    settings_of(table, target.settings, where);
    if (const Value* value = table.get("default")) {
      if (value->kind != Value::Kind::boolean) fail(*value, "'default' is true or false");
      target.by_default = value->flag;
    }
    for (const auto& section : here_) {  // [target.x.option] default = true: a target an option switches on (or off)
      const Value* here = table.get(section);
      const Value* value = here != nullptr ? here->get("default") : nullptr;
      if (value == nullptr) continue;
      if (value->kind != Value::Kind::boolean) fail(*value, "'default' is true or false");
      target.by_default = value->flag;
    }
    if (const Value* value = table.get("timeout")) {
      if (value->kind != Value::Kind::integer || value->number < 1 || value->number > 86400) fail(*value, "'timeout' is a number of seconds, 1 to 86400");
      target.timeout = value->number;
    }
    if (const Value* value = table.get("expect-fail")) {
      if (value->kind != Value::Kind::boolean) fail(*value, "'expect-fail' is true or false");
      target.expect_fail = value->flag;
    }
    if (const Value* value = table.get("serial")) {
      if (value->kind != Value::Kind::boolean) fail(*value, "'serial' is true or false");
      target.serial = value->flag;
    }
  }

  std::map<std::string, std::string> strings_of(const Value& table, const std::string& key) const {
    std::map<std::string, std::string> out;
    const Value* values = table.get(key);
    if (values == nullptr) return out;
    if (values->kind != Value::Kind::table) fail(*values, "'" + key + "' is a table of strings");
    for (const auto& [name, value] : values->entries) {
      if (value->kind != Value::Kind::string) fail(*value, "'" + name + "' must be a \"string\"");
      out[name] = value->text;
    }
    return out;
  }

  Pack pack_of(const Value& table) const {
    only(table, {"name", "url", "sha256"}, "[pack]");
    Pack pack;
    pack.name = string_of(table, "name", "");
    pack.url = string_of(table, "url", "");
    pack.sha256 = strings_of(table, "sha256");
    if (pack.name.empty() || pack.url.empty()) fail(table, "[pack] needs 'name' and 'url'");
    if (pack.url.rfind("https://", 0) != 0 && pack.url.rfind("file://", 0) != 0) fail(table, "[pack]: the url must start with https://");
    return pack;
  }

  Package package_of(const Value& table, const Project& project) const {
    only(table, sectioned({"name", "version", "targets", "include", "rename", "templates", "files"}), "[package]");
    Package package;
    package.name = string_of(table, "name", project.name);
    package.version = string_of(table, "version", "0.0.0");
    list_into(table, "targets", package.targets);
    list_into(table, "include", package.include);
    package.rename = strings_of(table, "rename");
    package.templates = strings_of(table, "templates");
    const auto files = [&](const Value& holder) {
      const Value* values = holder.get("files");
      if (values == nullptr) return;
      if (values->kind != Value::Kind::table) fail(*values, "'files' is a table: \"folder\" = [\"patterns\"]");
      for (const auto& [folder, list] : values->entries) {
        if (list->kind != Value::Kind::array) fail(*list, "'" + folder + "' must be a list of file patterns");
        std::vector<std::string> patterns;
        for (const auto& item : list->items) {
          if (item.kind != Value::Kind::string) fail(item, "a file pattern is a string");
          patterns.push_back(item.text);
        }
        package.files.emplace_back(folder, std::move(patterns));
      }
    };
    files(table);
    for (const auto& section : here_) {
      if (const Value* here = table.get(section)) files(*here);
    }
    for (const auto& name : package.targets) {
      if (project.target(name) == nullptr) fail(table, "[package] ships '" + name + "', which is not a target");
    }
    if (package.targets.empty()) fail(table, "[package] names no 'targets'");
    return package;
  }

  // [programs.<group>]: one program for every source file matching `each`, named by `name`. In the name, {file} is the file's stem, {folder} the
  // name of the folder it lies in, and {path} the whole path below the project without its ending, each '/' written '_', so that no two files share it.
  // A pattern that matches no file adds nothing, so a group may be written before its first file exists.
  void programs_of(const std::string& group, const Value& table, Project& project) const {
    const std::string where = "[programs." + group + "]";
    const auto known = setting_keys({"type", "each", "exclude", "mains", "name", "deps", "needs", "args", "cwd", "standard", "pch", "default", "timeout", "expect-fail", "serial"});
    only(table, known, where);
    check_platform_tables(table, known, "programs." + group);
    Target base;
    base.line = table.line;
    base.type = string_of(table, "type", "executable");
    if (base.type != "executable" && base.type != "test") fail(table, where + ": type is \"executable\" or \"test\"");
    common_of(table, base, where);
    const std::string name = string_of(table, "name", "{file}");
    if (name.find("{file}") == std::string::npos && name.find("{path}") == std::string::npos) {
      fail(table, where + ": 'name' must hold {file} or {path}, so that each program has its own name");
    }
    std::vector<std::string> each_of, excluded;
    list_into(table, "each", each_of);
    list_into(table, "exclude", excluded);
    // mains = true: only a file that defines main() is a program; with no 'each', the sources are src/ when the project has
    // one, else the .cpp files beside plussmap.toml.
    if (each_of.empty()) {
      const Value* flag = table.get("mains");
      if (flag == nullptr || flag->kind != Value::Kind::boolean || !flag->flag) fail(table, where + " has no 'each'; list the files, or write mains = true to take every file with a main()");
      std::error_code ec;
      each_of.push_back(fs::is_directory(project.root / "src", ec) ? "src/**/*.cpp" : "*.cpp");
    }
    // mains = true: only a file that defines main() is a program; the other files the patterns match are compiled once, as a
    // library of the group that every program of it links.
    bool mains = false;
    if (const Value* value = table.get("mains")) {
      if (value->kind != Value::Kind::boolean) fail(*value, "'mains' is true or false");
      mains = value->flag;
    }
    std::vector<std::string> shared;
    std::vector<Target> made;
    for (const auto& pattern : each_of) {
      const std::vector<std::string> found = files_matching(project.root, pattern);
      if (found.empty()) project.empty_patterns.push_back(where + " " + pattern);
      for (const auto& file : found) {
        if (std::any_of(excluded.begin(), excluded.end(), [&](const std::string& e) { return matches(e, file); })) continue;
        if (mains && !pluss_cli::layout::has_main(project.root / file)) { shared.push_back(file); continue; }
        Target target = base;
        const fs::path as_path(file);
        std::string whole = as_path.parent_path().generic_string();
        whole += (whole.empty() ? "" : "/") + as_path.stem().string();
        std::replace(whole.begin(), whole.end(), '/', '_');
        target.name = name;
        for (const auto& [token, value] : {std::pair<std::string, std::string>{"{path}", whole}, {"{folder}", as_path.parent_path().filename().string()}, {"{file}", as_path.stem().string()}}) {
          for (std::size_t at = target.name.find(token); at != std::string::npos; at = target.name.find(token, at + value.size())) target.name.replace(at, token.size(), value);
        }
        target.sources = {file};
        if (project.target(target.name) != nullptr) fail(table, where + ": two targets are called '" + target.name + "'");
        if (mains) made.push_back(std::move(target)); else project.targets.push_back(std::move(target));
      }
    }
    if (!mains) return;
    if (!shared.empty() && !made.empty()) {
      Target library;
      library.line = table.line;
      library.type = "static";
      library.name = group + "_shared";
      if (project.target(library.name) != nullptr) fail(table, where + ": a target is already called '" + library.name + "'");
      library.sources = shared;
      library.deps = base.deps;
      library.settings = base.settings;
      library.standard = base.standard;
      for (auto& target : made) target.deps.push_back(library.name);
      project.targets.push_back(std::move(library));
    }
    for (auto& target : made) project.targets.push_back(std::move(target));
  }

  // The files below the project matching a pattern, as paths from the project's folder, sorted.
  static std::vector<std::string> files_matching(const fs::path& root, const std::string& pattern) {
    std::vector<std::string> found;
    const std::size_t wild = pattern.find_first_of("*?");
    std::error_code ec;
    if (wild == std::string::npos) {
      if (fs::is_regular_file(root / pattern, ec)) found.push_back(pattern);
      return found;
    }
    const std::size_t slash = pattern.rfind('/', wild);
    const fs::path folder = slash == std::string::npos ? root : root / pattern.substr(0, slash);
    const bool deep = pattern.find('/', wild) != std::string::npos || pattern.find("**") != std::string::npos;
    for (fs::recursive_directory_iterator it(folder, fs::directory_options::skip_permission_denied, ec), end; !ec && it != end; it.increment(ec)) {
      if (it->is_directory(ec)) {
        if (!deep || it->path().filename() == ".git") it.disable_recursion_pending();
        continue;
      }
      const std::string file = it->path().lexically_relative(root).generic_string();
      if (matches(pattern, file)) found.push_back(file);
    }
    std::sort(found.begin(), found.end());
    return found;
  }

  Dependency dependency_of(const std::string& name, const Value& table) const {
    const std::string where = "[dependency." + name + "]";
    const std::set<std::string> known = sectioned({"include", "define", "flags", "link", "framework", "pkg-config", "version", "path", "git", "rev", "url", "sha256", "sources", "prefix", "libs", "components", "optional"});
    only(table, known, where);
    check_platform_tables(table, known, "dependency." + name);
    Dependency dependency;
    dependency.name = name;
    dependency.line = table.line;
    dependency.pkg_config = string_of(table, "pkg-config", "");
    dependency.version = string_of(table, "version", "");
    dependency.prefix = string_of(table, "prefix", "");
    list_into(table, "libs", dependency.libs);
    list_into(table, "components", dependency.components);
    if (const Value* optional = table.get("optional")) {
      if (optional->kind != Value::Kind::boolean) fail(*optional, "'optional' is true or false");
      dependency.optional = optional->flag;
    }
    if (!dependency.libs.empty() && dependency.prefix.empty()) fail(table, where + ": 'libs' names libraries inside a 'prefix'; give 'prefix', or write the words in 'link'");
    list_into(table, "include", dependency.settings.public_include);
    list_into(table, "define", dependency.settings.public_define);
    list_into(table, "flags", dependency.settings.public_flags);
    list_into(table, "link", dependency.settings.public_link);
    std::vector<std::string> frameworks;
    list_into(table, "framework", frameworks);
    for (const auto& framework : frameworks) {
      dependency.settings.public_link.push_back("-framework");
      dependency.settings.public_link.push_back(framework);
    }
    if (!dependency.components.empty() && (dependency.prefix.empty() || !dependency.libs.empty())) fail(table, where + ": 'components' names the parts of a library found in a 'prefix'; give 'prefix' and leave out 'libs'");
    if (!dependency.version.empty() && dependency.pkg_config.empty() && dependency.prefix.empty()) fail(table, where + ": 'version' is checked against what pkg-config or the 'prefix' reports; give one of them too");
    dependency.path = string_of(table, "path", "");
    dependency.git = string_of(table, "git", "");
    dependency.rev = string_of(table, "rev", "");
    dependency.url = string_of(table, "url", "");
    dependency.sha256 = string_of(table, "sha256", "");
    list_into(table, "sources", dependency.sources);
    // The name of a source dependency names folders: of its download, and of what is built from it.
    if (dependency.from_source() && (name.empty() || name.front() == '.' ||
                                     name.find_first_not_of("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_.-") != std::string::npos)) {
      fail(table, where + ": the name of a source dependency is letters, digits, '_', '-' and '.'");
    }
    if (static_cast<int>(!dependency.path.empty()) + static_cast<int>(!dependency.git.empty()) + static_cast<int>(!dependency.url.empty()) > 1) {
      fail(table, where + " takes its source from one of 'path', 'git' or 'url'");
    }
    // A download is named exactly, so that the same file builds the same thing later.
    const auto hex = [](const std::string& text, std::size_t length) {
      return text.size() == length && text.find_first_not_of("0123456789abcdef") == std::string::npos;
    };
    const auto allowed = [](const std::string& address) { return address.rfind("https://", 0) == 0 || address.rfind("file://", 0) == 0; };
    if (!dependency.git.empty() && !(allowed(dependency.git) && hex(dependency.rev, 40))) {
      fail(table, where + ": 'git' is an https:// address and 'rev' the whole 40-character commit");
    }
    if (!dependency.url.empty() && !(allowed(dependency.url) && hex(dependency.sha256, 64))) {
      fail(table, where + ": 'url' is an https:// address and 'sha256' the file's 64-character checksum");
    }
    if (!dependency.sources.empty() && !dependency.from_source()) fail(table, where + ": 'sources' goes with 'path', 'git' or 'url'");
    return dependency;
  }

  Generator generator_of(const std::string& name, const Value& table) const {
    const std::string where = "[generate." + name + "]";
    only(table, {"command", "inputs", "outputs", "template", "output", "values"}, where);
    Generator generator;
    generator.name = name;
    generator.line = table.line;
    list_into(table, "command", generator.command);
    list_into(table, "inputs", generator.inputs);
    list_into(table, "outputs", generator.outputs);
    generator.template_file = string_of(table, "template", "");
    if (const std::string output = string_of(table, "output", ""); !output.empty()) generator.outputs.push_back(output);
    if (const Value* values = table.get("values")) {
      if (values->kind != Value::Kind::table) fail(*values, "'values' is a table: { NAME = \"value\" }");
      for (const auto& [key, value] : values->entries) {
        if (value->kind == Value::Kind::string) generator.values[key] = value->text;
        else if (value->kind == Value::Kind::integer) generator.values[key] = std::to_string(value->number);
        else fail(*value, "a template value is a string or a number");
      }
    }
    if (generator.template_file.empty() == generator.command.empty()) fail(table, where + " needs either 'command' or 'template'");
    if (generator.outputs.empty()) fail(table, where + " must name what it makes in 'outputs'");
    return generator;
  }

  void check(const Project& project) const {
    std::set<std::string> names;
    for (const auto& d : project.dependencies) {
      if (d.name == "pluss") throw Mistake{name_ + ":" + std::to_string(d.line) + ": 'pluss' is the PlussII download itself; name the dependency something else"};
      if (d.name == "cuda" || d.name == "cudnn") {
        throw Mistake{name_ + ":" + std::to_string(d.line) + ": '" + d.name + "' is found by pluss itself (deps = [\"" + d.name + "\"]); name the dependency something else"};
      }
      names.insert(d.name);
    }
    std::set<std::string> targets;
    for (const auto& t : project.targets) {
      const std::string at = name_ + ":" + std::to_string(t.line) + ": ";
      if (names.count(t.name) != 0) throw Mistake{at + "'" + t.name + "' is both a target and a dependency"};
      targets.insert(t.name);
    }
    std::set<std::string> generators;
    for (const auto& g : project.generators) generators.insert(g.name);
    for (const auto& t : project.targets) {
      const std::string at = name_ + ":" + std::to_string(t.line) + ": target '" + t.name + "' ";
      for (const auto& dep : t.deps) {
        if (((dep == "pluss" || dep == "cuda" || dep == "cudnn") && targets.count(dep) == 0) || names.count(dep) != 0) continue;
        if (targets.count(dep) == 0 && !part_) throw Mistake{at + "depends on '" + dep + "', which is neither a target nor a dependency"};
        if (project.target(dep) == nullptr) continue;  // an included file names a neighbour's target: checked once they are together
        const std::string type = project.target(dep)->type;
        if (type == "executable" || type == "test") throw Mistake{at + "depends on '" + dep + "', which is a program, not a library"};
      }
      for (const auto& need : t.needs) {
        if (generators.count(need) == 0) throw Mistake{at + "needs '" + need + "', which is not a [generate." + need + "]"};
      }
    }
    // A library must not need itself, however long the way round.
    std::map<std::string, int> state;
    std::vector<std::string> path;
    for (const auto& t : project.targets) cycle(project, t.name, state, path);
  }

  void cycle(const Project& project, const std::string& name, std::map<std::string, int>& state, std::vector<std::string>& path) const {
    const Target* target = project.target(name);
    if (target == nullptr || state[name] == 2) return;
    path.push_back(name);
    if (state[name] == 1) {
      std::string chain;
      bool inside = false;
      for (const auto& step : path) {
        inside = inside || step == name;
        if (inside) chain += (chain.empty() ? "" : " -> ") + step;
      }
      throw Mistake{name_ + ":" + std::to_string(target->line) + ": targets depend on one another in a circle: " + chain};
    }
    state[name] = 1;
    for (const auto& dep : target->deps) cycle(project, dep, state, path);
    state[name] = 2;
    path.pop_back();
  }

  std::string name_, platform_;
  bool part_ = false;  // an included file: it may name targets of its neighbours, which the project that includes it checks
  fs::path root_;
  const Machine* machine_ = nullptr;
  std::vector<std::string> sections_, here_;  // every [x.<section>] the file may hold, and those that apply to this build
};

}  // namespace pluss_cli::project
