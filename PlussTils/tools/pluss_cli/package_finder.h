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

// The imported targets of the records, by name. `root` is where the library is installed, `here` the folder of the file.
struct Records {
  std::map<std::string, CTarget> targets;
  std::string version;
  std::map<std::string, std::string> variables;

  void read(const fs::path& file, const fs::path& root) {
    const std::string here = file.parent_path().generic_string();
    const auto expand = [&](std::string value) {
      value = replace_all(value, "${_IMPORT_PREFIX}", root.generic_string());
      value = replace_all(value, "${PACKAGE_PREFIX_DIR}", root.generic_string());
      value = replace_all(value, "${CMAKE_CURRENT_LIST_DIR}", here);
      value = replace_all(value, "${_DIR}", here);
      return value;
    };
    for (const Command& command : commands_of(read_file(file))) {
      const auto& a = command.args;
      if (command.name == "add_library" && a.size() >= 2) {
        CTarget& target = targets[a[0]];
        if (a.size() >= 3 && a[1] == "ALIAS") target.alias = a[2];
        else if (target.kind.empty()) target.kind = a[1];
      } else if (command.name == "set_target_properties") {
        std::size_t k = 0;
        std::vector<std::string> names;
        while (k < a.size() && a[k] != "PROPERTIES") names.push_back(a[k++]);
        for (++k; k + 1 < a.size(); k += 2) {
          for (const std::string& name : names) targets[name].properties[a[k]] = expand(a[k + 1]);
        }
      } else if (command.name == "set_property" && a.size() >= 4 && a[0] == "TARGET") {
        std::size_t k = 1;
        std::vector<std::string> names;
        while (k < a.size() && a[k] != "APPEND" && a[k] != "PROPERTY" && a[k] != "APPEND_STRING") names.push_back(a[k++]);
        const bool append = k < a.size() && a[k] == "APPEND";
        if (append) ++k;
        if (k + 1 < a.size() && a[k] == "PROPERTY") {
          std::string value;
          for (std::size_t v = k + 2; v < a.size(); ++v) value += (value.empty() ? "" : ";") + expand(a[v]);
          for (const std::string& name : names) {
            std::string& slot = targets[name].properties[a[k + 1]];
            slot = append && !slot.empty() ? slot + ";" + value : value;
          }
        }
      } else if (command.name == "set" && a.size() >= 2) {
        variables[a[0]] = expand(a[1]);
        if (a[0] == "PACKAGE_VERSION" && version.empty() && a[1].find("${") == std::string::npos) version = a[1];
      }
    }
  }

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

  static const std::vector<const char*>& library_folders() {
    static const std::vector<const char*> folders{"lib", "lib64"};
    return folders;
  }

  // ---- libraries in a folder
  std::optional<fs::path> library_file(const fs::path& root, const std::string& base, bool prefer_shared = true) const {
    std::optional<fs::path> shared, archive;
    for (const char* folder : library_folders()) {
      for (const fs::path& dir : {root / folder}) {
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
    for (const char* base : {"lib", "lib64", "share", "lib/cmake", "share/cmake"}) {
      fs::path parent = root / base;
      if (std::string(base) == "lib" || std::string(base) == "lib64" || std::string(base) == "share") parent /= "cmake";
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

  static bool has_package_records(const fs::path& folder) {
    for (const fs::path& file : list_directory(folder)) {
      const std::string name = lower(file.filename().string());
      if (file.extension() == ".cmake" && name.find("target") != std::string::npos) return true;
    }
    return false;
  }

  void read_folder(Records& records, const fs::path& folder, const fs::path& root, Found& found) const {
    for (const fs::path& file : list_directory(folder)) {
      if (file.extension() != ".cmake") continue;
      const std::string name = lower(file.filename().string());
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
      if (target.properties.empty() && target.alias.empty()) continue;
      ++imported;
      only = name;
      const std::string p = lower(part(name)), s = lower(space(name));
      if (s == wanted && p == wanted) exact = name;
      else if (p == wanted && same.empty()) same = name;
    }
    if (!exact.empty()) return {exact};
    if (!same.empty()) return {same};
    // Names like Arrow::arrow_shared and Arrow::arrow_static: the shared one.
    std::string shared, any;
    for (const auto& [name, target] : records.targets) {
      if (target.properties.empty() && target.alias.empty()) continue;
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
    if (pulled_.count(package) != 0) return;
    pulled_.insert(package);
    for (const fs::path& root : roots_) {
      for (const fs::path& folder : package_folders(root, package)) {
        if (!has_package_records(folder)) continue;
        read_folder(records, folder, root, found);
        if (records.get(target_name) != nullptr) return;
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
      found.notes.push_back("no library named " + request_.name + " is in " + (root_ / "lib").string() + ", so only headers are used; if it has one under another name, give 'libs'");
    }
    return true;
  }
};

inline Found find(const Request& request) { return Finder(request).find(); }

}  // namespace pluss_cli::finder
