// pluss package: lay a download out from what was built, as [package] in plussmap.toml says.
//
//   bin/ lib/              the programs and libraries named in 'targets'
//   lib/pluss-native/      the static third-party libraries they link, taken from the pack
//   <folder>/...           the files named under [package.files]
//   share/pluss/sdk.txt    what a program built against the download is given; `pluss` reads this
//   <templates>            written from the same lists, for tools that want their own form of them
#pragma once

#include "project_build.h"

#include <fstream>
#include <iostream>

namespace pluss_cli::package {

namespace fs = std::filesystem;
using project::Mistake;

inline std::string system_name() {
#if defined(_WIN32)
  return "Windows";
#elif defined(__APPLE__)
  return "Darwin";
#else
  return "Linux";
#endif
}

inline std::string machine_name() {
#if defined(_WIN32)
  return "AMD64";
#elif defined(__APPLE__) && (defined(__aarch64__) || defined(__arm64__))
  return "arm64";
#elif defined(__aarch64__)
  return "aarch64";
#else
  return "x86_64";
#endif
}

inline std::string host() { return system_name() + "-" + machine_name(); }

inline std::string fill_in(std::string text, const std::string& word, const std::string& with) {
  for (std::size_t at = text.find(word); at != std::string::npos; at = text.find(word, at + with.size())) text.replace(at, word.size(), with);
  return text;
}

// Checks `archive` (.zip or a tar) against its checksum, then unpacks it into `into`.
inline void unpack(const fs::path& archive, const std::string& checksum, const fs::path& into, const std::string& url, const native::Runner& run) {
  const std::string script =
      "import hashlib,sys,tarfile,zipfile\n"
      "archive,wanted,into=sys.argv[1:]\n"
      "h=hashlib.sha256()\n"
      "with open(archive,'rb') as f:\n"
      " for block in iter(lambda:f.read(1<<20),b''): h.update(block)\n"
      "if h.hexdigest()!=wanted: sys.exit('the download does not match its checksum')\n"
      "if zipfile.is_zipfile(archive):\n"
      " zipfile.ZipFile(archive).extractall(into)\n"
      "else:\n"
      " with tarfile.open(archive) as t:\n"
      "  t.extractall(into,**({'filter':'data'} if hasattr(tarfile,'data_filter') else {}))\n";
#if defined(_WIN32)
  const char* python = "python";
#else
  const char* python = "python3";
#endif
  const auto unpacked = run({python, "-I", "-c", script, archive.string(), checksum, into.string()});
  if (unpacked.code != 0) throw Mistake{"could not unpack " + url + "\n" + unpacked.output};
}

// The folder of a dependency's source under `store`, fetched the first time: a commit, or an archive with its checksum.
inline fs::path fetch_source(const project::Dependency& dependency, const fs::path& store, const native::Runner& run) {
  const std::string mark = dependency.git.empty() ? dependency.sha256 : dependency.rev;
  const fs::path folder = store / (dependency.name + "-" + mark.substr(0, 16));
  std::error_code ec;
  if (fs::is_directory(folder, ec)) return folder;
  const fs::path work = store / (".incoming-" + dependency.name + "-" + mark.substr(0, 16));
  fs::remove_all(work, ec);
  fs::create_directories(work / "unpacked", ec);
  if (ec) throw Mistake{"could not make " + work.string() + ": " + ec.message()};
  const std::string& url = dependency.git.empty() ? dependency.url : dependency.git;
  std::cerr << "pluss: downloading " << dependency.name << " from " << url << "\n";
  fs::path inside = work / "unpacked";
  if (!dependency.git.empty()) {
    const std::string at = inside.string();
    for (const std::vector<std::string>& words : {std::vector<std::string>{"git", "init", "--quiet", at},
                                                  {"git", "-C", at, "fetch", "--quiet", "--depth", "1", "--", url, dependency.rev},
                                                  {"git", "-C", at, "-c", "advice.detachedHead=false", "checkout", "--quiet", "FETCH_HEAD"}}) {
      const auto done = run(words);
      if (done.code != 0) throw Mistake{"could not fetch " + dependency.rev + " from " + url + "\n" + done.output};
    }
  } else {
    const fs::path archive = work / "download";
    const auto got = run({"curl", "--fail", "--location", "--silent", "--show-error", "-o", archive.string(), url});
    if (got.code != 0) throw Mistake{"could not download " + url + "\n" + got.output};
    unpack(archive, dependency.sha256, inside, url, run);
    // An archive that holds one folder means that folder.
    std::vector<fs::path> top;
    for (const auto& entry : fs::directory_iterator(inside, ec)) top.push_back(entry.path());
    if (top.size() == 1 && fs::is_directory(top.front(), ec)) inside = top.front();
  }
  fs::rename(inside, folder, ec);
  if (ec) throw Mistake{"could not move the source to " + folder.string() + ": " + ec.message()};
  fs::remove_all(work, ec);
  return folder;
}

// The folder of the project's pack under `store`, downloading and unpacking it the first time. The archive holds one
// folder, and is checked against [pack] sha256 before anything in it is used.
inline fs::path fetch_pack(const project::Pack& pack, const fs::path& store, const native::Runner& run) {
  const fs::path folder = store / (pack.name + "-" + host());
  std::error_code ec;
  if (fs::is_directory(folder / "include", ec)) return folder;
  const auto expected = pack.sha256.find(host());
  if (expected == pack.sha256.end()) throw Mistake{"[pack] has no sha256 for " + host() + "; set PLUSS_DEPS to a folder of your own"};
  const std::string url = fill_in(pack.url, "${host}", host());
  const fs::path work = store / (".incoming-" + pack.name + "-" + host());
  fs::remove_all(work, ec);
  fs::create_directories(work / "unpacked", ec);
  if (ec) throw Mistake{"could not make " + work.string() + ": " + ec.message()};
  const fs::path archive = work / "pack.tar.gz";
  std::cerr << "pluss: downloading the third-party libraries (" << pack.name << ", " << host() << ")\n";
  const auto got = run({"curl", "--fail", "--location", "--silent", "--show-error", "-o", archive.string(), url});
  if (got.code != 0) throw Mistake{"could not download " + url + "\n" + got.output};
  unpack(archive, expected->second, work / "unpacked", url, run);
  fs::path inside;
  for (const auto& entry : fs::directory_iterator(work / "unpacked", ec)) inside = entry.path();
  if (inside.empty() || !fs::is_directory(inside / "include", ec)) throw Mistake{url + " is not a pack: it has no include/ folder"};
  fs::remove_all(folder, ec);
  fs::rename(inside, folder, ec);
  if (ec) throw Mistake{"could not move the pack to " + folder.string() + ": " + ec.message()};
  fs::remove_all(work, ec);
  return folder;
}

struct Description {
  std::vector<std::string> definitions, includes, libraries, system;  // includes and libraries are paths in the download
  std::vector<std::string> toolkits;
};

inline void copy_to(const fs::path& from, const fs::path& to) {
  std::error_code ec;
  fs::create_directories(to.parent_path(), ec);
  fs::copy_file(from, to, fs::copy_options::overwrite_existing, ec);  // a link is followed
  if (ec) throw Mistake{"could not copy " + from.string() + " to " + to.string() + ": " + ec.message()};
}

inline void write_text(const fs::path& file, const std::string& text) {
  std::error_code ec;
  fs::create_directories(file.parent_path(), ec);
  std::ofstream out(file, std::ios::binary | std::ios::trunc);
  out << text;
  if (!out.flush()) throw Mistake{"could not write " + file.string()};
}

// Keeps the last place of each item: a static library must come after everything that needs it.
inline std::vector<std::string> last_of_each(const std::vector<std::string>& items) {
  std::vector<std::string> out;
  for (std::size_t i = 0; i < items.size(); ++i) {
    if (std::find(items.begin() + static_cast<std::ptrdiff_t>(i) + 1, items.end(), items[i]) == items.end()) out.push_back(items[i]);
  }
  return out;
}

// A shared library is found at run time by the name its users were linked with (its soname, such as libunistring.so.5). In the pack that
// name is a link to the real file, so the download gets the file under each name along the links from `first` to it and under the
// names of its sibling links.
inline void copy_shared_chain(const fs::path& first, const fs::path& stage) {
  std::error_code ec;
  const fs::path real = fs::canonical(first, ec);
  if (ec) return;
  fs::path step = first;
  for (int hops = 0; hops < 8; ++hops) {
    copy_to(real, stage / "lib" / step.filename());
    if (!fs::is_symlink(step, ec)) break;
    const fs::path next = fs::read_symlink(step, ec);
    if (ec) break;
    step = next.is_absolute() ? next : step.parent_path() / next;
  }
  // The soname is often a sibling link to the same file (libunistring.so and libunistring.so.5 both point at libunistring.so.5.2.1),
  // so every link in the library's folder that leads to it is taken too.
  for (fs::directory_iterator it(real.parent_path(), ec), end; !ec && it != end; it.increment(ec)) {
    std::error_code link_ec;
    if (it->is_symlink(link_ec) && fs::canonical(it->path(), link_ec) == real && !link_ec) copy_to(real, stage / "lib" / it->path().filename());
  }
}

// Turns the link words of the build into the download's own: files of the pack are copied in, names stay names.
inline void take_link_words(const std::vector<std::string>& words, const fs::path& pack, const fs::path& stage, Description& out) {
  std::vector<std::string> bundled, frameworks;
  const std::string inside = pack.empty() ? std::string() : pack.generic_string() + "/";
  for (std::size_t i = 0; i < words.size(); ++i) {
    const std::string& word = words[i];
    if (word == "-framework" && i + 1 < words.size()) {
      const std::string& name = words[++i];
      if (std::find(frameworks.begin(), frameworks.end(), name) == frameworks.end()) frameworks.push_back(name);
    } else if (word.rfind("-Wl,-rpath,", 0) == 0) {
      continue;  // the build machine's folder
    } else if (!inside.empty() && fs::path(word).generic_string().rfind(inside, 0) == 0) {
      std::error_code ec;
      const fs::path real = fs::canonical(word, ec);
      if (ec) throw Mistake{"the pack has no " + word};
      const bool shared = real.extension() == ".dylib" || real.extension() == ".so" || real.string().find(".so.") != std::string::npos;
      const std::string place = (shared ? "lib/" : "lib/pluss-native/") + real.filename().string();
      copy_to(real, stage / place);
      if (shared) copy_shared_chain(fs::path(word), stage);
      bundled.push_back(place);
    } else if (!word.empty() && word.front() != '-' && fs::path(word).is_absolute()) {
      throw Mistake{"cannot ship '" + word + "': a package links system libraries by name and files of the pack"};
    } else if (std::find(out.system.begin(), out.system.end(), word) == out.system.end()) {
      out.system.push_back(word);
    }
  }
  for (const auto& library : last_of_each(bundled)) out.libraries.push_back(library);
  for (const auto& name : frameworks) out.system.insert(out.system.end(), {"-framework", name});
}

// Copies what a [package.files] entry names. A pattern keeps the folders below its first wildcard; "!pattern" leaves out.
inline void take_files(const fs::path& root, const std::string& folder, const std::vector<std::string>& patterns, const fs::path& stage) {
  std::vector<std::string> left_out;
  for (const auto& pattern : patterns) {
    if (!pattern.empty() && pattern.front() == '!') left_out.push_back((root / pattern.substr(1)).lexically_normal().generic_string());
  }
  for (const auto& pattern : patterns) {
    if (pattern.empty() || pattern.front() == '!') continue;
    const fs::path given(pattern);
    const std::string full = (given.is_absolute() ? given : root / given).lexically_normal().generic_string();
    const std::size_t wild = full.find_first_of("*?");
    std::size_t copied = 0;
    std::error_code ec;
    if (wild == std::string::npos) {
      if (fs::is_regular_file(full, ec)) {
        copy_to(full, stage / folder / fs::path(full).filename());
        ++copied;
      }
    } else {
      const fs::path base = full.substr(0, full.rfind('/', wild));
      for (fs::recursive_directory_iterator it(base, fs::directory_options::skip_permission_denied, ec), end; !ec && it != end; it.increment(ec)) {
        if (!it->is_regular_file(ec) || it->path().filename() == ".DS_Store") continue;
        const std::string file = it->path().generic_string();
        if (!project::matches(full, file)) continue;
        if (std::any_of(left_out.begin(), left_out.end(), [&](const std::string& e) { return project::matches(e, file); })) continue;
        copy_to(it->path(), stage / folder / it->path().lexically_relative(base));
        ++copied;
      }
    }
    if (copied == 0) throw Mistake{"[package.files] \"" + folder + "\": no file matches " + pattern};
  }
}

inline std::string cmake_list(const std::vector<std::string>& items, const std::string& before = "") {
  std::string out;
  for (const auto& item : items) {
    std::string text = before + item;
    for (std::size_t at = text.find('"'); at != std::string::npos; at = text.find('"', at + 2)) text.insert(at, "\\");
    out += (out.empty() ? "" : ";") + text;
  }
  return out;
}

struct Request {
  fs::path out;  // where the folder and its zip go
  std::string suffix, channel;
};

// Lays out the download from `artifacts` (the built targets of [package]) and zips it. Returns the zip.
inline fs::path make(const project::Project& project, const project::BuildOptions& options, const std::vector<project::Artifact>& artifacts,
                     const Request& request) {
  const project::Package& package = *project.package;
  const std::string edition = request.channel == "transient" ? "transient" : package.version;
  const std::string folder = package.name + "-" + edition + "-" + host() + (request.suffix.empty() ? "" : "-" + request.suffix);
  const fs::path stage = request.out / folder;
  std::error_code ec;
  fs::remove_all(stage, ec);
  fs::create_directories(stage, ec);
  if (ec) throw Mistake{"could not make " + stage.string() + ": " + ec.message()};
  // A Transient has no release number of its own, so `pluss version` says which Transient it is: "transient", with the flavour of the download
  // after it ("transient-mps", "transient-cuda").
  if (request.channel == "transient") {
    fs::create_directories(stage / "share" / "pluss", ec);
    std::ofstream(stage / "share" / "pluss" / "download-name.txt") << "transient" << (request.suffix.empty() ? "" : "-" + request.suffix) << "\n";
  }

  project::Planner planner(project, options);
  const auto used = planner.consumption(package.targets);
  for (const auto& artifact : artifacts) {
    if (artifact.type != "executable") continue;
    const auto renamed = package.rename.find(artifact.name);
    const std::string name = renamed == package.rename.end() ? artifact.name : renamed->second;
    copy_to(artifact.file, stage / "bin" / (name + artifact.file.extension().string()));
  }
  Description description;
  description.definitions = used.definitions;
  description.toolkits = used.toolkits;
  description.includes = package.include;
  for (const auto& library : used.libraries) {
    const std::string place = "lib/" + library.filename().string();
    copy_to(library, stage / place);
    const std::string kind = library.filename().string();
    if (library.extension() == ".dylib" || library.extension() == ".so" || kind.find(".so.") != std::string::npos) copy_shared_chain(library, stage);
    description.libraries.push_back(place);
  }
  take_link_words(used.link, options.pack, stage, description);

  for (const auto& [destination, patterns] : package.files) {
    std::vector<std::string> named;
    for (const auto& pattern : patterns) named.push_back(planner.expanded_word(pattern));
    take_files(project.root, destination, named, stage);
  }

  std::string text = "# What a program built against this download is given, in link order. Written by pluss package.\n";
  for (const auto& item : description.definitions) text += "define " + item + "\n";
  for (const auto& item : description.includes) text += "include " + item + "\n";
  for (const auto& item : description.libraries) text += "library " + item + "\n";
  for (const auto& item : description.system) text += "system " + item + "\n";
  for (const auto& item : description.toolkits) text += "toolkit " + item + "\n";
  write_text(stage / "share" / "pluss" / "sdk.txt", text);

  for (const auto& [destination, source] : package.templates) {
    std::string made = project::text_of(project.root / source);
    if (made.empty()) throw Mistake{"[package.templates]: " + source + " is missing or empty"};
    std::vector<std::string> system;
    for (std::size_t i = 0; i < description.system.size(); ++i) {
      const std::string& word = description.system[i];
      if (word == "-framework" && i + 1 < description.system.size()) system.push_back("-framework " + description.system[++i]);
      // CMake takes a system library by its plain name; "-lname" is not understood by every linker it drives.
      else system.push_back(word.rfind("-l", 0) == 0 ? word.substr(2) : word);
    }
    made = fill_in(made, "@VERSION@", package.version);
    made = fill_in(made, "@DEFINITIONS@", cmake_list(description.definitions));
    made = fill_in(made, "@INCLUDE@", cmake_list(description.includes, "${_pluss_prefix}/"));
    made = fill_in(made, "@LIBRARIES@", cmake_list(description.libraries, "${_pluss_prefix}/"));
    made = fill_in(made, "@SYSTEM@", cmake_list(system));
    made = fill_in(made, "@TOOLKITS@", cmake_list(description.toolkits));
    write_text(stage / destination, made);
  }

  const fs::path zip = request.out / (folder + ".zip");
  fs::remove(zip, ec);
  const std::string script =
      "import os,sys,zipfile\n"
      "out,base,name=sys.argv[1:]\n"
      "with zipfile.ZipFile(out,'w',zipfile.ZIP_DEFLATED) as z:\n"
      " for d,dirs,files in os.walk(os.path.join(base,name)):\n"
      "  dirs.sort()\n"
      "  for f in sorted(files):\n"
      "   p=os.path.join(d,f); z.write(p,os.path.relpath(p,base))\n";
#if defined(_WIN32)
  const char* python = "python";
#else
  const char* python = "python3";
#endif
  const auto done = options.run({python, "-I", "-c", script, zip.string(), request.out.string(), folder});
  if (done.code != 0) throw Mistake{"could not write " + zip.string() + "\n" + done.output};
  return zip;
}

}  // namespace pluss_cli::package
