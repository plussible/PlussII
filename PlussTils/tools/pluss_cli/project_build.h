// Builds a project described by plussmap.toml: generated files, compiles, libraries, programs and tests, as one graph of steps
// run as many at once as the machine takes, the longest chain first, each step skipped when nothing it was made from
// changed. Nothing is written beside the sources; everything goes to the build folder.
#pragma once

#include <algorithm>
#include <chrono>
#include <condition_variable>
#include <deque>
#include <functional>
#include <iomanip>
#include <iostream>
#include <mutex>
#include <queue>
#include <sstream>
#include <thread>

#include "native_build.h"
#include "letpp.h"
#include "package_finder.h"
#include "project_file.h"

namespace pluss_cli::project {

namespace finder = pluss_cli::finder;

// What the build prints while steps run goes out one whole line at a time, under one lock: a step line and the echo of a
// command from another thread must not cut each other in two.
inline std::mutex& output_lock() {
  static std::mutex lock;
  return lock;
}
using native::digest;
using native::Records;
using native::text_of;
using native::ToolResult;

struct BuildOptions {
  bool cross = false;  // building for a [platform.<name>], not for this machine
  fs::path prefix;  // the PlussII download, for the "pluss" dependency
  fs::path pack;    // the third-party libraries (${pack}): PLUSS_DEPS, or the project's own pack
  fs::path build;   // everything built goes here
  std::string profile = "relwithdebinfo";
  std::string compiler, compiler_version, c_compiler, archiver = "ar";
  unsigned jobs = 1;
  bool verbose = false, keep_going = false, quiet = false;
  native::Runner run;
};

// ---- steps ----------------------------------------------------------------------------------------

struct Step {
  std::string label;  // what it is, for progress and for remembering how long it takes
  std::vector<std::size_t> after;
  // Does the work if it is needed. Sets `did` when something was run, `output` to what it said.
  std::function<bool(bool& did, std::string& output)> work;
  double seconds = 1.0;  // how long it took last time, or a guess
};

// Runs the steps, each once its predecessors are done, longest remaining chain first.
class Scheduler {
 public:
  struct Outcome {
    bool ok = true;
    std::size_t ran = 0, current = 0, failed = 0, skipped = 0;
    std::vector<std::pair<std::size_t, std::size_t>> unbuilt;  // a step not attempted, and the failed step behind it
  };

  static Outcome run(std::vector<Step>& steps, unsigned jobs, bool keep_going, bool quiet) {
    const std::size_t n = steps.size();
    std::vector<std::vector<std::size_t>> before(n);
    std::vector<std::size_t> waiting(n, 0);
    for (std::size_t i = 0; i < n; ++i) {
      waiting[i] = steps[i].after.size();
      for (const std::size_t a : steps[i].after) before[a].push_back(i);
    }
    // The priority of a step: its own time and that of the longest chain waiting on it.
    std::vector<double> priority(n, -1.0);
    std::vector<std::size_t> order;
    {
      std::vector<std::size_t> pending = waiting;
      std::deque<std::size_t> open;
      for (std::size_t i = 0; i < n; ++i) {
        if (pending[i] == 0) open.push_back(i);
      }
      while (!open.empty()) {
        const std::size_t i = open.front();
        open.pop_front();
        order.push_back(i);
        for (const std::size_t next : before[i]) {
          if (--pending[next] == 0) open.push_back(next);
        }
      }
      if (order.size() != n) throw Mistake{"the build steps depend on one another in a circle (a generator that needs a target which needs it)"};
      for (auto it = order.rbegin(); it != order.rend(); ++it) {
        double longest = 0.0;
        for (const std::size_t next : before[*it]) longest = std::max(longest, priority[next]);
        priority[*it] = steps[*it].seconds + longest;
      }
    }

    Outcome outcome;
    std::mutex mutex;
    std::condition_variable changed;
    std::priority_queue<std::pair<double, std::size_t>> ready;
    constexpr std::size_t none = static_cast<std::size_t>(-1);
    std::vector<std::size_t> blocked(n, none);  // the failed step a step waits on, when there is one
    std::size_t finished = 0;
    bool stop = false;
    bool advised = false;  // the compiler is too old: said once, not for every step
    for (std::size_t i = 0; i < n; ++i) {
      if (waiting[i] == 0) ready.emplace(priority[i], i);
    }
    const auto finish = [&](std::size_t i, bool ok) {  // with the lock held
      ++finished;
      std::size_t opened = 0;
      for (const std::size_t next : before[i]) {
        if (!ok) blocked[next] = blocked[i] != none ? blocked[i] : i;
        if (--waiting[next] == 0) {
          ready.emplace(priority[next], next);
          ++opened;
        }
      }
      // This thread takes the next ready step itself; others are woken only for the ones beyond it.
      if (finished == n || stop) changed.notify_all();
      else for (std::size_t k = 1; k < std::max<std::size_t>(opened, ready.size()) && k <= jobs; ++k) changed.notify_one();
    };
    const auto worker = [&] {
      std::unique_lock<std::mutex> lock(mutex);
      while (true) {
        changed.wait(lock, [&] { return !ready.empty() || finished == n || stop; });
        if (finished == n || stop) return;
        const std::size_t i = ready.top().second;
        ready.pop();
        if (blocked[i] != none) {
          ++outcome.skipped;
          outcome.unbuilt.emplace_back(i, blocked[i]);
          finish(i, false);
          continue;
        }
        lock.unlock();
        bool did = false;
        std::string output;
        const auto start = std::chrono::steady_clock::now();
        bool ok = false;
        try {
          ok = steps[i].work(did, output);
        } catch (const Mistake& mistake) {
          output += mistake.what + "\n";
        } catch (const std::exception& error) {
          output += std::string(error.what()) + "\n";
        }
        const double took = std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count();
        lock.lock();
        if (did) {
          ++outcome.ran;
          steps[i].seconds = took;
          if (!quiet) {
            std::ostringstream line;
            line << "[" << std::setw(3) << (finished + 1) << "/" << n << "] " << steps[i].label << "\n";
            const std::lock_guard<std::mutex> printing(output_lock());
            std::cerr << line.str();
          }
        } else if (ok) {
          ++outcome.current;
        }
        if (!output.empty()) {
          const std::lock_guard<std::mutex> printing(output_lock());
          std::cerr << output << (output.back() == '\n' ? "" : "\n");
        }
        if (!ok && !advised) {
          if (const std::string advice = native::toolchain_advice(output); !advice.empty()) {
            std::cerr << "pluss: " << advice << "\n";
            advised = true;
          }
        }
        if (!ok) {
          outcome.ok = false;
          ++outcome.failed;
          std::cerr << "pluss: failed: " << steps[i].label << "\n";
          if (!keep_going) stop = true;
        }
        finish(i, ok);
      }
    };
    std::vector<std::thread> workers;
    for (unsigned i = 1; i < std::max(1u, jobs); ++i) workers.emplace_back(worker);
    worker();
    for (auto& w : workers) w.join();
    return outcome;
  }
};

// ---- the plan -------------------------------------------------------------------------------------

struct Artifact {
  std::string name, type;
  fs::path file, cwd;
  std::vector<std::string> args;
  long long timeout = 0;
  bool expect_fail = false;
  bool serial = false;
};

class Planner {
 public:
  Planner(const Project& project, BuildOptions options)
      : project_(project),
        options_(std::move(options)),
        records_(options_.prefix.empty() ? std::string() : options_.prefix.generic_string() + "/", fs::absolute(options_.build) / "state" / "sets") {
    options_.build = fs::absolute(options_.build);
    gen_ = options_.build / "gen";
    clang_ = options_.compiler_version.find("clang") != std::string::npos;
  }

  // What a program using the named libraries is given: their libraries in link order, the definitions they pass on and
  // the other words of its link line. `pluss package` writes the download's description from this.
  struct Consumption {
    std::vector<fs::path> libraries;
    std::vector<std::string> definitions, link;
    std::vector<std::string> toolkits;  // "cuda", "cudnn": found on the machine that uses the package, never carried
  };

  Consumption consumption(const std::vector<std::string>& names) {
    Target user;
    user.name = "a user of the package";
    for (const auto& name : names) {
      const Target* target = project_.target(name);
      if (target != nullptr && (target->type == "static" || target->type == "shared")) user.deps.push_back(name);
    }
    const Needs needs = needs_of(user);
    Consumption out;
    if (needs.cuda) out.toolkits.push_back("cuda");
    if (needs.cudnn) out.toolkits.push_back("cudnn");
    const auto once = [](std::vector<std::string>& list, const std::vector<std::string>& more) {
      for (const auto& item : more) {
        if (std::find(list.begin(), list.end(), item) == list.end()) list.push_back(item);
      }
    };
    once(out.definitions, expanded(project_.all.public_define));
    for (const Target* library : needs.targets) {
      out.libraries.push_back(artifact_of(*library));
      once(out.definitions, expanded(library->settings.public_define));
    }
    for (const Target* library : needs.targets) {
      for (const auto& word : expanded(library->settings.link)) out.link.push_back(word);
      for (const auto& word : expanded(library->settings.public_link)) out.link.push_back(word);
    }
    for (const Dependency* dependency : needs.dependencies) {
      once(out.definitions, expanded(settings_of(*dependency).public_define));
      for (const auto& word : expanded(settings_of(*dependency).public_link)) out.link.push_back(word);
    }
    return out;
  }

  std::string expanded_word(const std::string& word) {
    gen_ = options_.build / "gen";
    return expand(word);
  }

  // Plans the targets named (with all they need), or, when none is, every default target that is not a test.
  std::vector<Artifact> plan(std::vector<std::string> wanted, std::vector<Step>& steps) {
    steps_ = &steps;
    std::error_code made;
    fs::create_directories(options_.build / "lib", made);  // a DLL's import library is written beside nothing else
    if (wanted.empty()) {
      for (const auto& t : project_.targets) {
        if (t.type != "test" && t.by_default) wanted.push_back(t.name);
      }
    }
    std::vector<Artifact> artifacts;
    for (const auto& name : wanted) {
      const Target* target = project_.target(name);
      if (target == nullptr) throw Mistake{"there is no target '" + name + "' (the targets are: " + names() + ")"};
      link_step(*target);
      artifacts.push_back({target->name, target->type, artifact_of(*target),
                           target->cwd.empty() ? fs::path{} : absolute(expand(target->cwd)), expanded(target->args), target->timeout,
                           target->expect_fail, target->serial});
    }
    return artifacts;
  }

  // The compile commands of everything planned, for editors and tools.
  std::string compile_commands() const {
    std::string out = "[\n";
    for (std::size_t i = 0; i < commands_.size(); ++i) {
      out += std::string(i ? ",\n" : "") + " {\"directory\": " + quoted(project_.root.string()) + ", \"file\": " + quoted(commands_[i].first) +
             ", \"arguments\": [";
      for (std::size_t j = 0; j < commands_[i].second.size(); ++j) out += std::string(j ? ", " : "") + quoted(commands_[i].second[j]);
      out += "]}";
    }
    return out + "\n]\n";
  }

 static std::string quote(const std::string& text) { return quoted(text); }

 private:
  static std::string quoted(const std::string& text) {
    std::string out = "\"";
    for (const char c : text) {
      if (c == '"' || c == '\\') out += '\\';
      out += c;
    }
    return out + "\"";
  }

  std::string names() const {
    std::string list;
    std::size_t shown = 0;
    for (const auto& t : project_.targets) {
      if (shown == 30) return list + ", and " + std::to_string(project_.targets.size() - shown) + " more";
      list += (list.empty() ? "" : ", ") + t.name;
      ++shown;
    }
    return list;
  }

  // A library several others need is named once, at its last place, which is the one that satisfies them all.
  static void last_of_each_library(std::vector<std::string>& words) {
    const auto library = [](const std::string& word) {
      const auto ends = [&](const char* suffix) {
        const std::size_t n = std::char_traits<char>::length(suffix);
        return word.size() > n && word.compare(word.size() - n, n, suffix) == 0;
      };
      return word.rfind("-l", 0) == 0 || (word.rfind("-", 0) != 0 && (ends(".a") || ends(".lib") || ends(".dylib") || ends(".so")));
    };
    std::set<std::string> seen;
    std::vector<std::string> kept;
    for (auto word = words.rbegin(); word != words.rend(); ++word) {
      if (!library(*word) || seen.insert(*word).second) kept.push_back(std::move(*word));
    }
    words.assign(std::make_move_iterator(kept.rbegin()), std::make_move_iterator(kept.rend()));
  }

  // ${project}, ${build}, ${gen}, ${pack}, ${env:NAME}, ${target:name}
  std::string expand(const std::string& text) {
    std::string out;
    for (std::size_t i = 0; i < text.size();) {
      if (text.compare(i, 2, "${") != 0) {
        out += text[i++];
        continue;
      }
      const std::size_t end = text.find('}', i);
      if (end == std::string::npos) throw Mistake{"'" + text + "': a ${ is not closed"};
      const std::string name = text.substr(i + 2, end - i - 2);
      if (name == "project") {
        out += project_.root.string();
      } else if (name == "build") {
        out += options_.build.string();
      } else if (name == "pack") {
        if (options_.pack.empty()) throw Mistake{"'" + text + "': there is no [pack], and PLUSS_DEPS does not name the third-party libraries"};
        out += options_.pack.generic_string();
      } else if (name == "gen") {
        out += gen_.string();
      } else if (name == "compiler-id" || name == "compiler-version") {
        out += compiler_part(name == "compiler-id");
      } else if (name.rfind("env:", 0) == 0) {
        const std::size_t otherwise = name.find(":-");  // ${env:NAME:-used when NAME is not set}
        const std::string variable = name.substr(4, otherwise == std::string::npos ? std::string::npos : otherwise - 4);
        const char* value = std::getenv(variable.c_str());
        if (value != nullptr && *value != '\0') out += value;
        else if (otherwise != std::string::npos) out += name.substr(otherwise + 2);
        else throw Mistake{"the project file uses ${" + name + "}, and the environment variable " + variable + " is not set"};
      } else if (name.rfind("target:", 0) == 0) {
        const Target* target = project_.target(name.substr(7));
        if (target == nullptr) throw Mistake{"'" + text + "' names a target that does not exist"};
        out += artifact_of(*target).string();
      } else {
        throw Mistake{"'" + text + "': ${" + name + "} is not known (${project}, ${build}, ${gen}, ${pack}, ${env:NAME}, ${target:name}, ${compiler-id}, ${compiler-version})"};
      }
      i = end + 1;
    }
    return out;
  }

  // "Apple clang version 17.0.0 ..." or "g++ (Ubuntu ...) 13.3.0": the compiler's name and its version number.
  std::string compiler_part(bool id) const {
    const std::string line = options_.compiler_version.substr(0, options_.compiler_version.find('\n'));
    if (id) return line.find("Apple") != std::string::npos ? "AppleClang" : line.find("clang") != std::string::npos ? "Clang" : "GNU";
    for (std::size_t i = 0; i < line.size(); ++i) {
      if (!std::isdigit(static_cast<unsigned char>(line[i])) || (i != 0 && line[i - 1] != ' ')) continue;
      const std::string number = line.substr(i, line.find_first_not_of("0123456789.", i) - i);
      if (number.find('.') != std::string::npos) return number;
    }
    return "unknown";
  }

  // A library named inside the pack must exist there: a PLUSS_DEPS folder without one is said now, not as a linker error after the build.
  void require_in_pack(const std::string& word) const {
    if (options_.pack.empty()) return;
    const std::string root = options_.pack.generic_string() + "/";
    if (word.compare(0, root.size(), root) != 0) return;
    const fs::path file = fs::path(word).lexically_normal();
    const std::string extension = file.extension().string();
    if (extension != ".a" && extension != ".lib" && extension != ".so" && extension != ".dylib") return;
    std::error_code ec;
    if (fs::exists(file, ec)) return;
    throw Mistake{"the third-party library " + file.filename().string() + " is not in " + options_.pack.string() +
                  (std::getenv("PLUSS_DEPS") != nullptr ? " (named by PLUSS_DEPS); unset PLUSS_DEPS to use the project's own pack, or add the library there" : "")};
  }

  std::vector<std::string> expanded(const std::vector<std::string>& items) {
    std::vector<std::string> out;
    for (const auto& item : items) out.push_back(expand(item));
    return out;
  }

  fs::path absolute(const std::string& path) const {
    const fs::path given(path);
    return (given.is_absolute() ? given : project_.root / given).lexically_normal();
  }

  fs::path artifact_of(const Target& target) const {
#if defined(_WIN32)
    if (target.type == "static") return options_.build / "lib" / (target.name + ".lib");
    if (target.type == "shared") return options_.build / "bin" / (target.name + ".dll");  // beside the programs that load it
    if (target.type == "module") return options_.build / "bin" / (target.name + ".pyd");  // a module another program loads, by its own name
    return options_.build / "bin" / (target.name + ".exe");
#else
    if (target.type == "static") return options_.build / "lib" / ("lib" + target.name + ".a");
    if (target.type == "module") return options_.build / "lib" / (target.name + ".so");  // a module another program loads, by its own name
    if (target.type == "shared") {
#if defined(__APPLE__)
      return options_.build / "lib" / ("lib" + target.name + ".dylib");
#else
      return options_.build / "lib" / ("lib" + target.name + ".so");
#endif
    }
    return options_.build / "bin" / target.name;
#endif
  }

  // Everything a target depends on, however far, each before the ones it needs: the order a link wants.
  struct Needs {
    std::vector<const Target*> targets;
    std::vector<const Dependency*> dependencies;
    bool pluss = false;
    bool cuda = false, cudnn = false;
  };

  static bool has_kernels(const Target& target) {
    return std::any_of(target.sources.begin(), target.sources.end(),
                       [](const std::string& s) { return s.size() > 3 && s.compare(s.size() - 3, 3, ".cu") == 0; });
  }

  Needs needs_of(const Target& target) const {
    Needs needs;
    std::set<std::string> seen;
    std::vector<const Target*> targets;
    std::vector<const Dependency*> dependencies;
    std::function<void(const Target&)> visit = [&](const Target& from) {
      for (auto it = from.deps.rbegin(); it != from.deps.rend(); ++it) {
        if (*it == "pluss" && project_.target(*it) == nullptr) {  // a target of the project's own takes the name
          needs.pluss = true;
        } else if ((*it == "cuda" || *it == "cudnn") && project_.target(*it) == nullptr) {
          (*it == "cuda" ? needs.cuda : needs.cudnn) = true;
        } else if (seen.insert(*it).second) {
          if (const Dependency* external = project_.dependency(*it)) {
            dependencies.push_back(external);
          } else {
            const Target* library = project_.target(*it);
            visit(*library);
            targets.push_back(library);
            needs.cuda = needs.cuda || has_kernels(*library);
          }
        }
      }
    };
    visit(target);
    needs.cuda = needs.cuda || has_kernels(target);
    needs.targets.assign(targets.rbegin(), targets.rend());
    needs.dependencies.assign(dependencies.rbegin(), dependencies.rend());
    return needs;
  }

  // What an external dependency adds, with pkg-config asked when it is named.
  const Settings& settings_of(const Dependency& dependency) {
    if (const auto found = external_.find(dependency.name); found != external_.end()) return found->second;
    Settings settings = dependency.settings;
    if (!dependency.prefix.empty()) {
      fs::path prefix = expand(dependency.prefix);
      if (prefix.is_relative()) prefix = project_.root / prefix;  // a relative folder is read from the project's own folder
      std::error_code ec;
      const std::string upper = [&] {
        std::string name = dependency.name;
        for (char& c : name) c = std::isalnum(static_cast<unsigned char>(c)) ? static_cast<char>(std::toupper(static_cast<unsigned char>(c))) : '_';
        return name;
      }();
      if (!fs::is_directory(prefix, ec)) {
        if (!dependency.optional) {
          throw Mistake{"dependency '" + dependency.name + "': the folder '" + prefix.string() + "' does not exist. Set 'prefix' (or the "
                        "environment variable it uses) to where the library is installed, or add optional = true to build without it"};
        }
        settings = Settings{};
        settings.public_define.push_back("PLUSS_HAVE_" + upper + "=0");
        return external_.emplace(dependency.name, std::move(settings)).first->second;
      }
      if (dependency.libs.empty()) {
        // Only the folder is given: what the library installed says what it needs.
        finder::Request request;
        request.name = dependency.name;
        request.prefix = prefix;
        request.components = dependency.components;
        finder::Found found;
        try {
          found = finder::find(request);
        } catch (const finder::NotFound& error) {
          if (dependency.optional) {
            settings = Settings{};
            settings.public_define.push_back("PLUSS_HAVE_" + upper + "=0");
            return external_.emplace(dependency.name, std::move(settings)).first->second;
          }
          throw Mistake{"dependency '" + dependency.name + "': " + error.what()};
        }
        if (!dependency.version.empty()) {
          if (found.version.empty()) throw Mistake{"dependency '" + dependency.name + "': 'version' is set, but the files in '" + prefix.string() + "' do not say which version it is"};
          check_version(dependency, found.version);
        }
        for (const auto& item : found.includes) settings.public_include.push_back(item);
        for (const auto& item : found.defines) settings.public_define.push_back(item);
        for (const auto& item : found.flags) settings.public_flags.push_back(item);
        for (const auto& item : found.link) settings.public_link.push_back(item);
        for (const auto& note : found.notes) std::cerr << "pluss: dependency '" << dependency.name << "': " << note << "\n";
        settings.public_define.push_back("PLUSS_HAVE_" + upper + "=1");
        return external_.emplace(dependency.name, std::move(settings)).first->second;
      }
      if (fs::is_directory(prefix / "include", ec)) settings.public_include.push_back((prefix / "include").generic_string());
      std::vector<fs::path> libraries;
      for (const char* folder : {"lib", "lib64"}) {
        if (fs::is_directory(prefix / folder, ec)) libraries.push_back(prefix / folder);
      }
#if defined(_WIN32)
      for (const auto& name : dependency.libs) {
        fs::path file = prefix / "lib" / (name + ".lib");
        settings.public_link.push_back(fs::exists(file, ec) ? file.generic_string() : name + ".lib");
      }
#else
      for (const auto& folder : libraries) {
        settings.public_link.push_back("-L" + folder.generic_string());
        settings.public_link.push_back("-Wl,-rpath," + folder.generic_string());
      }
      for (const auto& name : dependency.libs) settings.public_link.push_back("-l" + name);
#endif
      settings.public_define.push_back("PLUSS_HAVE_" + upper + "=1");
    }
    if (!dependency.pkg_config.empty()) {
      const auto ask = [&](const std::string& what) {
        const ToolResult answer = options_.run({"pkg-config", what, dependency.pkg_config});
        if (answer.code != 0) {
          throw Mistake{"dependency '" + dependency.name + "': pkg-config does not find '" + dependency.pkg_config + "'\n" + answer.output};
        }
        return answer.output;
      };
      if (!dependency.version.empty()) check_version(dependency, ask("--modversion"));
      std::istringstream cflags(ask("--cflags")), libs(ask("--libs"));
      for (std::string flag; cflags >> flag;) {
        if (flag.rfind("-I", 0) == 0) settings.public_include.push_back(flag.substr(2));
        else settings.public_flags.push_back(flag);
      }
      for (std::string flag; libs >> flag;) settings.public_link.push_back(flag);
    }
    return external_.emplace(dependency.name, std::move(settings)).first->second;
  }

  static void check_version(const Dependency& dependency, const std::string& found) {
    const auto numbers = [](const std::string& text) {
      std::vector<long> parts;
      std::string number;
      for (const char c : text + ".") {
        if (std::isdigit(static_cast<unsigned char>(c))) {
          number += c;
        } else if (!number.empty()) {
          parts.push_back(std::stol(number));
          number.clear();
        }
      }
      return parts;
    };
    std::string wanted = dependency.version, op = ">=";
    for (const char* candidate : {">=", "<=", "==", ">", "<", "="}) {
      if (wanted.rfind(candidate, 0) == 0) {
        op = candidate;
        wanted = wanted.substr(std::string(candidate).size());
        break;
      }
    }
    const auto have = numbers(found), want = numbers(wanted);
    const int order = have < want ? -1 : (have > want ? 1 : 0);
    const bool fine = (op == ">=" && order >= 0) || (op == "<=" && order <= 0) || (op == ">" && order > 0) || (op == "<" && order < 0) ||
                      ((op == "=" || op == "==") && order == 0);
    if (!fine) {
      std::string version = found;
      while (!version.empty() && std::isspace(static_cast<unsigned char>(version.back()))) version.pop_back();
      throw Mistake{"dependency '" + dependency.name + "' needs version " + dependency.version + "; the installed one is " + version};
    }
  }

  const native::Sdk& sdk() {
    if (!sdk_) {
      std::string why;
      if (options_.cross) throw Mistake{"\"pluss\" is the PlussII download for this machine; it cannot be used with --platform"};
      if (options_.prefix.empty()) throw Mistake{"the project depends on \"pluss\", and this pluss is not inside a PlussII download"};
      sdk_ = native::SdkReader::read(options_.prefix, why);
      if (!sdk_) throw Mistake{"the PlussII download cannot be used: " + why};
    }
    return *sdk_;
  }

  // ---- the CUDA toolkit and cuDNN, looked for once, when a target needs them

  const toolkit::Cuda& cuda() {
    if (!cuda_) {
      std::string why;
      cuda_ = toolkit::find_cuda(why);
      if (!cuda_) throw Mistake{why};
      cuda_version_ = options_.run({cuda_->nvcc, "--version"}).output;
    }
    return *cuda_;
  }

  // What a target's own CUDA needs add (a PlussII download built for GPUs brings its own with sdk()).
  struct Gpu {
    std::vector<std::string> compile, link;
  };

  Gpu gpu_of(const Needs& needs) {
    Gpu out;
    const auto add = [&](const std::string& include, const std::vector<std::string>& link) {
      if (!include.empty()) out.compile.insert(out.compile.end(), {"-isystem", include});
      out.link.insert(out.link.end(), link.begin(), link.end());
    };
    if (needs.cuda) add(cuda().include, cuda().link);
    if (needs.cudnn) {
      std::string why;
      const auto cudnn = toolkit::find_cudnn(why);
      if (!cudnn) throw Mistake{why};
      add(cudnn->include, cudnn->link);
    }
    return out;
  }

  // ---- generators

  // The steps a target's compiles must wait for: every generator that needs no built program, and those it names.
  std::vector<std::size_t> generated_for(const Target& target) {
    std::vector<std::size_t> after;
    std::set<std::string> named(target.needs.begin(), target.needs.end());
    for (const Target* library : needs_of(target).targets) named.insert(library->needs.begin(), library->needs.end());
    for (const auto& generator : project_.generators) {
      if (named.count(generator.name) != 0 || programs_used(generator).empty()) after.push_back(generator_step(generator));
    }
    return after;
  }

  std::vector<const Target*> programs_used(const Generator& generator) const {
    std::vector<const Target*> used;
    for (const auto& word : generator.command) {
      for (std::size_t at = word.find("${target:"); at != std::string::npos; at = word.find("${target:", at + 1)) {
        const std::size_t end = word.find('}', at);
        if (end == std::string::npos) break;
        if (const Target* target = project_.target(word.substr(at + 9, end - at - 9))) used.push_back(target);
      }
    }
    return used;
  }

  std::size_t generator_step(const Generator& generator) {
    if (const auto found = generator_steps_.find(generator.name); found != generator_steps_.end()) {
      if (found->second == kPlanning) throw Mistake{"generator '" + generator.name + "' needs a target which needs the generator"};
      return found->second;
    }
    generator_steps_[generator.name] = kPlanning;
    Step step;
    step.label = "generate " + generator.name;
    step.seconds = 0.5;
    for (const Target* program : programs_used(generator)) step.after.push_back(link_step(*program));
    std::vector<fs::path> inputs, outputs;
    for (const auto& input : generator.inputs) inputs.push_back(absolute(expand(input)));
    for (const auto& output : generator.outputs) {
      const std::string text = expand(output);
      const fs::path path(text);
      outputs.push_back(path.is_absolute() ? path.lexically_normal() : (gen_ / path).lexically_normal());
    }
    std::vector<std::string> command = expanded(generator.command);
#if defined(_WIN32)
    if (!command.empty() && command.front() == "python3") command.front() = "python";  // its name on Windows
#endif
    const fs::path template_file = generator.template_file.empty() ? fs::path{} : absolute(expand(generator.template_file));
    std::map<std::string, std::string> values;
    for (const auto& [key, value] : generator.values) values[key] = expand(value);
    for (const Target* program : programs_used(generator)) inputs.push_back(artifact_of(*program));
    if (!template_file.empty()) inputs.push_back(template_file);
    std::string how;
    for (const auto& word : command) how += word + "\n";
    for (const auto& [key, value] : values) how += key + "=" + value + "\n";
    for (const auto& output : outputs) how += output.string() + "\n";
    for (const auto& input : inputs) how += "<- " + input.string() + "\n";  // an input added to the list is watched from then on
    const fs::path stamp = options_.build / "state" / ("generate-" + generator.name);
    step.work = [this, command, template_file, values, inputs, outputs, stamp, how = digest(how), name = generator.name](bool& did, std::string& output) {
      std::error_code ec;
      bool current = text_of(fs::path(stamp.string() + ".how")) == how && records_.current(stamp);
      for (const auto& made : outputs) current = current && fs::is_regular_file(made, ec);
      if (current) return true;
      for (const auto& made : outputs) fs::create_directories(made.parent_path(), ec);
      did = true;
      fs::create_directories(stamp.parent_path(), ec);
      const auto started = Records::start(stamp);
      if (!template_file.empty()) {
        std::string text = text_of(template_file);
        if (text.empty()) {
          output = "the template " + template_file.string() + " is missing or empty\n";
          return false;
        }
        for (const auto& [key, value] : values) {
          text = native::replace_all(text, "@" + key + "@", value);
          text = native::replace_all(text, "${" + key + "}", value);
        }
        write_if_different(outputs.front(), text);
      } else {
        const ToolResult done = options_.run(command);
        output = done.output;
        if (done.code != 0) return false;
      }
      std::vector<std::string> files;
      for (const auto& input : inputs) files.push_back(input.string());
      for (const auto& made : outputs) {
        records_.forget(made.string());
        if (!fs::is_regular_file(made, ec)) {
          output += "generator '" + name + "' did not make " + made.string() + "\n";
          return false;
        }
      }
      std::ofstream(stamp, std::ios::trunc) << how;
      std::ofstream(stamp.string() + ".how", std::ios::trunc) << how;
      records_.forget(stamp.string());
      records_.remember(stamp, stamp, files, started);
      return true;
    };
    steps_->push_back(std::move(step));
    return generator_steps_[generator.name] = steps_->size() - 1;
  }

  static void write_if_different(const fs::path& file, const std::string& text) {
    std::error_code ec;
    if (fs::is_regular_file(file, ec) && text_of(file) == text) return;  // what depends on it is then left alone
    std::ofstream(file, std::ios::binary | std::ios::trunc) << text;
  }

  // ---- compiling

  struct Flags {
    std::vector<std::string> cxx;     // for C++
    std::vector<std::string> objcxx;  // added for Objective-C++
    std::vector<std::string> c;       // for C and Objective-C
    std::vector<std::string> cuda;    // added for CUDA, which is otherwise given the C++ flags
  };

  Flags flags_of(const Target& target) {
    const Needs needs = needs_of(target);
    std::vector<std::string> shared;
    if (options_.profile == "release") shared = {"-O3", "-DNDEBUG"};
    else if (options_.profile == "debug") shared = {"-g"};
    else if (options_.profile == "relwithdebinfo") shared = {"-O2", "-g", "-DNDEBUG"};
    else if (project_.profiles.count(options_.profile) == 0) {
      throw Mistake{"there is no profile '" + options_.profile + "' (debug, release, relwithdebinfo, or a [profile.<name>])"};
    }
#if !defined(__APPLE__) && !defined(_WIN32)
    shared.push_back("-fPIC");
#endif
    for (const auto& flag : native::system_flags()) shared.push_back(flag);
    std::set<std::string> defined;
    const auto define = [&](const std::vector<std::string>& list) {
      for (const auto& item : list) {
        const std::string flag = "-D" + expand(item);
        if (defined.insert(flag).second) shared.push_back(flag);
      }
    };
    std::set<std::string> searched;
    const auto include = [&](const std::vector<std::string>& list, bool system) {
      for (const auto& item : list) {
        const fs::path folder = absolute(expand(item));
        if (!searched.insert(folder.string()).second) continue;
        if (system) shared.insert(shared.end(), {"-isystem", folder.string()});
        else shared.push_back("-I" + folder.string());
      }
    };
    const auto extra = [&](const std::vector<std::string>& list) {
      for (const auto& item : list) shared.push_back(expand(item));
    };
    const Settings& own = target.settings;
    const Settings& all = project_.all;
    include(own.include, false);
    include(own.public_include, false);
    include(all.include, false);
    include(all.public_include, false);
    if (!project_.generators.empty()) include({gen_.string()}, false);
    define(all.define);
    define(all.public_define);
    define(own.define);
    define(own.public_define);
    extra(all.flags);
    extra(all.public_flags);
    extra(own.flags);
    extra(own.public_flags);
    for (const Target* library : needs.targets) {
      include(library->settings.public_include, false);
      define(library->settings.public_define);
      extra(library->settings.public_flags);
    }
    for (const Dependency* dependency : needs.dependencies) {
      const Settings& settings = settings_of(*dependency);
      include(settings.public_include, true);
      define(settings.public_define);
      extra(settings.public_flags);
    }
    if (needs.pluss) {
      // A program that uses PlussII and Torch together gets the switch PlussII's Torch bridge looks for.
      const auto torch = std::find_if(needs.dependencies.begin(), needs.dependencies.end(), [](const Dependency* d) {
        std::string name = d->name;
        for (char& c : name) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
        return name == "torch" || name == "libtorch";
      });
      if (torch != needs.dependencies.end()) shared.push_back("-DPLUSS_ENABLE_TORCH=1");
      for (const auto& definition : sdk().definitions) shared.push_back("-D" + definition);
      for (const auto& folder : sdk().includes) shared.insert(shared.end(), {"-isystem", folder});
    }
    for (const auto& word : gpu_of(needs).compile) shared.push_back(word);
    if (const auto profile = project_.profiles.find(options_.profile); profile != project_.profiles.end()) {
      include(profile->second.include, false);
      define(profile->second.define);
      extra(profile->second.flags);
    }
    Flags flags;
    flags.cxx = {"-std=" + (target.standard.empty() ? project_.standard : target.standard)};
    flags.cxx.insert(flags.cxx.end(), shared.begin(), shared.end());
    for (const auto& word : native::compile_words_of_variable("CXXFLAGS")) flags.cxx.push_back(word);
    for (const auto& item : all.objcxx_flags) flags.objcxx.push_back(expand(item));
    for (const auto& item : own.objcxx_flags) flags.objcxx.push_back(expand(item));
    for (const auto& item : all.cuda_flags) flags.cuda.push_back(expand(item));
    for (const auto& item : own.cuda_flags) flags.cuda.push_back(expand(item));
    flags.c = shared;
    for (const auto& word : native::compile_words_of_variable("CFLAGS")) flags.c.push_back(word);
    return flags;
  }

  std::vector<fs::path> sources_of(const Target& target) {
    std::vector<fs::path> files;
    std::set<std::string> taken;
    std::vector<std::string> excluded;
    for (const auto& pattern : target.exclude) excluded.push_back(absolute(expand(pattern)).generic_string());
    for (const auto& pattern : target.sources) {
      const std::string full = absolute(expand(pattern)).generic_string();
      const std::size_t wild = full.find_first_of("*?");
      std::vector<std::string> found;
      if (wild == std::string::npos) {
        std::error_code ec;
        // A generated source does not exist yet; any other file named must.
        if (!fs::is_regular_file(full, ec) && full.rfind(gen_.generic_string(), 0) != 0) {
          throw Mistake{"target '" + target.name + "': there is no file " + full};
        }
        found.push_back(full);
      } else {
        const std::string base = full.substr(0, full.rfind('/', wild));
        for (const auto& file : listing(base)) {
          if (matches(full, file)) found.push_back(file);
        }
        if (found.empty()) throw Mistake{"target '" + target.name + "': no file matches " + pattern};
      }
      for (const auto& file : found) {
        const bool skip = std::any_of(excluded.begin(), excluded.end(), [&](const std::string& e) { return matches(e, file); });
        if (!skip && taken.insert(file).second) files.emplace_back(file);
      }
    }
    if (files.empty()) throw Mistake{"target '" + target.name + "' has no sources left after 'exclude'"};
    return files;
  }

  const std::vector<std::string>& listing(const std::string& folder) {
    if (const auto found = listings_.find(folder); found != listings_.end()) return found->second;
    std::vector<std::string> files;
    std::error_code ec;
    for (fs::recursive_directory_iterator it(folder, fs::directory_options::skip_permission_denied, ec), end; !ec && it != end; it.increment(ec)) {
      const std::string name = it->path().filename().string();
      if (it->is_directory(ec) && (name == ".git" || it->path() == options_.build)) {
        it.disable_recursion_pending();
        continue;
      }
      if (it->is_regular_file(ec)) files.push_back(it->path().generic_string());
    }
    std::sort(files.begin(), files.end());
    return listings_.emplace(folder, std::move(files)).first->second;
  }

  // A header parsed once and reused by every C++ source built with the same flags.
  struct Header {
    std::size_t step;
    fs::path include, built;
  };

  std::optional<Header> header_for(const Target& target, const Flags& flags, const std::vector<std::size_t>& generated) {
    std::string text;
    const bool pluss = needs_of(target).pluss;
    if (target.pch == "pluss" || (!target.has_pch_key && pluss)) {
      text = "#include <pluss/pluss.h>\n";
    } else if (!target.pch.empty() && target.pch != "none") {
      text = "#include \"" + absolute(expand(target.pch)).string() + "\"\n";
    } else {
      return std::nullopt;
    }
    std::string identity = options_.compiler + options_.compiler_version + text + (pluss ? sdk().stamp : std::string());
    for (const auto& flag : flags.cxx) identity += "\n" + flag;
    identity = digest(identity);
    if (const auto found = headers_.find(identity); found != headers_.end()) return found->second;
    const fs::path folder = options_.build / "pch" / identity;
    const fs::path include = folder / "precompiled.hxx";
    const fs::path built = folder / (clang_ ? "precompiled.hxx.pch" : "precompiled.hxx.gch");
    std::error_code ec;
    fs::create_directories(folder, ec);
    write_if_different(include, text);
    std::vector<std::string> command{options_.compiler};
    command.insert(command.end(), flags.cxx.begin(), flags.cxx.end());
    const fs::path listed = folder / "precompiled.d";
    const fs::path staged = folder / "precompiled.tmp";
    command.insert(command.end(), {"-MD", "-MF", listed.string(), "-x", "c++-header", include.string(), "-o", staged.string()});
    Step step;
    step.label = "precompile headers for " + target.name;
    step.after = generated;
    step.seconds = 5.0;
    step.work = [this, command, built, include, listed, staged](bool& did, std::string& output) {
      if (records_.current(built)) return true;
      did = true;
      if (options_.verbose) say(command);
      std::error_code failed;
      fs::create_directories(built.parent_path(), failed);
      const auto started = Records::start(built);
      const ToolResult done = options_.run(command);
      output = done.output;
      if (done.code != 0) {
        fs::remove(staged, failed);
        fs::remove(built, failed);
        return false;
      }
      fs::rename(staged, built, failed);
      records_.forget(built.string());
      records_.remember(built, include, native::dependencies_in(text_of(listed)), started);
      return !failed;
    };
    steps_->push_back(std::move(step));
    return headers_.emplace(identity, Header{steps_->size() - 1, include, built}).first->second;
  }

  // ---- one target

  std::size_t link_step(const Target& target) {
    if (const auto found = link_steps_.find(target.name); found != link_steps_.end()) {
      if (found->second == kPlanning) throw Mistake{"target '" + target.name + "' needs a generator which needs the target"};
      return found->second;
    }
    link_steps_[target.name] = kPlanning;
    const Needs needs = needs_of(target);
    const Flags flags = flags_of(target);
    const std::vector<std::size_t> generated = generated_for(target);
    std::vector<std::size_t> after = generated;
    for (const Target* library : needs.targets) after.push_back(link_step(*library));

    const std::vector<fs::path> sources = sources_of(target);
    const std::optional<Header> header = header_for(target, flags, generated);
    const auto includes = include_folders();  // worked out here: the steps run at once, and expand() is not for that
    std::vector<fs::path> objects;
    bool objc = false;
    for (const auto& source : sources) {
      const std::string extension = source.extension().string();
      const bool is_c = extension == ".c" || extension == ".m";
      const bool is_objc = extension == ".mm" || extension == ".m";
      const bool is_cuda = extension == ".cu";
      objc = objc || is_objc;
      const fs::path object = options_.build / "obj" / target.name / (source.stem().string() + "-" + digest(source.generic_string()) + ".o");
      objects.push_back(object);
      std::vector<std::string> command{is_c ? options_.c_compiler : options_.compiler};
      // nvcc hands the C++ compiler whatever it does not know itself, so the C++ flags are given to it as they are.
      if (is_cuda) command = {cuda().nvcc, "-forward-unknown-to-host-compiler", "-ccbin=" + options_.compiler};
      const auto& base = is_c ? flags.c : flags.cxx;
      command.insert(command.end(), base.begin(), base.end());
      if (is_cuda) {  // nvcc knows the standards by their plain names only
        for (auto& word : command) {
          if (word.rfind("-std=gnu++", 0) == 0) word = "-std=c++" + word.substr(10);
        }
      }
      if (is_objc) command.insert(command.end(), flags.objcxx.begin(), flags.objcxx.end());
      if (is_cuda) {
        command.insert(command.end(), flags.cuda.begin(), flags.cuda.end());
        command.insert(command.end(), {"-x", "cu"});
      }
      const bool with_header = header && !is_c && !is_objc && !is_cuda;
      if (with_header) command.insert(command.end(), {"-Winvalid-pch", "-include", header->include.string()});
      fs::path input = source;
      if (letpp::is_source(source)) {
        input = gen_ / "pls" / target.name / (object.stem().string() + ".cpp");
        command.insert(command.end(), {"-iquote", source.parent_path().string()});
      }
      commands_.emplace_back(input.string(), command);
      commands_.back().second.insert(commands_.back().second.end(), {"-c", input.string(), "-o", object.string()});

      std::string identity = options_.compiler_version + (needs.pluss ? sdk().stamp : std::string()) + (is_cuda ? cuda_version_ : std::string());
      for (const auto& word : command) identity += "\n" + word;
      identity = digest(identity);
      Step step;
      std::error_code ec;
      const fs::path shown = fs::relative(source, project_.root, ec);
      step.label = "compile " + target.name + ": " + (ec || shown.empty() ? source.string() : shown.generic_string());
      step.after = generated;
      if (with_header) step.after.push_back(header->step);
      step.seconds = 2.0 + static_cast<double>(fs::file_size(source, ec)) / 20000.0 * (ec ? 0.0 : 1.0);
      step.work = [this, command, source, input, shown, object, identity, header = with_header ? header->built : fs::path{}, user = &target, includes](
                      bool& did, std::string& output) {
        if (source != input) {
          try {
            letpp::generate(source, input, (shown.empty() ? source : shown).generic_string());
          } catch (const std::exception& error) {
            output = std::string(error.what()) + "\n";
            return false;
          }
        }
        const std::string how = digest(identity + (header.empty() ? std::string() : records_.digest_of(Records::key_of(header).string())));
        const fs::path how_file = fs::path(object.string() + ".how");
        if (text_of(how_file) == how && records_.current(object)) return true;
        did = true;
        std::error_code failed;
        fs::create_directories(object.parent_path(), failed);
        const fs::path listed = fs::path(object.string() + ".d");
        const fs::path staged = fs::path(object.string() + ".tmp.o");  // nvcc wants an object's name to end as one
        std::vector<std::string> full = command;
        full.insert(full.end(), {"-MD", "-MF", listed.string(), "-c", input.string(), "-o", staged.string()});
        if (options_.verbose) say(full);
        const auto started = Records::start(object);
        const ToolResult done = options_.run(full);
        output = done.output;
        if (done.code != 0) {
          output += owners_of_missing(output, user, includes);
          output += untracked_note(source);
          fs::remove(staged, failed);
          fs::remove(object, failed);
          return false;
        }
        fs::rename(staged, object, failed);
        if (failed) return false;
        records_.forget(object.string());
        records_.remember(object, input, native::dependencies_in(text_of(listed)), started);
        std::ofstream(how_file, std::ios::trunc) << how;
        return true;
      };
      steps_->push_back(std::move(step));
      after.push_back(steps_->size() - 1);
    }

    Step step = target.type == "static" ? archive(target, objects) : link(target, needs, objects, flags, objc);
    step.after = after;
    steps_->push_back(std::move(step));
    return link_steps_[target.name] = steps_->size() - 1;
  }

  using IncludeFolders = std::vector<std::pair<const Target*, fs::path>>;

  std::shared_ptr<const IncludeFolders> include_folders() {
    if (!include_folders_) {
      auto found = std::make_shared<IncludeFolders>();
      for (const Target& target : project_.targets) {
        for (const auto* list : {&target.settings.public_include, &target.settings.include}) {
          for (const auto& folder : *list) {
            try {
              found->emplace_back(&target, absolute(expand(folder)));
            } catch (const Mistake&) {
              // a folder this build cannot name is no place to look
            }
          }
        }
      }
      include_folders_ = std::move(found);
    }
    return include_folders_;
  }

  // Said under a failed compile: a pattern picks up a half-written file as readily as a finished one.
  std::string untracked_note(const fs::path& source) const {
    const std::string root = project_.root.string();
    if (options_.run({"git", "-C", root, "rev-parse", "--is-inside-work-tree"}).code != 0) return {};
    if (options_.run({"git", "-C", root, "ls-files", "--error-unmatch", "--", source.string()}).code == 0) return {};
    return "pluss: " + source.string() + " is not tracked by git; a pattern in the project file picked it up\n";
  }

  // What to add to a compiler's "file not found": the target whose folders hold the header, when another one does.
  std::string owners_of_missing(const std::string& output, const Target* user, const std::shared_ptr<const IncludeFolders>& includes) const {
    std::string header;
    if (std::size_t end = output.find("' file not found"); end != std::string::npos) {  // clang
      const std::size_t start = output.rfind('\'', end - 1);
      if (start != std::string::npos) header = output.substr(start + 1, end - start - 1);
    } else if (end = output.find(": No such file or directory"); end != std::string::npos) {  // GCC
      const std::size_t start = output.rfind("fatal error: ", end);
      if (start != std::string::npos) header = output.substr(start + 13, end - start - 13);
    }
    if (header.empty()) return {};
    std::error_code ec;
    for (const auto& [owner, folder] : *includes) {
      if (owner == user || !fs::is_regular_file(folder / header, ec)) continue;
      std::string said = "pluss: " + header + " belongs to target " + owner->name + ", which " + user->name + " does not depend on";
      const Needs needs = needs_of(*owner);
      if (std::find(needs.targets.begin(), needs.targets.end(), user) != needs.targets.end()) {
        said += " (and cannot: " + owner->name + " depends on " + user->name + ", so adding it would make a circle)";
      }
      return said + "\n";
    }
    return {};
  }

  void say(const std::vector<std::string>& command) {
    std::string line = " ";
    for (const auto& word : command) line += " " + word;
    line += "\n";
    const std::lock_guard<std::mutex> lock(output_lock());
    std::cerr << line;
  }

  // A step that makes one file from others: run again when the command or any input's own record changed.
  Step combine(const std::string& label, const fs::path& made, std::vector<std::string> command, const std::vector<fs::path>& inputs,
               std::vector<std::string> list_words, bool remove_first) {
    Step step;
    step.label = label;
    step.work = [this, made, command, inputs, list_words, remove_first](bool& did, std::string& output) {
      std::string wanted;
      for (const auto& word : command) wanted += word + "\n";
      for (const auto& word : list_words) wanted += word + "\n";
      for (const auto& input : inputs) {
        // An object says what it was made from; a library built here says what went into it.
        const std::string own = text_of(fs::path(input.string() + ".how"));
        std::error_code ec;
        const fs::path key = Records::key_of(input);
        wanted += input.string() + " " +
                  (own.empty() ? std::to_string(fs::file_size(input, ec)) : own + (fs::is_regular_file(key, ec) ? records_.digest_of(key.string()) : std::string())) + "\n";
      }
      wanted = digest(wanted);
      std::error_code ec;
      const fs::path how_file = fs::path(made.string() + ".how");
      if (fs::is_regular_file(made, ec) && text_of(how_file) == wanted) return true;
      did = true;
      fs::create_directories(made.parent_path(), ec);
      const fs::path list = fs::path(made.string() + ".list");
      {
        std::ofstream out(list, std::ios::trunc);
        for (std::string word : list_words) {
#if defined(_WIN32)
          std::replace(word.begin(), word.end(), '\\', '/');  // then nothing in a path needs escaping
#elif defined(__APPLE__)
          if (remove_first) {  // libtool's -filelist takes bare paths
            out << word << "\n";
            continue;
          }
#endif
          std::string safe = "\"";
          for (const char c : word) {
            if (c == '"' || c == '\\') safe += '\\';
            safe += c;
          }
          out << safe << "\"\n";
        }
      }
      std::vector<std::string> full = command;
#if defined(_WIN32)
      // A DLL's import library records the file name it was linked as, so it is staged under its own name, in a folder aside.
      const fs::path staged = made.parent_path() / "staging" / made.filename();
      fs::create_directories(staged.parent_path(), ec);
#else
      const fs::path staged = fs::path(made.string() + ".tmp");
#endif
#if defined(__APPLE__)
      if (remove_first) full.insert(full.end(), {"-o", staged.string(), "-filelist", list.string()});
      else full.insert(full.end(), {"@" + list.string(), "-o", staged.string()});
#else
      if (remove_first) full.insert(full.end(), {staged.string(), "@" + list.string()});
      else full.insert(full.end(), {"@" + list.string(), "-o", staged.string()});
#endif
      fs::remove(staged, ec);
      if (options_.verbose) say(full);
      const ToolResult done = options_.run(full);
      output = done.output;
      if (done.code != 0) {
        fs::remove(staged, ec);
        fs::remove(made, ec);
        return false;
      }
      fs::remove(how_file, ec);
      fs::rename(staged, made, ec);
      if (ec) return false;
      std::ofstream(how_file, std::ios::trunc) << wanted;
      return true;
    };
    return step;
  }

  Step archive(const Target& target, const std::vector<fs::path>& objects) {
    std::vector<std::string> words;
    for (const auto& object : objects) words.push_back(object.string());
#if defined(__APPLE__)
    return combine("library " + target.name, artifact_of(target), {"libtool", "-static", "-no_warning_for_no_symbols"}, objects, words, true);
#else
    return combine("library " + target.name, artifact_of(target), {options_.archiver, "rcsD"}, objects, words, true);
#endif
  }

  Step link(const Target& target, const Needs& needs, const std::vector<fs::path>& objects, const Flags& flags, bool objc) {
    std::vector<std::string> command{options_.compiler};
    for (const auto& flag : flags.cxx) {
      if (flag.rfind("-O", 0) == 0 || flag == "-g" || flag.rfind("-fsanitize", 0) == 0 || flag.rfind("-flto", 0) == 0 || flag.rfind("-m", 0) == 0 ||
          flag == "-pthread" || flag == "-fopenmp" || flag.rfind("-fms-runtime-lib", 0) == 0) {
        command.push_back(flag);
      }
    }
    if (target.type == "shared" || target.type == "module") {
#if defined(_WIN32)
      command.insert(command.end(), {"-shared", "-Wl,/IMPLIB:" + import_library(target).generic_string()});
#elif defined(__APPLE__)
      command.insert(command.end(), {"-dynamiclib", "-install_name", "@rpath/" + artifact_of(target).filename().string()});
#else
      command.insert(command.end(), {"-shared", "-fPIC"});
#endif
    }
    std::vector<std::string> words;
    std::vector<fs::path> inputs = objects;
    for (const auto& object : objects) words.push_back(object.string());
#if defined(_WIN32)
    // As CMake does: a program is a console program unless its own link words say otherwise. Without this the Microsoft
    // linker cannot take main() from a library, as a test framework provides it.
    if (target.type == "executable" || target.type == "test") words.push_back("-Wl,/SUBSYSTEM:CONSOLE");
#endif
    std::vector<std::string> libraries;
    for (const Target* library : needs.targets) {
#if defined(_WIN32)
      libraries.push_back((library->type == "shared" ? import_library(*library) : artifact_of(*library)).string());
#else
      libraries.push_back(artifact_of(*library).string());
#endif
      inputs.push_back(artifact_of(*library));
    }
#if !defined(__APPLE__) && !defined(_WIN32)
    if (!libraries.empty()) libraries.insert(libraries.begin(), "-Wl,--start-group"), libraries.push_back("-Wl,--end-group");
#endif
    words.insert(words.end(), libraries.begin(), libraries.end());
    const auto add = [&](const std::vector<std::string>& list) {
      for (const auto& item : list) {
        words.push_back(expand(item));
        require_in_pack(words.back());
      }
    };
    add(target.settings.link);
    add(target.settings.public_link);
#if defined(_WIN32)
    // A DLL the pack carries (libunistring) is found beside the program, as Windows looks there.
    if (!options_.pack.empty()) native::copy_download_dlls(options_.pack, options_.build / "bin");
#endif
    for (const Target* library : needs.targets) {
      // A static library's own needs are linked by whatever takes it in; a shared one has linked its own already.
      if (library->type == "static") add(library->settings.link);
      add(library->settings.public_link);
    }
    for (const Dependency* dependency : needs.dependencies) add(settings_of(*dependency).public_link);
    const Gpu gpu = gpu_of(needs);
    if (needs.pluss) {
      native::copy_download_dlls(options_.prefix, options_.build / "bin");
#if !defined(__APPLE__) && !defined(_WIN32)
      // The download's static libraries need each other in no single order, as when pluss runs one file.
      words.push_back("-Wl,--start-group");
#endif
      words.insert(words.end(), sdk().libraries.begin(), sdk().libraries.end());
#if !defined(__APPLE__) && !defined(_WIN32)
      words.push_back("-Wl,--end-group");
#endif
      words.insert(words.end(), sdk().system.begin(), sdk().system.end());
#if !defined(_WIN32)
      words.push_back("-Wl,-rpath," + (options_.prefix / "lib").string());
#endif
    }
    words.insert(words.end(), gpu.link.begin(), gpu.link.end());  // after every library that calls into them
    add(project_.all.link);
    add(project_.all.public_link);
    if (const auto profile = project_.profiles.find(options_.profile); profile != project_.profiles.end()) add(profile->second.link);
#if !defined(_WIN32)
    // Only a project with shared libraries needs its build folder searched; otherwise a shipped program would carry it.
    if (std::any_of(project_.targets.begin(), project_.targets.end(), [](const Target& t) { return t.type == "shared"; })) {
      words.push_back("-Wl,-rpath," + (options_.build / "lib").string());
    }
#endif
#if defined(__APPLE__)
    if (objc) words.insert(words.end(), {"-framework", "Foundation"});
#else
    (void)objc;
#endif
    last_of_each_library(words);
    for (const auto& word : native::system_link_flags()) words.push_back(word);
    for (const auto& word : native::words_of_variable("LDFLAGS")) words.push_back(word);
    return combine("link " + target.name, artifact_of(target), command, inputs, words, false);
  }

  // Windows: what a program links to use a DLL.
  fs::path import_library(const Target& target) const { return options_.build / "lib" / (target.name + ".lib"); }

  static constexpr std::size_t kPlanning = static_cast<std::size_t>(-1);

  const Project& project_;
  BuildOptions options_;
  Records records_;
  fs::path gen_;
  bool clang_ = true;
  std::vector<Step>* steps_ = nullptr;
  std::map<std::string, std::size_t> link_steps_, generator_steps_;
  std::map<std::string, Header> headers_;
  std::map<std::string, Settings> external_;
  std::shared_ptr<const IncludeFolders> include_folders_;
  std::map<std::string, std::vector<std::string>> listings_;
  std::vector<std::pair<std::string, std::vector<std::string>>> commands_;
  std::optional<native::Sdk> sdk_;
  std::optional<toolkit::Cuda> cuda_;
  std::string cuda_version_;
};

// Builds the targets wanted. Returns their artifacts, or nothing when a step failed (already reported).
inline std::optional<std::vector<Artifact>> build_project(const Project& project, const BuildOptions& options,
                                                          const std::vector<std::string>& wanted) {
  const auto started = std::chrono::steady_clock::now();
  Planner planner(project, options);
  std::vector<Step> steps;
  const std::vector<Artifact> artifacts = planner.plan(wanted, steps);
  std::error_code ec;
  fs::create_directories(options.build / "state", ec);

  // Steps take roughly what they took last time; that is what decides which chain to start first.
  const fs::path times_file = options.build / "state" / "times";
  std::map<std::string, double> times;
  {
    std::ifstream in(times_file);
    for (std::string line; std::getline(in, line);) {
      const std::size_t tab = line.find('\t');
      if (tab != std::string::npos) times[line.substr(tab + 1)] = std::strtod(line.c_str(), nullptr);
    }
  }
  for (auto& step : steps) {
    if (const auto found = times.find(step.label); found != times.end()) step.seconds = found->second;
  }
  // The list for an editor holds every file of the map, not only what this run builds, as a configure step lists them all:
  // the other targets are planned into a plan of their own that is never run. One that cannot be planned here (it needs
  // something this machine lacks) is left out.
  Planner everything(project, options);
  std::vector<Step> unused;
  for (const auto& target : project.targets) {
    try {
      everything.plan({target.name}, unused);
    } catch (...) {
    }
  }
  const std::string commands = everything.compile_commands();
  const fs::path commands_file = options.build / "compile_commands.json";
  if (text_of(commands_file) != commands) std::ofstream(commands_file, std::ios::binary | std::ios::trunc) << commands;
  // The same list beside plussmap.toml, under the name editors and language servers look for in a project's folder: how each
  // file is compiled, so its include paths and defines are the build's. A file of that name that is someone else's (another
  // tool's list, whose entries are not written the way this one writes them for this folder) is left alone, as is a folder that
  // cannot be written to.
  if (!project.root.empty() && fs::exists(project.root / "plussmap.toml", ec)) {
    const fs::path named = project.root / "compile_commands.json";
    const std::string there = text_of(named);
    const std::string entry = "{\"directory\": " + Planner::quote(project.root.string()) + ", \"file\"";
    const auto count = [&](const std::string& word) {
      std::size_t n = 0;
      for (auto at = there.find(word); at != std::string::npos; at = there.find(word, at + word.size())) ++n;
      return n;
    };
    const bool ours = there.empty() || (count("{\"directory\": ") > 0 && count("{\"directory\": ") == count(entry));
    if (there != commands && ours) {
      std::error_code gone;
      fs::remove(named, gone);  // a link to the list from an earlier setup is replaced by a file, not written through
      std::ofstream(named, std::ios::binary | std::ios::trunc) << commands;
    }
  }

  const Scheduler::Outcome outcome = Scheduler::run(steps, options.jobs, options.keep_going, options.quiet);

  if (outcome.ran != 0) {
    for (const auto& step : steps) times[step.label] = step.seconds;
    std::ofstream out(times_file, std::ios::trunc);
    for (const auto& [label, seconds] : times) out << seconds << "\t" << label << "\n";
  }
  const double took = std::chrono::duration<double>(std::chrono::steady_clock::now() - started).count();
  if (!outcome.ok) {
    std::cerr << "pluss: the build failed (" << outcome.failed << " step" << (outcome.failed == 1 ? "" : "s") << " failed"
              << (outcome.skipped ? ", " + std::to_string(outcome.skipped) + " not attempted" : std::string()) << ")\n";
    for (const auto& step : steps)
      if (step.label.rfind("link scratch-", 0) == 0) {
        std::cerr << "pluss: a program run with --project is linked with the project's library called pluss only; if the link says symbols are not found, name the library that has them with --target <library> (for example --target PlussMic for the table types)\n";
        break;
      }
    // Which programs and libraries are missing for it, and why each.
    for (const auto& [skipped, cause] : outcome.unbuilt) {
      const std::string& label = steps[skipped].label;
      if (label.rfind("compile ", 0) != 0) std::cerr << "pluss: not attempted: " << label << " (after " << steps[cause].label << " failed)\n";
    }
    return std::nullopt;
  }
  if (!options.quiet && outcome.ran != 0) {
    std::cerr << "pluss: built " << outcome.ran << " step" << (outcome.ran == 1 ? "" : "s") << " in " << std::fixed << std::setprecision(1)
              << took << " s (" << outcome.current << " already up to date)\n";
  }
  return artifacts;
}

}  // namespace pluss_cli::project
