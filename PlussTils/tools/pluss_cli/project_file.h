// plussmap.toml: what a project is made of. A reader for the part of TOML a project file needs (tables, strings, numbers,
// booleans, arrays, inline tables) and the checks that turn it into a project, with every mistake named by its line.
#pragma once

#include "project_layout.h"

#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <filesystem>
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
  int line = 0;
};

struct Dependency {
  std::string name, pkg_config, version;
  Settings settings;  // all of it reaches what depends on the dependency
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

// [package]: what `pluss package` puts into a download.
struct Package {
  std::string name, version;
  std::vector<std::string> targets, include;             // what is shipped, and the include folders its users get
  std::map<std::string, std::string> rename, templates;  // program names in bin/; destination = template file
  std::vector<std::pair<std::string, std::vector<std::string>>> files;  // folder in the download = file patterns
};

struct Project {
  std::map<std::string, bool> options;  // [option.<name>]: whether this build has it
  std::optional<Pack> pack;
  std::optional<Package> package;
  fs::path root, file;
  std::string name, standard = "c++20";
  Settings all;  // added to every target
  std::vector<Target> targets;
  std::vector<Dependency> dependencies;
  std::vector<Generator> generators;
  std::map<std::string, Settings> profiles;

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
                      const std::map<std::string, bool>& chosen = {}) {
    ProjectReader reader;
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
    reader.only(root, {"project", "all", "option", "target", "programs", "dependency", "generate", "profile", "pack", "package"}, "the file");
    reader.options_of(root, chosen, project);
    std::vector<std::string> everywhere;  // [project] deps: what every target depends on
    if (const Value* head = root.get("project")) {
      reader.only(*head, {"name", "standard", "deps", "requires"}, "[project]");
      reader.list_into(*head, "deps", everywhere);
      project.name = reader.string_of(*head, "name", "");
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
    if (const Value* pack = root.get("pack")) project.pack = reader.pack_of(*pack);
    if (const Value* package = root.get("package")) project.package = reader.package_of(*package, project);
    // A file that names no target takes them from the folders, as a folder with no file at all does.
    if (project.targets.empty() && root.get("target") == nullptr && root.get("programs") == nullptr &&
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
    if (project.targets.empty()) {
      throw Mistake{reader.name_ + ": the project has no [target.<name>] or [programs.<name>], and no source files in src/ or lib/ to make them from"};
    }
    for (Target& target : project.targets) {
      for (const auto& dep : everywhere) {
        if (dep != target.name && std::find(target.deps.begin(), target.deps.end(), dep) == target.deps.end()) target.deps.push_back(dep);
      }
    }
    reader.check(project);
    return project;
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
    const std::set<std::string> taken = setting_keys({"type", "sources", "exclude", "each", "name", "deps", "needs", "args", "cwd", "standard", "pch",
                                                      "default", "framework", "pkg-config", "version", "targets", "rename", "templates", "files"});
    each(root, "option", [&](const std::string& option, const Value& table) {
      const std::string where = "[option." + option + "]";
      only(table, {"default"}, where);
      if (taken.count(option) != 0 || option.rfind("no-", 0) == 0) fail(table, where + ": the name is already a key of the project file; pick another");
      std::vector<std::string> on;
      list_into(table, "default", on);
      const auto said = chosen.find(option);
      project.options[option] = said != chosen.end() ? said->second : std::find(on.begin(), on.end(), platform_) != on.end();
    });
    for (const auto& [option, value] : chosen) {
      if (project.options.count(option) == 0) throw Mistake{name_ + ": there is no [option." + option + "] to turn " + (value ? "on" : "off")};
    }
    for (const auto& [option, value] : project.options) {
      sections_.insert(sections_.end(), {option, "no-" + option});
      here_.push_back(value ? option : "no-" + option);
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
    const auto known = setting_keys({"type", "sources", "exclude", "deps", "needs", "args", "cwd", "standard", "pch", "default"});
    only(table, known, where);
    check_platform_tables(table, known, "target." + name);
    Target target;
    target.name = name;
    target.line = table.line;
    target.type = string_of(table, "type", "executable");
    if (target.type != "executable" && target.type != "static" && target.type != "shared" && target.type != "test") {
      fail(table, where + ": type is \"executable\", \"static\", \"shared\" or \"test\"");
    }
    common_of(table, target, where);
    list_into(table, "sources", target.sources);
    list_into(table, "exclude", target.exclude);
    if (target.sources.empty()) fail(table, where + " has no sources");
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

  // [programs.<group>]: one program for every source file matching `each`, named by `name` with {file} for the file's stem.
  void programs_of(const std::string& group, const Value& table, Project& project) const {
    const std::string where = "[programs." + group + "]";
    const auto known = setting_keys({"type", "each", "exclude", "name", "deps", "needs", "args", "cwd", "standard", "pch", "default"});
    only(table, known, where);
    check_platform_tables(table, known, "programs." + group);
    Target base;
    base.line = table.line;
    base.type = string_of(table, "type", "executable");
    if (base.type != "executable" && base.type != "test") fail(table, where + ": type is \"executable\" or \"test\"");
    common_of(table, base, where);
    const std::string name = string_of(table, "name", "{file}");
    const std::size_t slot = name.find("{file}");
    if (slot == std::string::npos) fail(table, where + ": 'name' must hold {file}, so that each program has its own name");
    std::vector<std::string> each_of, excluded;
    list_into(table, "each", each_of);
    list_into(table, "exclude", excluded);
    if (each_of.empty()) fail(table, where + " has no 'each'");
    for (const auto& pattern : each_of) {
      std::vector<std::string> found = files_matching(project.root, pattern);
      if (found.empty()) fail(table, where + ": no file matches " + pattern);
      for (const auto& file : found) {
        if (std::any_of(excluded.begin(), excluded.end(), [&](const std::string& e) { return matches(e, file); })) continue;
        Target target = base;
        target.name = name;
        target.name.replace(slot, 6, fs::path(file).stem().string());
        target.sources = {file};
        if (project.target(target.name) != nullptr) fail(table, where + ": two targets are called '" + target.name + "'");
        project.targets.push_back(std::move(target));
      }
    }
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
    const std::set<std::string> known = sectioned({"include", "define", "flags", "link", "framework", "pkg-config", "version"});
    only(table, known, where);
    check_platform_tables(table, known, "dependency." + name);
    Dependency dependency;
    dependency.name = name;
    dependency.line = table.line;
    dependency.pkg_config = string_of(table, "pkg-config", "");
    dependency.version = string_of(table, "version", "");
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
    if (!dependency.version.empty() && dependency.pkg_config.empty()) fail(table, where + ": 'version' is checked with pkg-config; give 'pkg-config' too");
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
        if (targets.count(dep) == 0) throw Mistake{at + "depends on '" + dep + "', which is neither a target nor a dependency"};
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
  std::vector<std::string> sections_, here_;  // every [x.<section>] the file may hold, and those that apply to this build
};

}  // namespace pluss_cli::project
