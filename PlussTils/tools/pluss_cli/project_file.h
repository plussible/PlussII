// pluss.toml: what a project is made of. A reader for the part of TOML a project file needs (tables, strings, numbers,
// booleans, arrays, inline tables) and the checks that turn it into a project, with every mistake named by its line.
#pragma once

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
  std::vector<std::string> include, public_include, define, public_define, flags, public_flags, objcxx_flags, link, public_link;
};

struct Target {
  std::string name, type = "executable", standard, pch, cwd;
  std::vector<std::string> sources, exclude, deps, needs, args;
  Settings settings;
  bool has_pch_key = false;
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

struct Project {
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

class ProjectReader {
 public:
  // `platform` is "macos", "linux" or "windows": a [x.<platform>] table adds to [x] on that system only.
  static Project read(const fs::path& file, const std::string& text, std::string platform) {
    ProjectReader reader;
    reader.name_ = file.filename().string();
    reader.platform_ = std::move(platform);
    const Value root = TomlReader(text, reader.name_).read();
    Project project;
    project.file = file;
    project.root = file.parent_path();
    reader.only(root, {"project", "all", "target", "dependency", "generate", "profile"}, "the file");
    if (const Value* head = root.get("project")) {
      reader.only(*head, {"name", "standard"}, "[project]");
      project.name = reader.string_of(*head, "name", "");
      project.standard = reader.standard_of(*head, project.standard);
    }
    if (project.name.empty()) project.name = project.root.filename().string();
    if (const Value* all = root.get("all")) {
      reader.settings_of(*all, project.all, "[all]");
      reader.only(*all, reader.setting_keys({}), "[all]");
    }
    reader.each(root, "target", [&](const std::string& name, const Value& table) { project.targets.push_back(reader.target_of(name, table)); });
    reader.each(root, "dependency", [&](const std::string& name, const Value& table) { project.dependencies.push_back(reader.dependency_of(name, table)); });
    reader.each(root, "generate", [&](const std::string& name, const Value& table) { project.generators.push_back(reader.generator_of(name, table)); });
    reader.each(root, "profile", [&](const std::string& name, const Value& table) {
      reader.only(table, reader.setting_keys({}), "[profile." + name + "]");
      reader.settings_of(table, project.profiles[name], "[profile." + name + "]");
    });
    if (project.targets.empty()) throw Mistake{reader.name_ + ": the project has no [target.<name>]"};
    reader.check(project);
    return project;
  }

 private:
  [[noreturn]] void fail(const Value& at, const std::string& what) const { throw Mistake{name_ + ":" + std::to_string(at.line) + ": " + what}; }

  std::set<std::string> setting_keys(std::set<std::string> more) const {
    for (const char* key : {"include", "public-include", "define", "public-define", "flags", "public-flags", "objcxx-flags", "link", "public-link",
                            "macos", "linux", "windows"}) {
      more.insert(key);
    }
    return more;
  }

  void only(const Value& table, const std::set<std::string>& known, const std::string& where) const {
    if (table.kind != Value::Kind::table) fail(table, where + " must be a table");
    for (const auto& [key, value] : table.entries) {
      if (known.count(key) == 0) {
        std::string list;
        for (const auto& k : known) list += (list.empty() ? "" : ", ") + k;
        fail(*value, "unknown key '" + key + "' in " + where + " (it takes: " + list + ")");
      }
    }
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
    if (const Value* here = table.get(platform_)) take(*here);
  }

  void settings_of(const Value& table, Settings& out, const std::string&) const {
    list_into(table, "include", out.include);
    list_into(table, "public-include", out.public_include);
    list_into(table, "define", out.define);
    list_into(table, "public-define", out.public_define);
    list_into(table, "flags", out.flags);
    list_into(table, "public-flags", out.public_flags);
    list_into(table, "objcxx-flags", out.objcxx_flags);
    list_into(table, "link", out.link);
    list_into(table, "public-link", out.public_link);
  }

  void check_platform_tables(const Value& table, const std::set<std::string>& known, const std::string& where) const {
    for (const char* name : {"macos", "linux", "windows"}) {
      if (const Value* section = table.get(name)) {
        std::set<std::string> inner = known;
        inner.erase("macos");
        inner.erase("linux");
        inner.erase("windows");
        only(*section, inner, where + "." + name);
      }
    }
  }

  Target target_of(const std::string& name, const Value& table) const {
    const std::string where = "[target." + name + "]";
    const auto known = setting_keys({"type", "sources", "exclude", "deps", "needs", "args", "cwd", "standard", "pch"});
    only(table, known, where);
    check_platform_tables(table, known, "target." + name);
    Target target;
    target.name = name;
    target.line = table.line;
    target.type = string_of(table, "type", "executable");
    if (target.type != "executable" && target.type != "static" && target.type != "shared" && target.type != "test") {
      fail(table, where + ": type is \"executable\", \"static\", \"shared\" or \"test\"");
    }
    target.standard = standard_of(table, "");
    target.has_pch_key = table.get("pch") != nullptr;
    target.pch = string_of(table, "pch", "");
    target.cwd = string_of(table, "cwd", "");
    list_into(table, "sources", target.sources);
    list_into(table, "exclude", target.exclude);
    list_into(table, "deps", target.deps);
    list_into(table, "needs", target.needs);
    list_into(table, "args", target.args);
    settings_of(table, target.settings, where);
    if (target.sources.empty()) fail(table, where + " has no sources");
    return target;
  }

  Dependency dependency_of(const std::string& name, const Value& table) const {
    const std::string where = "[dependency." + name + "]";
    const std::set<std::string> known{"include", "define", "flags", "link", "framework", "pkg-config", "version", "macos", "linux", "windows"};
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
        if ((dep == "pluss" && targets.count(dep) == 0) || names.count(dep) != 0) continue;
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

}  // namespace pluss_cli::project
