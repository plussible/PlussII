// Finding an installed library from the folder it was installed in, with nothing but files read.
//
//   [dependency.fmt]
//   prefix = "/opt/homebrew/opt/fmt"
//
// is all a project writes. This works out what the build needs from what the library installed: its include folders, its
// defines, the libraries to link and where they are. It looks in this order, and stops at the first that gives an answer:
//
//   1. a rule for a library whose own files are scripts, not records (Torch);
//   2. the CMake package records the library installed (lib/cmake/<Name>/*.cmake): the targets it exports, what each one
//      defines, includes and links, and the targets those need in turn. Only the `add_library`, `set_target_properties`,
//      `set_property` and `set` commands are read; nothing is run, and CMake does not have to be installed;
//   3. its pkg-config file (lib/pkgconfig/<name>.pc), again read as text, with the files it requires;
//   4. the folder's own contents: include/ and the libraries in lib/ that carry the name.
//
// Nothing here starts a program, so a build that uses it needs no tool but the compiler.
#pragma once

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <map>
#include <optional>
#include <set>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace pluss_cli::finder {

namespace fs = std::filesystem;

struct Request {
  std::string name;                      // the dependency's name: fmt, nlopt, boost
  fs::path prefix;                       // the folder it is installed in
  std::vector<std::string> components;   // compiled parts of a large library: filesystem, system
  std::vector<fs::path> search;          // other folders to look in for what it needs (CMAKE_PREFIX_PATH is read too)
};

struct Found {
  std::vector<std::string> includes, defines, flags, link;
  std::string version;
  std::string how;                       // which kind of file gave the answer: "CMake package records", "pkg-config", ...
  std::vector<fs::path> files;           // the files read
  std::vector<std::string> notes;        // what could not be worked out, and was left out
  bool header_only = false;              // nothing to link: no library was found
};

struct NotFound : std::runtime_error {
  using std::runtime_error::runtime_error;
};

// ---- small helpers ------------------------------------------------------------------------------------

inline std::string lower(std::string text) {
  for (char& c : text) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
  return text;
}

inline std::string read_file(const fs::path& path) {
  std::ifstream in(path, std::ios::binary);
  return std::string(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
}

inline std::string replace_all(std::string text, const std::string& from, const std::string& to) {
  if (from.empty()) return text;
  for (std::size_t at = text.find(from); at != std::string::npos; at = text.find(from, at + to.size())) text.replace(at, from.size(), to);
  return text;
}

inline std::string trim(const std::string& text) {
  std::size_t a = 0, b = text.size();
  while (a < b && std::isspace(static_cast<unsigned char>(text[a]))) ++a;
  while (b > a && std::isspace(static_cast<unsigned char>(text[b - 1]))) --b;
  return text.substr(a, b - a);
}

inline bool starts_with(const std::string& text, const std::string& start) { return text.compare(0, start.size(), start) == 0; }

inline void add_once(std::vector<std::string>& list, const std::string& item) {
  if (!item.empty() && std::find(list.begin(), list.end(), item) == list.end()) list.push_back(item);
}

inline bool dir_exists(const fs::path& path) {
  std::error_code ec;
  return fs::is_directory(path, ec);
}
inline bool file_exists(const fs::path& path) {
  std::error_code ec;
  return fs::is_regular_file(path, ec) || fs::is_symlink(path, ec);
}

inline std::vector<fs::path> list_directory(const fs::path& folder) {
  std::vector<fs::path> items;
  std::error_code ec;
  for (fs::directory_iterator it(folder, fs::directory_options::skip_permission_denied, ec), end; !ec && it != end; it.increment(ec)) items.push_back(it->path());
  std::sort(items.begin(), items.end());
  return items;
}

// ---- a reader for the few CMake commands a package's records are made of --------------------------------

struct Command {
  std::string name;
  std::vector<std::string> args;
};

// The commands of a file, each with its arguments unquoted. Comments are dropped; a bracket argument is kept whole.
inline std::vector<Command> commands_of(const std::string& text) {
  std::vector<Command> commands;
  const std::size_t n = text.size();
  std::size_t i = 0;
  const auto bracket_end = [&](std::size_t at, std::size_t& body_from) -> std::size_t {  // at: the first '[' ; npos: not a bracket
    std::size_t j = at + 1, equals = 0;
    while (j < n && text[j] == '=') { ++equals; ++j; }
    if (j >= n || text[j] != '[') return std::string::npos;
    body_from = j + 1;
    const std::string closing = "]" + std::string(equals, '=') + "]";
    const std::size_t close = text.find(closing, body_from);
    return close == std::string::npos ? n : close;
  };
  while (i < n) {
    const unsigned char c = static_cast<unsigned char>(text[i]);
    if (std::isspace(c)) { ++i; continue; }
    if (c == '#') {
      std::size_t body = 0;
      if (i + 1 < n && text[i + 1] == '[') {
        if (const std::size_t end = bracket_end(i + 1, body); end != std::string::npos) {
          const std::size_t equals = body - (i + 2) - 1;
          i = std::min(n, end + equals + 2);
          continue;
        }
      }
      while (i < n && text[i] != '\n') ++i;
      continue;
    }
    if (!(std::isalpha(c) || c == '_')) { ++i; continue; }
    std::size_t start = i;
    while (i < n && (std::isalnum(static_cast<unsigned char>(text[i])) || text[i] == '_')) ++i;
    Command command{lower(text.substr(start, i - start)), {}};
    std::size_t j = i;
    while (j < n && (text[j] == ' ' || text[j] == '\t')) ++j;
    if (j >= n || text[j] != '(') continue;  // a word that is not a command
    i = j + 1;
    int depth = 1;
    while (i < n && depth > 0) {
      const unsigned char d = static_cast<unsigned char>(text[i]);
      if (std::isspace(d)) { ++i; continue; }
      if (d == '#') {
        while (i < n && text[i] != '\n') ++i;
        continue;
      }
      if (d == '(') { ++depth; ++i; continue; }
      if (d == ')') { --depth; ++i; continue; }
      std::string arg;
      if (d == '"') {
        for (++i; i < n && text[i] != '"'; ++i) {
          if (text[i] == '\\' && i + 1 < n) {
            ++i;
            if (text[i] == 'n') arg += '\n';
            else if (text[i] == 't') arg += '\t';
            else arg += text[i];  // \" \\ \$ \; and the like
          } else {
            arg += text[i];
          }
        }
        ++i;
      } else if (d == '[') {
        std::size_t body = 0;
        const std::size_t end = bracket_end(i, body);
        if (end != std::string::npos) {
          arg = text.substr(body, end - body);
          const std::size_t equals = body - (i + 1) - 1;
          i = std::min(n, end + equals + 2);
        } else {
          arg = "[";
          ++i;
        }
      } else {
        while (i < n && !std::isspace(static_cast<unsigned char>(text[i])) && text[i] != ')' && text[i] != '(' && text[i] != '"') {
          if (text[i] == '\\' && i + 1 < n) ++i;
          arg += text[i++];
        }
      }
      if (depth > 0) command.args.push_back(std::move(arg));
    }
    commands.push_back(std::move(command));
  }
  return commands;
}

struct CTarget {
  std::string kind;                                // SHARED, STATIC, MODULE, INTERFACE, UNKNOWN
  std::string alias;                               // of another target, when it is one
  std::map<std::string, std::string> properties;   // upper-case key: the value, ';' between items
};

// The imported targets of the records, by name, found by running the few commands a package's files are made of: `set`,
// `list`, `get_filename_component`, `file(GLOB)`, `include`, `if`/`else`/`endif` over `EXISTS`, `TARGET`, `DEFINED` and
// comparisons, `foreach` over a list, `add_library`, `set_target_properties` and `set_property`. Everything else is left
// alone. `root` is where the library is installed.
struct Records {
  std::map<std::string, CTarget> targets;
  std::string version;
  std::map<std::string, std::string> variables;
  std::set<std::string> done;       // files already run
  bool windows = false, apple = false;
  bool returning = false;           // return() was reached in the file being run
  int depth = 0;

  Records() = default;

  static std::vector<std::string> items_of(const std::string& list) {
    std::vector<std::string> items;
    std::size_t from = 0;
    while (from <= list.size()) {
      const std::size_t semi = list.find(';', from);
      const std::string part = list.substr(from, semi == std::string::npos ? std::string::npos : semi - from);
      if (!part.empty()) items.push_back(part);
      if (semi == std::string::npos) break;
      from = semi + 1;
    }
    return items;
  }

  // ${NAME} and $ENV{NAME} worked out; a name that is not set stays as written unless `blank` says it is empty.
  std::string subst(std::string text, bool blank = false) const {
    for (int round = 0; round < 6 && text.find("${") != std::string::npos; ++round) {
      std::string out;
      bool changed = false;
      for (std::size_t i = 0; i < text.size();) {
        if (text[i] == '$' && i + 1 < text.size() && text[i + 1] == '{') {
          int open = 1;
          std::size_t j = i + 2;
          for (; j < text.size() && open > 0; ++j) {
            if (text[j] == '{') ++open;
            else if (text[j] == '}') --open;
          }
          if (open != 0) { out += text.substr(i); break; }
          const std::string name = subst(text.substr(i + 2, j - i - 3), blank);
          const auto it = variables.find(name);
          if (it != variables.end()) { out += it->second; changed = true; }
          else if (blank && name.find("${") == std::string::npos) { changed = true; }
          else out += "${" + name + "}";
          i = j;
        } else {
          out += text[i++];
        }
      }
      if (!changed) { text = out; break; }
      text = out;
    }
    return text;
  }

  bool defined_true(const std::string& value) const {
    const std::string v = lower(value);
    if (v.empty() || v == "0" || v == "off" || v == "no" || v == "false" || v == "n" || v == "ignore" || v == "notfound" || v.size() > 9 && v.compare(v.size() - 9, 9, "-notfound") == 0) return false;
    return true;
  }

  bool atom(const std::vector<std::string>& a, std::size_t& i) const {
    if (i >= a.size()) return false;
    const std::string& word = a[i];
    if (word == "NOT") { ++i; return !atom(a, i); }
    if (word == "EXISTS" && i + 1 < a.size()) { std::error_code ec; const bool yes = fs::exists(a[i + 1], ec); i += 2; return yes; }
    if (word == "TARGET" && i + 1 < a.size()) { const auto at = targets.find(a[i + 1]); const bool yes = at != targets.end() && (!at->second.kind.empty() || !at->second.alias.empty()); i += 2; return yes; }
    if (word == "DEFINED" && i + 1 < a.size()) { std::string name = a[i + 1]; i += 2; return variables.count(name) != 0; }
    const auto value_of = [&](const std::string& token) {
      const auto it = variables.find(token);
      return it != variables.end() ? it->second : token;
    };
    if (i + 2 < a.size() + 0 && i + 2 <= a.size() - 1) {
      const std::string& op = a[i + 1];
      if (op == "STREQUAL" || op == "EQUAL" || op == "MATCHES" || op == "VERSION_LESS" || op == "VERSION_GREATER" || op == "VERSION_EQUAL" ||
          op == "VERSION_LESS_EQUAL" || op == "VERSION_GREATER_EQUAL" || op == "LESS" || op == "GREATER" || op == "IN_LIST" || op == "STRLESS" || op == "STRGREATER") {
        const std::string left = value_of(word), right = value_of(a[i + 2]);
        i += 3;
        if (op == "STREQUAL" || op == "EQUAL" || op == "VERSION_EQUAL") return left == right;
        return false;
      }
    }
    ++i;
    if (word == "WIN32") return windows;
    if (word == "APPLE") return apple;
    if (word == "UNIX") return !windows;
    const auto it = variables.find(word);
    if (it != variables.end()) return defined_true(it->second);
    return defined_true(word) && word != "ON" ? (word == "1" || word == "TRUE" || word == "YES" || word == "ON") : (word == "ON");
  }

  bool holds(const std::vector<std::string>& a) const {
    std::vector<std::string> args;
    for (const std::string& word : a) args.push_back(subst(word, true));
    // Quoted empty words are kept: "" STREQUAL "".
    bool result = false, first = true;
    std::size_t i = 0;
    bool pending_or = false;
    while (i < args.size()) {
      bool term = atom(args, i);
      while (i < args.size() && args[i] == "AND") { ++i; term = atom(args, i) && term; }
      result = first ? term : (pending_or ? (result || term) : (result && term));
      first = false;
      pending_or = false;
      if (i < args.size() && args[i] == "OR") { ++i; pending_or = true; }
    }
    return result;
  }

  static std::string place(const std::string& path, const std::string& mode) {
    if (mode == "NAME") return fs::path(path).filename().generic_string();
    if (mode == "PATH" || mode == "DIRECTORY") return fs::path(path).parent_path().generic_string();
    fs::path made = fs::path(path).lexically_normal();
    std::string text = made.generic_string();
    while (text.size() > 1 && text.back() == '/') text.pop_back();
    return text;
  }

  // Index of the command that ends the block opened at `open` (matching endif/endforeach), or the end.
  static std::size_t block_end(const std::vector<Command>& c, std::size_t open, const char* opener, const char* closer) {
    int level = 0;
    for (std::size_t i = open; i < c.size(); ++i) {
      if (c[i].name == opener) ++level;
      else if (c[i].name == closer && --level == 0) return i;
    }
    return c.size();
  }

  void run(const std::vector<Command>& c, std::size_t from, std::size_t to, const fs::path& file, const fs::path& root) {
    for (std::size_t i = from; i < to && !returning; ++i) {
      const Command& command = c[i];
      const std::string& name = command.name;
      if (name == "if") {
        const std::size_t end = std::min(block_end(c, i, "if", "endif"), to);
        // the branches of this block: where each starts, and the condition that opens it
        std::vector<std::size_t> starts{i};
        int level = 0;
        for (std::size_t j = i + 1; j < end; ++j) {
          if (c[j].name == "if") ++level;
          else if (c[j].name == "endif") --level;
          else if (level == 0 && (c[j].name == "else" || c[j].name == "elseif")) starts.push_back(j);
        }
        starts.push_back(end);
        for (std::size_t k = 0; k + 1 < starts.size(); ++k) {
          const bool opens = c[starts[k]].name == "else" || holds(c[starts[k]].args);
          if (opens) { run(c, starts[k] + 1, starts[k + 1], file, root); break; }
        }
        i = end;
      } else if (name == "foreach") {
        const std::size_t end = block_end(c, i, "foreach", "endforeach");
        const auto& a = command.args;
        std::vector<std::string> values;
        if (a.size() >= 2) {
          std::size_t k = 1;
          if (k < a.size() && a[k] == "IN") {
            ++k;
            if (k < a.size() && a[k] == "LISTS") { for (++k; k < a.size(); ++k) { const auto it = variables.find(a[k]); if (it != variables.end()) for (const auto& v : items_of(it->second)) values.push_back(v); } }
            else if (k < a.size() && a[k] == "ITEMS") { for (++k; k < a.size(); ++k) for (const auto& v : items_of(subst(a[k]))) values.push_back(v); }
          } else {
            for (; k < a.size(); ++k) for (const auto& v : items_of(subst(a[k]))) values.push_back(v);
          }
          if (values.size() > 4000) values.resize(4000);
          for (const std::string& value : values) {
            variables[a[0]] = value;
            run(c, i + 1, end, file, root);
          }
          variables.erase(a[0]);
        }
        i = end;
      } else if (name == "macro" || name == "function") {
        i = block_end(c, i, name.c_str(), name == "macro" ? "endmacro" : "endfunction");
      } else if (name == "return") {
        returning = true;
      } else {
        command_of(command, file, root);
      }
    }
  }

  void command_of(const Command& command, const fs::path& file, const fs::path& root) {
    const std::string& name = command.name;
    std::vector<std::string> a;
    for (const std::string& word : command.args) a.push_back(subst(word));
    if (name == "add_library" && a.size() >= 2) {
      CTarget& target = targets[a[0]];
      if (a.size() >= 3 && a[1] == "ALIAS") target.alias = a[2];
      else if (target.kind.empty()) target.kind = a[1];
    } else if (name == "set_target_properties") {
      std::size_t k = 0;
      std::vector<std::string> names;
      while (k < a.size() && a[k] != "PROPERTIES") names.push_back(a[k++]);
      for (++k; k + 1 < a.size(); k += 2) {
        for (const std::string& target : names) targets[target].properties[a[k]] = a[k + 1];
      }
    } else if (name == "set_property" && a.size() >= 4 && a[0] == "TARGET") {
      std::size_t k = 1;
      std::vector<std::string> names;
      while (k < a.size() && a[k] != "APPEND" && a[k] != "PROPERTY" && a[k] != "APPEND_STRING") names.push_back(a[k++]);
      const bool append = k < a.size() && a[k] == "APPEND";
      if (append) ++k;
      if (k + 1 < a.size() && a[k] == "PROPERTY") {
        std::string value;
        for (std::size_t v = k + 2; v < a.size(); ++v) value += (value.empty() ? "" : ";") + a[v];
        for (const std::string& target : names) {
          std::string& slot = targets[target].properties[a[k + 1]];
          slot = append && !slot.empty() ? slot + ";" + value : value;
        }
      }
    } else if ((name == "set" || name == "set_and_check") && !a.empty()) {
      if (a.size() >= 2 && a[1] != "CACHE") {
        std::string value;
        for (std::size_t v = 1; v < a.size() && a[v] != "CACHE" && a[v] != "PARENT_SCOPE"; ++v) value += (value.empty() ? "" : ";") + a[v];
        variables[a[0]] = value;
        if (a[0] == "PACKAGE_VERSION" && version.empty() && value.find("${") == std::string::npos) version = value;
      } else if (a.size() == 1) {
        variables.erase(a[0]);
      }
    } else if (name == "unset" && !a.empty()) {
      variables.erase(a[0]);
    } else if (name == "list" && a.size() >= 2 && a[0] == "APPEND") {
      std::string& slot = variables[a[1]];
      for (std::size_t v = 2; v < a.size(); ++v) slot += (slot.empty() ? "" : ";") + a[v];
    } else if (name == "get_filename_component" && a.size() >= 3) {
      variables[a[0]] = place(a[1], a[2]);
    } else if (name == "file" && a.size() >= 3 && (a[0] == "GLOB" || a[0] == "GLOB_RECURSE")) {
      std::string found;
      for (std::size_t v = 2; v < a.size(); ++v) {
        if (a[v] == "LIST_DIRECTORIES" || a[v] == "RELATIVE" || a[v] == "CONFIGURE_DEPENDS") continue;
        const fs::path pattern(a[v]);
        const std::string stem = pattern.filename().generic_string();
        const std::size_t star = stem.find('*');
        for (const fs::path& entry : list_directory(pattern.parent_path())) {
          const std::string have = entry.filename().generic_string();
          if (star == std::string::npos ? have == stem : (have.size() >= stem.size() - 1 && starts_with(have, stem.substr(0, star)) && have.compare(have.size() - (stem.size() - star - 1), stem.size() - star - 1, stem.substr(star + 1)) == 0)) {
            found += (found.empty() ? "" : ";") + entry.generic_string();
          }
        }
      }
      // a library that installs both variants is linked as the shared one: the static files run first
      std::vector<std::string> parts = items_of(found);
      std::stable_partition(parts.begin(), parts.end(), [](const std::string& f) { return lower(f).find("static") != std::string::npos; });
      found.clear();
      for (const auto& part : parts) found += (found.empty() ? "" : ";") + part;
      variables[a[1]] = found;
    } else if (name == "include" && !a.empty()) {
      fs::path other = a[0];
      std::error_code ec;
      if (fs::is_regular_file(other, ec)) execute(other, root);
    }
  }

  // Runs one file, once.
  void execute(const fs::path& file, const fs::path& root) {
    const std::string key = file.lexically_normal().generic_string();
    if (!done.insert(key).second || depth > 12) return;
    ++depth;
    const std::string saved_dir = variables.count("CMAKE_CURRENT_LIST_DIR") ? variables["CMAKE_CURRENT_LIST_DIR"] : "";
    const std::string saved_file = variables.count("CMAKE_CURRENT_LIST_FILE") ? variables["CMAKE_CURRENT_LIST_FILE"] : "";
    variables["CMAKE_CURRENT_LIST_DIR"] = file.parent_path().generic_string();
    variables["CMAKE_CURRENT_LIST_FILE"] = file.generic_string();
    variables["_IMPORT_PREFIX"] = root.generic_string();
    variables["PACKAGE_PREFIX_DIR"] = root.generic_string();
    variables["CMAKE_SIZEOF_VOID_P"] = "8";
    const std::vector<Command> commands = commands_of(read_file(file));
    const bool outer = returning;
    returning = false;
    run(commands, 0, commands.size(), file, root);
    returning = outer;
    variables["CMAKE_CURRENT_LIST_DIR"] = saved_dir;
    variables["CMAKE_CURRENT_LIST_FILE"] = saved_file;
    --depth;
  }

  void read(const fs::path& file, const fs::path& root) { execute(file, root); }

  const CTarget* get(const std::string& name) const {
    std::string at = name;
    for (int hops = 0; hops < 8; ++hops) {
      const auto it = targets.find(at);
      if (it == targets.end()) return nullptr;
      if (it->second.alias.empty()) return &it->second;
      at = it->second.alias;
    }
    return nullptr;
  }
};

// ---- generator expressions: the few a package's records use -------------------------------------------

struct Evaluator {
  const Records* records = nullptr;
  fs::path root;
  bool windows = false;
  bool apple = false;

  static std::size_t matching(const std::string& text, std::size_t open) {  // the '>' that closes the "$<" at `open`
    int depth = 0;
    for (std::size_t i = open; i + 1 < text.size(); ++i) {
      if (text[i] == '$' && text[i + 1] == '<') { ++depth; ++i; }
      else if (text[i] == '>' && depth > 0 && --depth == 0) return i;
    }
    return std::string::npos;
  }

  static std::size_t colon(const std::string& text) {  // the first ':' not inside a nested "$<...>"
    int depth = 0;
    for (std::size_t i = 0; i < text.size(); ++i) {
      if (text[i] == '$' && i + 1 < text.size() && text[i + 1] == '<') { ++depth; ++i; }
      else if (text[i] == '>' && depth > 0) --depth;
      else if (text[i] == ':' && depth == 0) return i;
    }
    return std::string::npos;
  }

  bool truth(const std::string& condition) const {  // a condition: 0/1, $<CONFIG:..>, $<NOT:..> ...
    if (condition == "1") return true;
    if (condition == "0" || condition.empty()) return false;
    if (!starts_with(condition, "$<")) return false;
    const std::size_t end = matching(condition, 0);
    if (end == std::string::npos) return false;
    const std::string inner = condition.substr(2, end - 2);
    const std::size_t c = colon(inner);
    const std::string head = inner.substr(0, c), body = c == std::string::npos ? "" : inner.substr(c + 1);
    if (head == "CONFIG") return lower(body) != "debug";
    if (head == "NOT") return !truth(body);
    if (head == "BOOL") return !body.empty() && body != "0" && lower(body) != "off" && lower(body) != "false";
    if (head == "COMPILE_LANGUAGE") return body == "CXX" || body == "C";
    if (head == "TARGET_EXISTS") return records != nullptr && records->get(body) != nullptr;
    if (head == "PLATFORM_ID") return (apple && body == "Darwin") || (windows && body == "Windows") || (!apple && !windows && body == "Linux");
    if (head == "AND" || head == "OR") {
      std::size_t from = 0;
      bool result = head == "AND";
      while (from <= body.size()) {
        std::size_t to = from, depth = 0;
        for (; to < body.size(); ++to) {
          if (body[to] == '$' && to + 1 < body.size() && body[to + 1] == '<') { ++depth; ++to; }
          else if (body[to] == '>' && depth > 0) --depth;
          else if (body[to] == ',' && depth == 0) break;
        }
        const bool part = truth(body.substr(from, to - from));
        result = head == "AND" ? (result && part) : (result || part);
        from = to + 1;
      }
      return result;
    }
    return false;
  }

  // One item with its generator expressions worked out; empty when it does not apply here.
  std::string one(const std::string& item) const {
    if (item.find("$<") == std::string::npos) return item;
    if (!starts_with(item, "$<")) {
      // text around an expression: work each one out in place
      std::string out;
      for (std::size_t i = 0; i < item.size();) {
        if (item[i] == '$' && i + 1 < item.size() && item[i + 1] == '<') {
          const std::size_t end = matching(item, i);
          if (end == std::string::npos) break;
          out += one(item.substr(i, end - i + 1));
          i = end + 1;
        } else {
          out += item[i++];
        }
      }
      return out;
    }
    const std::size_t end = matching(item, 0);
    if (end == std::string::npos || end + 1 != item.size()) return "";
    const std::string inner = item.substr(2, end - 2);
    const std::size_t c = colon(inner);
    if (c == std::string::npos) return "";
    const std::string head = inner.substr(0, c), body = inner.substr(c + 1);
    if (head == "BUILD_INTERFACE") return "";
    if (head == "INSTALL_INTERFACE") {
      const std::string value = one(body);
      return value.empty() || value.front() == '/' || (value.size() > 1 && value[1] == ':') ? value : (root / value).generic_string();
    }
    if (head == "LINK_ONLY" || head == "TARGET_NAME_IF_EXISTS" || head == "TARGET_NAME") return one(body);
    if (head == "TARGET_PROPERTY" || head == "TARGET_OBJECTS" || head == "TARGET_FILE" || head == "TARGET_LINKER_FILE") return "";
    if (starts_with(head, "$<") || head == "0" || head == "1") return truth(head) ? one(body) : "";  // $<condition:value>
    return "";
  }

  // A property's value as a list: split on ';' outside "$<...>", each item worked out, the empty ones dropped.
  std::vector<std::string> list(const std::string& value) const {
    std::vector<std::string> items;
    std::string current;
    int depth = 0;
    const auto flush = [&] {
      const std::string result = trim(one(current));
      if (!result.empty()) {
        std::size_t from = 0;  // an expression may itself have produced a list
        while (from <= result.size()) {
          const std::size_t semi = result.find(';', from);
          const std::string part = result.substr(from, semi == std::string::npos ? std::string::npos : semi - from);
          if (!part.empty()) items.push_back(part);
          if (semi == std::string::npos) break;
          from = semi + 1;
        }
      }
      current.clear();
    };
    for (std::size_t i = 0; i < value.size(); ++i) {
      if (value[i] == '$' && i + 1 < value.size() && value[i + 1] == '<') { ++depth; current += "$<"; ++i; }
      else if (value[i] == '>' && depth > 0) { --depth; current += '>'; }
      else if (value[i] == ';' && depth == 0) flush();
      else current += value[i];
    }
    flush();
    return items;
  }
};

// ---- pkg-config files ---------------------------------------------------------------------------------

struct PcFile {
  fs::path file;
  std::map<std::string, std::string> variables;
  std::string name, version, requires_, libs, cflags;
};

inline std::vector<std::string> words_of(const std::string& text) {  // shell-like words: quotes and backslashes honoured
  std::vector<std::string> words;
  std::string word;
  bool in_word = false;
  char quote = 0;
  for (std::size_t i = 0; i < text.size(); ++i) {
    const char c = text[i];
    if (quote != 0) {
      if (c == quote) quote = 0;
      else if (c == '\\' && quote == '"' && i + 1 < text.size()) word += text[++i];
      else word += c;
    } else if (c == '"' || c == '\'') {
      quote = c;
      in_word = true;
    } else if (c == '\\' && i + 1 < text.size()) {
      word += text[++i];
      in_word = true;
    } else if (std::isspace(static_cast<unsigned char>(c))) {
      if (in_word) words.push_back(word);
      word.clear();
      in_word = false;
    } else {
      word += c;
      in_word = true;
    }
  }
  if (in_word) words.push_back(word);
  return words;
}

inline PcFile read_pc(const fs::path& file, const fs::path& root) {
  PcFile pc;
  pc.file = file;
  pc.variables["pcfiledir"] = file.parent_path().generic_string();
  const auto expand = [&](std::string value) {
    for (int round = 0; round < 8 && value.find("${") != std::string::npos; ++round) {
      std::string out;
      for (std::size_t i = 0; i < value.size();) {
        if (value[i] == '$' && i + 1 < value.size() && value[i + 1] == '{') {
          const std::size_t close = value.find('}', i);
          if (close == std::string::npos) break;
          const auto it = pc.variables.find(value.substr(i + 2, close - i - 2));
          out += it != pc.variables.end() ? it->second : "";
          i = close + 1;
        } else {
          out += value[i++];
        }
      }
      value = out;
    }
    return value;
  };
  std::istringstream lines(read_file(file));
  for (std::string line; std::getline(lines, line);) {
    const std::size_t hash = line.find('#');
    if (hash != std::string::npos) line.erase(hash);
    line = trim(line);
    const std::size_t equals = line.find('='), colon = line.find(':');
    if (equals != std::string::npos && (colon == std::string::npos || equals < colon)) {
      std::string key = trim(line.substr(0, equals)), value = expand(trim(line.substr(equals + 1)));
      // A file that was written for another place (a build tree, a store path): the prefix is where this one is.
      if (key == "prefix" && !dir_exists(value)) value = root.generic_string();
      pc.variables[key] = value;
    } else if (colon != std::string::npos) {
      const std::string key = lower(trim(line.substr(0, colon)));
      std::string value = expand(trim(line.substr(colon + 1)));
      if (key == "cflags" || key == "libs" || key == "cflags.private" || key == "libs.private") {
        // A folder with a space in it stays one word: the spaces of the variables' values are escaped.
        std::string raw = trim(line.substr(colon + 1));
        std::map<std::string, std::string> saved = pc.variables;
        for (auto& [name, text] : pc.variables) {
          if (name == "pcfiledir" || text.find(' ') != std::string::npos) text = replace_all(text, " ", "\\ ");
        }
        value = expand(raw);
        pc.variables = saved;
      }
      if (key == "name") pc.name = value;
      else if (key == "version") pc.version = value;
      else if (key == "requires") pc.requires_ += " " + value;
      else if (key == "libs") pc.libs += " " + value;
      else if (key == "cflags") pc.cflags += " " + value;
    }
  }
  return pc;
}

// ---- the finder ---------------------------------------------------------------------------------------

class Finder {
 public:
  explicit Finder(const Request& request) : request_(request) {
    root_ = request.prefix;
#if defined(_WIN32)
    windows_ = true;
#elif defined(__APPLE__)
    apple_ = true;
#endif
    roots_.push_back(root_);
    for (const fs::path& extra : request.search) add_root(extra);
    if (const char* path = std::getenv("CMAKE_PREFIX_PATH")) {
#if defined(_WIN32)
      const char separator = ';';
#else
      const char separator = ':';
#endif
      std::string all = path;
      for (std::size_t from = 0; from <= all.size();) {
        const std::size_t to = all.find(separator, from);
        add_root(all.substr(from, to == std::string::npos ? std::string::npos : to - from));
        if (to == std::string::npos) break;
        from = to + 1;
      }
    }
  }

  Found find() {
    Found found;
    if (!dir_exists(root_)) throw NotFound("the folder '" + root_.string() + "' does not exist");
    bool done = false;
    const std::string wanted = lower(request_.name);
    if (wanted == "torch" || wanted == "libtorch") done = torch(found);
    if (!done) done = from_cmake(found);
    if (!done) done = from_pc(found);
    if (!done) done = from_folder(found);
    if (!done) throw NotFound(not_found_message());
    if (wanted == "pybind11") python_for_pybind11(found);
    return found;
  }

 private:
  Request request_;
  fs::path root_;
  std::vector<fs::path> roots_;
  bool windows_ = false, apple_ = false;
  std::vector<std::string> tried_;

  void add_root(const fs::path& folder) {
    if (folder.empty()) return;
    if (std::find(roots_.begin(), roots_.end(), folder) == roots_.end()) roots_.push_back(folder);
  }

  std::string not_found_message() const {
    std::string message = "nothing in '" + root_.string() + "' describes " + request_.name + ". Looked for";
    for (const std::string& what : tried_) message += "\n  " + what;
    message += "\nName the library files yourself with 'libs', or point 'prefix' at the folder that holds include/ and lib/";
    return message;
  }

  // lib/, lib64/, and the folder a Debian-style system keeps libraries in: lib/x86_64-linux-gnu/.
  static std::vector<fs::path> library_dirs(const fs::path& root) {
    std::vector<fs::path> dirs{root / "lib", root / "lib64"};
    for (const fs::path& sub : list_directory(root / "lib")) {
      const std::string name = sub.filename().string();
      if (dir_exists(sub) && (name.find("-linux-") != std::string::npos || name.find("-gnu") != std::string::npos)) dirs.push_back(sub);
    }
    return dirs;
  }

  // ---- libraries in a folder
  std::optional<fs::path> library_file(const fs::path& root, const std::string& base, bool prefer_shared = true) const {
    std::optional<fs::path> shared, archive;
    {
      for (const fs::path& dir : library_dirs(root)) {
        if (!dir_exists(dir)) continue;
        std::vector<std::string> names;
        if (windows_) names = {base + ".lib", "lib" + base + ".lib"};
        else names = {"lib" + base + ".dylib", "lib" + base + ".so", "lib" + base + ".a"};
        for (const std::string& name : names) {
          const fs::path file = dir / name;
          if (!file_exists(file)) continue;
          const bool is_static = file.extension() == ".a" || (windows_ && !shared && file.filename().string().rfind("lib", 0) == 0);
          if (is_static) { if (!archive) archive = file; }
          else if (!shared) shared = file;
        }
      }
    }
    if (prefer_shared) return shared ? shared : archive;
    return archive ? archive : shared;
  }

  void add_rpath(Found& found, const fs::path& library) const {
    if (windows_) return;
    const std::string ext = library.extension().string();
    if (ext == ".a") return;
    add_once(found.link, "-Wl,-rpath," + library.parent_path().generic_string());
  }

  // pybind11 builds against Python's headers, which its own files leave to the Python in use: PLUSS_PYTHON, else python3.
  void python_for_pybind11(Found& found) const {
    const char* chosen = std::getenv("PLUSS_PYTHON");
    const std::string python = chosen != nullptr && *chosen != 0 ? chosen : (windows_ ? "python" : "python3");
#if defined(_WIN32)
    // cmd.exe /c drops the first and last quote of a command that starts with one: the whole command is wrapped in a pair more.
    FILE* pipe = _popen(("\"\"" + python + "\" -c \"import sysconfig,sys,os;print(sysconfig.get_paths()['include']);print(os.path.join(sys.base_prefix,'libs','python{}{}.lib'.format(*sys.version_info[:2])))\" 2>nul\"").c_str(), "r");
#else
    FILE* pipe = popen(("'" + python + "' -c \"import sysconfig;print(sysconfig.get_paths()['include'])\" 2>/dev/null").c_str(), "r");
#endif
    std::string line;
    if (pipe != nullptr) {
      char buffer[1024];
      while (std::fgets(buffer, sizeof buffer, pipe) != nullptr) line += buffer;
#if defined(_WIN32)
      _pclose(pipe);
#else
      pclose(pipe);
#endif
    }
    std::string library;
    if (const std::size_t newline = line.find('\n'); newline != std::string::npos) {
      library = trim(line.substr(newline + 1));
      line = line.substr(0, newline);
    }
    line = trim(line);
    if (line.empty() || !dir_exists(line)) {
      found.notes.push_back("Python's headers were not found (" + python + "); set PLUSS_PYTHON to the Python the module is for");
      return;
    }
    add_once(found.includes, fs::path(line).generic_string());
    if (apple_) { add_once(found.link, "-Wl,-undefined,dynamic_lookup"); }
    // On Windows a module is linked with Python's import library.
    if (windows_ && !library.empty() && file_exists(library)) add_once(found.link, fs::path(library).generic_string());
  }

  // ---- 1. Torch: its own files are scripts, so its parts are named here
  bool torch(Found& found) {
    tried_.push_back("Torch: include/torch/csrc/api/include and lib/libtorch");
    const fs::path include = root_ / "include";
    if (!dir_exists(include / "torch")) return false;
    found.how = "the layout of a Torch install";
    add_once(found.includes, include.generic_string());
    if (dir_exists(include / "torch" / "csrc" / "api" / "include")) add_once(found.includes, (include / "torch" / "csrc" / "api" / "include").generic_string());
    // What its own records add: the defines the libraries were built with.
    Records records;
    records.windows = windows_;
    records.apple = apple_;
    for (const fs::path& folder : {root_ / "share" / "cmake" / "Caffe2", root_ / "share" / "cmake" / "Torch"}) {
      for (const fs::path& file : list_directory(folder)) {
        const std::string name = file.filename().string();
        if (file.extension() != ".cmake" || name.find("Targets") == std::string::npos) continue;
        records.read(file, root_);
        found.files.push_back(file);
      }
    }
    Evaluator evaluator{&records, root_, windows_, apple_};
    if (const CTarget* cpu = records.get("torch_cpu")) {
      if (const auto it = cpu->properties.find("INTERFACE_COMPILE_DEFINITIONS"); it != cpu->properties.end()) {
        for (const std::string& define : evaluator.list(it->second)) add_once(found.defines, define);
      }
    }
    // The old-ABI switch of a Linux build, written in the config as a flag.
    const fs::path config = root_ / "share" / "cmake" / "Torch" / "TorchConfig.cmake";
    if (file_exists(config)) {
      found.files.push_back(config);
      const std::string text = read_file(config);
      for (std::size_t at = text.find("_GLIBCXX_USE_CXX11_ABI="); at != std::string::npos; at = text.find("_GLIBCXX_USE_CXX11_ABI=", at + 1)) {
        const std::size_t digit = at + std::string("_GLIBCXX_USE_CXX11_ABI=").size();
        if (digit < text.size() && (text[digit] == '0' || text[digit] == '1')) { add_once(found.defines, std::string("_GLIBCXX_USE_CXX11_ABI=") + text[digit]); break; }
      }
    }
    if (const fs::path version = root_ / "share" / "cmake" / "Torch" / "TorchConfigVersion.cmake"; file_exists(version)) {
      Records v;
      v.read(version, root_);
      found.version = v.version;
    }
    bool any = false;
    for (const char* base : {"torch", "torch_cpu", "c10", "torch_cuda", "c10_cuda"}) {
      if (const auto file = library_file(root_, base)) {
        add_once(found.link, file->generic_string());
        add_rpath(found, *file);
        any = true;
      }
    }
    if (!any) found.notes.push_back("no Torch library was found in " + (root_ / "lib").string());
    return any;
  }

  // ---- 2. CMake package records
  std::vector<fs::path> package_folders(const fs::path& root, const std::string& name) const {
    std::vector<fs::path> folders;
    const std::string wanted = lower(name);
    std::vector<fs::path> parents;
    for (const fs::path& dir : library_dirs(root)) parents.push_back(dir / "cmake");
    parents.push_back(root / "share" / "cmake");
    parents.push_back(root / "share");  // vcpkg keeps each package's files in share/<name>/
    for (const fs::path& parent : parents) {
      for (const fs::path& folder : list_directory(parent)) {
        if (!dir_exists(folder)) continue;
        const std::string have = lower(folder.filename().string());
        const bool match = have == wanted ||
                           (starts_with(have, wanted) && (have.size() == wanted.size() || have[wanted.size()] == '-' || have[wanted.size()] == '_' ||
                                                          std::isdigit(static_cast<unsigned char>(have[wanted.size()]))));
        if (match && std::find(folders.begin(), folders.end(), folder) == folders.end()) folders.push_back(folder);
      }
    }
    return folders;
  }

  // The files that record a package's targets (fmt-targets.cmake, libboost_x-variant-shared.cmake, xConfig.cmake); not the
  // scripts a package carries to help a CMake project (pybind11Tools.cmake, FindX.cmake), which are not records.
  static bool is_record_file(const std::string& lowered) {
    if (lowered.find("version") != std::string::npos) return false;
    for (const char* script : {"tools", "common", "find", "detect", "helper", "macros", "modules", "utils"}) {
      if (lowered.find(script) != std::string::npos) return false;
    }
    return true;
  }

  static bool has_package_records(const fs::path& folder) {
    for (const fs::path& file : list_directory(folder)) {
      const std::string name = lower(file.filename().string());
      if (file.extension() == ".cmake" && is_record_file(name)) return true;
    }
    return false;
  }

  void read_folder(Records& records, const fs::path& folder, const fs::path& root, Found& found) const {
    // The config file first: it sets what the others use, and runs them itself where it includes them.
    std::vector<fs::path> files = list_directory(folder);
    const auto rank = [](const fs::path& f) {
      const std::string n = lower(f.filename().string());
      if (n.find("config") != std::string::npos) return 0;                                  // sets what the rest use
      for (const char* per_build : {"-release", "-debug", "-relwith", "-minsize", "-noconfig", "variant"}) {
        if (n.find(per_build) != std::string::npos) return 2;                               // adds to the targets
      }
      return 1;                                                                              // defines the targets
    };
    std::stable_sort(files.begin(), files.end(), [&](const fs::path& x, const fs::path& y) { return rank(x) < rank(y); });
    for (const fs::path& file : files) {
      if (file.extension() != ".cmake") continue;
      const std::string name = lower(file.filename().string());
      if (!is_record_file(name) && name.find("version") == std::string::npos) continue;
      if (name.find("version") != std::string::npos) {
        Records v;
        v.read(file, root);
        if (!v.version.empty() && found.version.empty()) found.version = v.version;
        continue;
      }
      records.read(file, root);
      found.files.push_back(file);
    }
  }

  bool from_cmake(Found& found) {
    tried_.push_back("CMake package records: lib/cmake/" + request_.name + "*/ with exported targets");
    Records records;
    records.windows = windows_;
    records.apple = apple_;
    std::vector<fs::path> folders;
    for (const fs::path& folder : package_folders(root_, request_.name)) {
      if (has_package_records(folder)) folders.push_back(folder);
    }
    // A large library puts each compiled part in a package of its own: boost_filesystem-1.84.0/.
    for (const std::string& component : request_.components) {
      for (const fs::path& folder : package_folders(root_, request_.name + "_" + component)) {
        if (has_package_records(folder)) folders.push_back(folder);
      }
    }
    if (folders.empty()) return false;
    for (const fs::path& folder : folders) read_folder(records, folder, root_, found);
    if (records.targets.empty()) return false;
    if (found.version.empty()) {
      // BoostConfig and the like carry the version in the folder's name: boost_headers-1.84.0
      const std::string folder = folders.front().filename().string();
      const std::size_t dash = folder.rfind('-');
      if (dash != std::string::npos && dash + 1 < folder.size() && std::isdigit(static_cast<unsigned char>(folder[dash + 1]))) found.version = folder.substr(dash + 1);
    }
    std::vector<std::string> roots = choose_targets(records);
    if (roots.empty()) return false;
    Evaluator evaluator{&records, root_, windows_, apple_};
    std::set<std::string> visiting;
    std::vector<std::string> order;
    for (const std::string& name : roots) collect(records, evaluator, name, visiting, order, found, 0);
    // Each library before the ones it needs.
    for (auto it = order.rbegin(); it != order.rend(); ++it) {
      const CTarget* target = records.get(*it);
      if (target == nullptr) continue;
      location(*target, evaluator, found);
    }
    if (found.link.empty()) found.header_only = true;
    found.how = "the CMake package records of " + folders.front().filename().string();
    return true;
  }

  // The targets the dependency stands for: those of the components named, else the one the package is named after.
  std::vector<std::string> choose_targets(const Records& records) const {
    std::vector<std::string> chosen;
    const std::string wanted = lower(request_.name);
    const auto part = [](const std::string& full) {
      const std::size_t at = full.rfind("::");
      return at == std::string::npos ? full : full.substr(at + 2);
    };
    const auto space = [](const std::string& full) {
      const std::size_t at = full.find("::");
      return at == std::string::npos ? std::string() : full.substr(0, at);
    };
    if (!request_.components.empty()) {
      for (const std::string& component : request_.components) {
        const std::string c = lower(component);
        std::string pick;
        for (const auto& [name, target] : records.targets) {
          if (target.kind == "UNKNOWN" && target.properties.empty()) continue;
          const std::string p = lower(part(name));
          if (p == c || p == wanted + "_" + c || p == "lib" + wanted + "_" + c) {
            if (lower(space(name)) == wanted || space(name).empty() || pick.empty()) pick = name;
          }
        }
        if (pick.empty()) throw NotFound("the records of " + request_.name + " have no component '" + component + "'");
        chosen.push_back(pick);
      }
      return chosen;
    }
    std::string exact, same, only;
    int imported = 0;
    for (const auto& [name, target] : records.targets) {
      if (target.properties.empty() && target.alias.empty() && (target.kind.empty() || target.kind == "UNKNOWN")) continue;
      ++imported;
      only = name;
      const std::string p = lower(part(name)), s = lower(space(name));
      if (s == wanted && p == wanted) exact = name;
      else if (p == wanted && same.empty()) same = name;
    }
    if (!exact.empty()) return {exact};
    if (!same.empty()) return {same};
    for (const auto& [name, target] : records.targets) {   // Boost::headers stands for the header-only parts
      if (lower(space(name)) == wanted && lower(part(name)) == "headers" && !target.kind.empty()) return {name};
    }
    // Names like Arrow::arrow_shared and Arrow::arrow_static: the shared one.
    std::string shared, any;
    for (const auto& [name, target] : records.targets) {
      if (target.properties.empty() && target.alias.empty() && (target.kind.empty() || target.kind == "UNKNOWN")) continue;
      const std::string s = lower(space(name)), p = lower(part(name));
      if (s != wanted && s.find(wanted) == std::string::npos && p.find(wanted) == std::string::npos) continue;
      if (any.empty()) any = name;
      if (p.size() >= 7 && p.compare(p.size() - 7, 7, "_shared") == 0) shared = name;
    }
    if (!shared.empty()) return {shared};
    if (!any.empty()) return {any};
    if (imported == 1) return {only};
    return {};
  }

  // Depth-first over what each target links: the target is listed after what needs it, so reversed it comes first.
  void collect(Records& records, const Evaluator& evaluator, const std::string& name, std::set<std::string>& visiting,
               std::vector<std::string>& order, Found& found, int depth) {
    if (visiting.count(name) != 0 || depth > 40) return;
    visiting.insert(name);
    const CTarget* target = records.get(name);
    if (target == nullptr) {
      pull_in_package(records, name, found);
      target = records.get(name);
    }
    if (target == nullptr) {
      const std::string text = system_library(name);
      if (text == "-lssl" || text == "-lcrypto") bare_library(text.substr(2), found);
      else if (!text.empty()) add_once(found.link, text);
      else found.notes.push_back("it also needs " + name + ", which was not found; the build goes on without it");
      return;
    }
    const auto property = [&](const char* key) -> std::string {
      const auto it = target->properties.find(key);
      return it == target->properties.end() ? std::string() : it->second;
    };
    for (const char* key : {"INTERFACE_INCLUDE_DIRECTORIES", "INTERFACE_SYSTEM_INCLUDE_DIRECTORIES"}) {
      for (const std::string& item : evaluator.list(property(key))) add_once(found.includes, item);
    }
    for (const std::string& item : evaluator.list(property("INTERFACE_COMPILE_DEFINITIONS"))) {
      add_once(found.defines, starts_with(item, "-D") ? item.substr(2) : item);
    }
    for (const std::string& item : evaluator.list(property("INTERFACE_COMPILE_OPTIONS"))) add_once(found.flags, item);
    for (const std::string& item : evaluator.list(property("INTERFACE_LINK_OPTIONS"))) add_once(found.link, item);
    for (const std::string& item : evaluator.list(property("INTERFACE_LINK_LIBRARIES"))) {
      if (item.find("::") != std::string::npos || records.get(item) != nullptr) {
        collect(records, evaluator, item, visiting, order, found, depth + 1);
      } else if (starts_with(item, "-")) {
        for (const std::string& word : words_of(item)) add_once(found.link, word);
      } else if (item.find('/') != std::string::npos || item.find('\\') != std::string::npos || item.find('.') != std::string::npos) {
        add_once(found.link, item);
        add_rpath(found, fs::path(item));
      } else {
        bare_library(item, found);
      }
    }
    order.push_back(name);
  }

  // A library named by its bare name (gflags): the file in one of the folders, else the linker's own search.
  void bare_library(const std::string& name, Found& found) const {
    for (const fs::path& root : roots_) {
      if (const auto file = library_file(root, name)) {
        add_once(found.link, file->generic_string());
        add_rpath(found, *file);
        return;
      }
    }
    add_once(found.link, "-l" + name);
  }

  void location(const CTarget& target, const Evaluator& evaluator, Found& found) const {
    (void)evaluator;
    const std::vector<const char*> keys = windows_
        ? std::vector<const char*>{"IMPORTED_IMPLIB_RELEASE", "IMPORTED_IMPLIB_RELWITHDEBINFO", "IMPORTED_IMPLIB", "IMPORTED_IMPLIB_DEBUG",
                                   "IMPORTED_LOCATION_RELEASE", "IMPORTED_LOCATION"}
        : std::vector<const char*>{"IMPORTED_LOCATION_RELEASE", "IMPORTED_LOCATION_RELWITHDEBINFO", "IMPORTED_LOCATION_MINSIZEREL",
                                   "IMPORTED_LOCATION_NONE", "IMPORTED_LOCATION", "IMPORTED_LOCATION_DEBUG"};
    for (const char* key : keys) {
      const auto it = target.properties.find(key);
      if (it == target.properties.end() || it->second.empty()) continue;
      const std::string file = it->second;
      add_once(found.link, file);
      add_rpath(found, fs::path(file));
      return;
    }
  }

  // Targets that name something the system provides, and nothing the records can be read for.
  std::string system_library(const std::string& name) const {
    if (name == "Threads::Threads") return windows_ ? "" : "-pthread";
    if (name == "ZLIB::ZLIB") return "-lz";
    if (name == "CURL::libcurl") return "-lcurl";
    if (name == "OpenSSL::SSL") return "-lssl";
    if (name == "OpenSSL::Crypto") return "-lcrypto";
    if (name == "dl" || name == "m" || name == "pthread") return "-l" + name;
    return "";
  }

  // A target of another package (OpenSSL::SSL, protobuf::libprotobuf): its records, from this folder or the others.
  void pull_in_package(Records& records, const std::string& target_name, Found& found) {
    const std::size_t at = target_name.find("::");
    if (at == std::string::npos) return;
    const std::string package = target_name.substr(0, at);
    if (!pulled_.insert(target_name).second) return;
    const std::string part = lower(target_name.substr(at + 2));
    for (const std::string& wanted : {package + "_" + part, package}) {
      for (const fs::path& root : roots_) {
        for (const fs::path& folder : package_folders(root, wanted)) {
          if (!has_package_records(folder)) continue;
          read_folder(records, folder, root, found);
          if (records.get(target_name) != nullptr) return;
        }
      }
    }
  }
  std::set<std::string> pulled_;

  // ---- 3. pkg-config
  std::vector<fs::path> pc_folders() const {
    std::vector<fs::path> folders;
    for (const fs::path& root : roots_) {
      for (const char* base : {"lib/pkgconfig", "lib64/pkgconfig", "share/pkgconfig", "libdata/pkgconfig"}) folders.push_back(root / base);
      for (const fs::path& arch : list_directory(root / "lib")) {
        if (dir_exists(arch / "pkgconfig")) folders.push_back(arch / "pkgconfig");
      }
    }
    if (const char* extra = std::getenv("PKG_CONFIG_PATH")) {
      std::string all = extra;
      for (std::size_t from = 0; from <= all.size();) {
        const std::size_t to = all.find(':', from);
        if (to != from) folders.push_back(all.substr(from, to == std::string::npos ? std::string::npos : to - from));
        if (to == std::string::npos) break;
        from = to + 1;
      }
    }
    return folders;
  }

  std::optional<fs::path> pc_path(const std::string& name) const {
    for (const fs::path& folder : pc_folders()) {
      for (const std::string& file : {name + ".pc", "lib" + name + ".pc"}) {
        if (file_exists(folder / file)) return folder / file;
      }
    }
    return std::nullopt;
  }

  bool from_pc(Found& found) {
    tried_.push_back("a pkg-config file: lib/pkgconfig/" + request_.name + ".pc");
    std::vector<std::string> names;
    if (request_.components.empty()) {
      names = {request_.name};
      if (!pc_path(request_.name)) {
        // No file of that exact name: the files that start with it (pcre2-8, pcre2-16, ...) are its parts.
        std::set<std::string> parts;
        for (const fs::path& folder : pc_folders()) {
          for (const fs::path& file : list_directory(folder)) {
            std::string stem = file.stem().string();
            if (file.extension() != ".pc") continue;
            if (starts_with(stem, "lib")) stem = stem.substr(3);
            const std::string have = lower(stem), wanted = lower(request_.name);
            if (starts_with(have, wanted) && have.size() > wanted.size() && (have[wanted.size()] == '-' || have[wanted.size()] == '_')) parts.insert(stem);
          }
        }
        if (parts.size() == 1) names = {*parts.begin()};
        else if (parts.size() > 1) {
          std::string list;
          for (const std::string& part : parts) list += (list.empty() ? "" : ", ") + part;
          throw NotFound(request_.name + " is installed in several parts (" + list + "); name the ones you use with components, as in components = [\"" +
                         parts.begin()->substr(std::min(parts.begin()->size(), request_.name.size() + 1)) + "\"]");
        }
      }
    } else {
      for (const std::string& component : request_.components) {
        const std::string joined = request_.name + "_" + component, dashed = request_.name + "-" + component;
        names.push_back(pc_path(dashed) && !pc_path(joined) ? dashed : joined);
      }
    }
    std::set<std::string> seen;
    bool any = false;
    for (const std::string& name : names) any = pc_into(name, found, seen, 0) || any;
    if (!any) return false;
    found.how = "the pkg-config file of " + request_.name;
    if (found.link.empty()) found.header_only = true;
    return true;
  }

  bool pc_into(const std::string& name, Found& found, std::set<std::string>& seen, int depth) {
    if (!seen.insert(name).second || depth > 30) return true;
    const auto path = pc_path(name);
    if (!path) return false;
    const PcFile pc = read_pc(*path, root_);
    found.files.push_back(*path);
    if (found.version.empty()) found.version = pc.version;
    for (const std::string& word : words_of(pc.cflags)) {
      if (starts_with(word, "-I")) add_once(found.includes, word.substr(2));
      else if (starts_with(word, "-isystem")) { /* the next word is the folder: handled below */ }
      else if (starts_with(word, "-D")) add_once(found.defines, word.substr(2));
      else add_once(found.flags, word);
    }
    const std::vector<std::string> libs = words_of(pc.libs);
    for (std::size_t i = 0; i < libs.size(); ++i) {
      const std::string& word = libs[i];
      add_once(found.link, word);
      if (starts_with(word, "-L")) add_once(found.link, "-Wl,-rpath," + word.substr(2));
      if (word == "-framework" && i + 1 < libs.size()) add_once(found.link, libs[++i]);
    }
    // Requires: names with an optional version test, separated by commas or spaces.
    std::vector<std::string> required;
    std::string requires_text = replace_all(pc.requires_, ",", " ");
    const std::vector<std::string> parts = words_of(requires_text);
    for (std::size_t i = 0; i < parts.size(); ++i) {
      if (parts[i] == ">=" || parts[i] == "<=" || parts[i] == "=" || parts[i] == ">" || parts[i] == "<") { ++i; continue; }
      required.push_back(parts[i]);
    }
    for (const std::string& next : required) {
      if (!pc_into(next, found, seen, depth + 1)) found.notes.push_back("it requires " + next + ", whose pkg-config file was not found");
    }
    return true;
  }

  // ---- 4. the folder's own contents
  bool from_folder(Found& found) {
    tried_.push_back("include/ and a library named " + request_.name + " in lib/");
    const fs::path include = root_ / "include";
    if (!dir_exists(include)) return false;
    add_once(found.includes, include.generic_string());
    const std::string wanted = lower(request_.name);
    for (const fs::path& sub : list_directory(include)) {
      const std::string have = lower(sub.filename().string());
      // Eigen installs its headers in include/eigen3
      if (dir_exists(sub) && starts_with(have, wanted) && have.size() > wanted.size() && std::isdigit(static_cast<unsigned char>(have[wanted.size()]))) {
        add_once(found.includes, sub.generic_string());
      }
    }
    std::vector<std::string> bases;
    if (request_.components.empty()) bases = {request_.name};
    else for (const std::string& component : request_.components) bases.push_back(request_.name + "_" + component);
    for (const std::string& base : bases) {
      auto file = library_file(root_, base);
      if (!file && !request_.components.empty()) file = library_file(root_, replace_all(base, "_", "-"));
      if (!file) {
        if (!request_.components.empty()) throw NotFound("no library lib" + base + " in " + (root_ / "lib").string());
        continue;
      }
      add_once(found.link, file->generic_string());
      add_rpath(found, *file);
    }
    found.how = "the folder's include/ and lib/";
    if (found.link.empty()) {
      found.header_only = true;
      bool has_libraries = false;
      for (const fs::path& dir : library_dirs(root_)) {
        for (const fs::path& entry : list_directory(dir)) has_libraries = has_libraries || !dir_exists(entry);
      }
      if (has_libraries) found.notes.push_back("no library named " + request_.name + " is in " + (root_ / "lib").string() + ", so only headers are used; if it has one under another name, give 'libs'");
    }
    return true;
  }
};

// A folder the compiler already searches, such as /usr/include, is left out of what a library adds: written as -I, it moves in
// front of the compiler's own headers and breaks the standard library (#include_next <stdlib.h> no longer finds its file).
inline bool is_system_folder(const std::string& folder) {
  std::string clean = fs::path(folder).lexically_normal().generic_string();
  while (clean.size() > 1 && clean.back() == '/') clean.pop_back();
  if (clean == "/usr/include") return true;
  const std::string multiarch = "/usr/include/";
  return clean.rfind(multiarch, 0) == 0 && clean.find("-linux-gnu", multiarch.size()) == clean.size() - 10 && clean.find('/', multiarch.size()) == std::string::npos;
}

inline Found find(const Request& request) {
  Found found = Finder(request).find();
  found.includes.erase(std::remove_if(found.includes.begin(), found.includes.end(), is_system_folder), found.includes.end());
  return found;
}

}  // namespace pluss_cli::finder
