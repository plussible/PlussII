// pluss cache: what the build cache holds, and clearing out the old.
//
//   pluss cache                                   the build folders, each with its size, when it was last used and what it is for
//   pluss cache clean [--older-than days] [--dry-run] [--yes]
//                                                 removes build folders not used for that many days (30 unless told)
//
// A build folder holds only what can be built again. Downloads of dependencies and of the third-party packs are not touched.
#pragma once

#include <algorithm>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

namespace pluss_cli::cache {

namespace fs = std::filesystem;

// Written into a build folder each time it is used: what it is for, and (by its own time) when. Rewritten at most every ten minutes.
inline void mark_used(const fs::path& folder, const std::string& what) {
  std::error_code ec;
  const fs::path mark = folder / ".used";
  const bool fresh = !fs::exists(mark, ec);
  if (!fresh) {
    const auto when = fs::last_write_time(mark, ec);
    if (!ec && fs::file_time_type::clock::now() - when < std::chrono::minutes(10)) return;
  }
  std::ofstream(mark, std::ios::trunc) << what << "\n";
  if (fresh) {
    std::size_t folders = 0;
    for (const char* kind : {"built", "native", "run"}) {
      for (fs::directory_iterator it(folder.parent_path().parent_path() / kind, ec), end; !ec && it != end; it.increment(ec)) ++folders;
      ec.clear();
    }
    if (folders > 20) {
      std::cerr << "pluss: note: the build cache holds " << folders << " build folders; `pluss cache` lists them and `pluss cache clean` removes the old ones\n";
    }
  }
}

struct Entry {
  fs::path folder;
  std::string kind, what;
  std::uintmax_t bytes = 0;
  fs::file_time_type used;
};

inline std::uintmax_t size_of(const fs::path& folder) {
  std::uintmax_t total = 0;
  std::error_code ec;
  for (fs::recursive_directory_iterator it(folder, fs::directory_options::skip_permission_denied, ec), end; !ec && it != end; it.increment(ec)) {
    std::error_code inner;
    if (it->is_regular_file(inner)) total += it->file_size(inner);
  }
  return total;
}

inline std::string size_text(std::uintmax_t bytes) {
  std::ostringstream out;
  out << std::fixed << std::setprecision(1);
  if (bytes >= (1ull << 30)) out << static_cast<double>(bytes) / (1ull << 30) << " GB";
  else if (bytes >= (1ull << 20)) out << static_cast<double>(bytes) / (1ull << 20) << " MB";
  else out << static_cast<double>(bytes) / (1ull << 10) << " KB";
  return out.str();
}

inline std::string age_text(fs::file_time_type when) {
  const auto seconds = std::chrono::duration_cast<std::chrono::seconds>(fs::file_time_type::clock::now() - when).count();
  if (seconds < 3600) return "within the hour";
  if (seconds < 86400) return std::to_string(seconds / 3600) + " hours ago";
  return std::to_string(seconds / 86400) + " days ago";
}

inline std::string first_line(const fs::path& file) {
  std::ifstream in(file);
  std::string line;
  std::getline(in, line);
  return line;
}

// What an old folder, made before it was marked, was for: the first file its compile list names.
inline std::string guess_what(const fs::path& folder) {
  std::ifstream in(folder / "compile_commands.json");
  std::string text((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
  const std::size_t at = text.find("\"file\": \"");
  if (at == std::string::npos) return "(not known)";
  const std::size_t end = text.find('"', at + 9);
  return end == std::string::npos ? "(not known)" : text.substr(at + 9, end - at - 9);
}

inline std::vector<Entry> build_folders(const fs::path& root) {
  std::vector<Entry> out;
  for (const char* kind : {"built", "native", "run"}) {
    std::error_code ec;
    for (fs::directory_iterator it(root / kind, ec), end; !ec && it != end; it.increment(ec)) {
      if (!it->is_directory(ec)) continue;
      Entry entry;
      entry.folder = it->path();
      entry.kind = kind;
      entry.what = fs::exists(entry.folder / ".used", ec) ? first_line(entry.folder / ".used") : std::string();
      if (entry.what.empty()) entry.what = std::string(kind) == "built" ? guess_what(entry.folder) : std::string("programs run with pluss run file.cpp");
      entry.bytes = size_of(entry.folder);
      entry.used = fs::last_write_time(entry.folder, ec);
      for (const fs::path& sign : {entry.folder / ".used", entry.folder / "state" / "times"}) {
        const auto when = fs::last_write_time(sign, ec);
        if (!ec && when > entry.used) entry.used = when;
        ec.clear();
      }
      out.push_back(std::move(entry));
    }
  }
  std::sort(out.begin(), out.end(), [](const Entry& a, const Entry& b) { return a.used < b.used; });
  return out;
}

// `args` are the words after "cache". Returns the exit code.
inline int command(const fs::path& root, const std::vector<std::string>& args) {
  const bool clean = !args.empty() && args[0] == "clean";
  if (!args.empty() && !clean && args[0] != "list") {
    std::cerr << "pluss cache: '" << args[0] << "' is not a command of it (use: pluss cache, or pluss cache clean)\n";
    return 2;
  }
  long long days = 30;
  bool dry = false, yes = false;
  for (std::size_t i = clean ? 1 : (args.empty() ? 0 : 1); i < args.size(); ++i) {
    if (clean && args[i] == "--older-than" && i + 1 < args.size()) {
      const std::string& value = args[++i];
      if (value.empty() || value.size() > 5 || value.find_first_not_of("0123456789") != std::string::npos) {
        std::cerr << "pluss cache clean: --older-than needs a number of days (0 means every build folder)\n";
        return 2;
      }
      days = std::stoll(value);
    } else if (clean && args[i] == "--dry-run") dry = true;
    else if (clean && args[i] == "--yes") yes = true;
    else { std::cerr << "pluss cache: unexpected argument '" << args[i] << "'\n"; return 2; }
  }
  const auto folders = build_folders(root);
  std::uintmax_t total = 0;
  for (const auto& entry : folders) total += entry.bytes;
  if (!clean) {
    std::cout << "the build cache is " << root.generic_string() << "\n";
    std::cout << folders.size() << " build folder" << (folders.size() == 1 ? "" : "s") << ", " << size_text(total) << " (all of it can be built again)\n";
    for (const auto& entry : folders) {
      std::cout << "  " << std::setw(9) << size_text(entry.bytes) << "  " << std::setw(16) << age_text(entry.used) << "  " << entry.what << "\n";
    }
    std::error_code ec;
    for (const char* other : {"sources", "packs"}) {
      if (fs::exists(root / other, ec)) std::cout << other << ": " << size_text(size_of(root / other)) << " (downloads; `pluss cache clean` leaves them)\n";
    }
    std::cout << "pluss cache clean removes the build folders not used for 30 days; --older-than days changes that, --dry-run only lists.\n";
    return 0;
  }
  const auto limit = std::chrono::hours(24 * days);
  std::vector<const Entry*> doomed;
  std::uintmax_t freed = 0;
  for (const auto& entry : folders) {
    const auto idle = fs::file_time_type::clock::now() - entry.used;
    if (idle < std::chrono::hours(1)) continue;  // in use, or just used
    if (days > 0 && idle < limit) continue;
    doomed.push_back(&entry);
    freed += entry.bytes;
  }
  for (const auto* entry : doomed) std::cout << "  " << std::setw(9) << size_text(entry->bytes) << "  " << std::setw(16) << age_text(entry->used) << "  " << entry->what << "\n";
  if (doomed.empty()) {
    std::cout << "no build folder is older than " << days << " day" << (days == 1 ? "" : "s") << "; nothing to remove\n";
    return 0;
  }
  if (dry) {
    std::cout << "would remove " << doomed.size() << " build folder" << (doomed.size() == 1 ? "" : "s") << ", " << size_text(freed) << " (--dry-run: nothing was removed)\n";
    return 0;
  }
  if (days == 0 && !yes) {
    std::cout << "remove every one of them? [y/N] " << std::flush;
    std::string answer;
    if (!std::getline(std::cin, answer) || (answer != "y" && answer != "Y" && answer != "yes")) {
      std::cout << "nothing was removed (add --yes to skip the question)\n";
      return 1;
    }
  }
  std::size_t removed = 0;
  std::uintmax_t gone = 0;
  for (const auto* entry : doomed) {
    std::error_code ec;
    fs::remove_all(entry->folder, ec);
    if (ec) { std::cerr << "pluss cache clean: could not remove " << entry->folder.string() << ": " << ec.message() << "\n"; continue; }
    ++removed;
    gone += entry->bytes;
  }
  std::cout << "removed " << removed << " build folder" << (removed == 1 ? "" : "s") << ", " << size_text(gone) << "\n";
  return removed == doomed.size() ? 0 : 1;
}

}  // namespace pluss_cli::cache
