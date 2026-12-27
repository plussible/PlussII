// pluss setup: make `pluss` a command in every terminal. One folder of the user's own, ~/.pluss/bin (or <dir>/bin with
// --dir), goes on the PATH once; in it is a pointer to the download in use (a link, and on Windows a pluss.cmd).
// Running setup from another download only moves the pointer. `--remove` takes both away again.
#pragma once

#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#if defined(__APPLE__)
#include <sys/xattr.h>
#endif

#if defined(_WIN32)
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#pragma comment(lib, "advapi32")
#pragma comment(lib, "user32")
#endif

namespace pluss_cli::setup {

namespace fs = std::filesystem;

inline std::optional<fs::path> home_folder() {
#if defined(_WIN32)
  const char* home = std::getenv("USERPROFILE");
#else
  const char* home = std::getenv("HOME");
#endif
  if (home == nullptr || *home == '\0') return std::nullopt;
  return fs::path(home);
}

inline std::string text_of(const fs::path& file) {
  std::ifstream in(file, std::ios::binary);
  return {std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>()};
}

inline bool write_text(const fs::path& file, const std::string& text) {
  std::error_code ec;
  fs::create_directories(file.parent_path(), ec);
  std::ofstream out(file, std::ios::binary | std::ios::trunc);
  out << text;
  return static_cast<bool>(out.flush());
}

#if !defined(_WIN32)

inline constexpr const char* opening = "# >>> pluss setup >>>\n";
inline constexpr const char* closing = "# <<< pluss setup <<<\n";

// The startup files of the user's shell that a new terminal reads.
inline std::vector<fs::path> startup_files(const fs::path& home) {
  const char* shell = std::getenv("SHELL");
  const std::string name = shell != nullptr ? fs::path(shell).filename().string() : std::string();
  if (name == "zsh") {
    const char* dot = std::getenv("ZDOTDIR");
    return {(dot != nullptr && *dot != '\0' ? fs::path(dot) : home) / ".zshrc"};
  }
  if (name == "fish") return {home / ".config" / "fish" / "conf.d" / "pluss.fish"};
  if (name == "bash") {
#if defined(__APPLE__)
    return {home / ".bash_profile", home / ".bashrc"};  // a new Terminal window on macOS reads the profile
#else
    return {home / ".bashrc"};
#endif
  }
  return {home / ".profile"};
}

// The text without the lines setup added.
inline std::string without_block(std::string text) {
  for (std::size_t from = text.find(opening); from != std::string::npos; from = text.find(opening)) {
    const std::size_t to = text.find(closing, from);
    if (to == std::string::npos) break;  // half a block was edited by hand: leave it
    text.erase(from, to + std::string(closing).size() - from);
  }
  return text;
}

#else

// The user's own PATH as it is stored, %variables% and all.
inline bool read_user_path(HKEY key, std::wstring& value, DWORD& type) {
  DWORD size = 0;
  const LONG found = RegQueryValueExW(key, L"Path", nullptr, &type, nullptr, &size);
  if (found == ERROR_FILE_NOT_FOUND) {
    value.clear();
    type = REG_EXPAND_SZ;
    return true;
  }
  if (found != ERROR_SUCCESS) return false;
  value.assign(size / sizeof(wchar_t), L'\0');
  if (RegQueryValueExW(key, L"Path", nullptr, &type, reinterpret_cast<BYTE*>(value.data()), &size) != ERROR_SUCCESS) return false;
  while (!value.empty() && value.back() == L'\0') value.pop_back();
  return true;
}

// Adds the folder to the front of the user's PATH, or takes it out. Says whether it could.
inline bool edit_user_path(const std::wstring& folder, bool add, bool& changed) {
  HKEY key = nullptr;
  if (RegCreateKeyExW(HKEY_CURRENT_USER, L"Environment", 0, nullptr, 0, KEY_READ | KEY_WRITE, nullptr, &key, nullptr) != ERROR_SUCCESS) return false;
  std::wstring value, kept;
  DWORD type = REG_EXPAND_SZ;
  bool ok = read_user_path(key, value, type);
  // Every other entry is kept as it is stored, empty ones too, so that --remove leaves the PATH as it was found.
  bool present = false, any = false;
  for (std::size_t start = 0; ok && start <= value.size();) {
    std::size_t end = value.find(L';', start);
    if (end == std::wstring::npos) end = value.size();
    const std::wstring part = value.substr(start, end - start);
    if (_wcsicmp(part.c_str(), folder.c_str()) == 0) {
      present = true;
    } else {
      if (any) kept += L';';
      kept += part;
      any = true;
    }
    start = end + 1;
  }
  // Added in front, so that it wins over an older folder of the same kind further along.
  const bool first = value.size() >= folder.size() && _wcsnicmp(value.c_str(), folder.c_str(), folder.size()) == 0 &&
                     (value.size() == folder.size() || value[folder.size()] == L';');
  changed = ok && (add ? !first : present);
  if (changed) {
    const std::wstring next = !add ? kept : value.empty() || !any ? folder : folder + L";" + kept;
    ok = RegSetValueExW(key, L"Path", 0, type, reinterpret_cast<const BYTE*>(next.c_str()),
                        static_cast<DWORD>((next.size() + 1) * sizeof(wchar_t))) == ERROR_SUCCESS;
    // Programs started from now on see the new value.
    DWORD_PTR ignored = 0;
    SendMessageTimeoutW(HWND_BROADCAST, WM_SETTINGCHANGE, 0, reinterpret_cast<LPARAM>(L"Environment"), SMTO_ABORTIFHUNG, 5000, &ignored);
  }
  RegCloseKey(key);
  return ok;
}

#endif

// Whether `folder` holds a pointer setup made.
inline bool holds_pointer(const fs::path& folder) {
  std::error_code ec;
#if defined(_WIN32)
  const std::string text = text_of(folder / "pluss.cmd");
  return text.rfind("@\"", 0) == 0 && text.find("pluss.exe\" %*") != std::string::npos;
#else
  const fs::path link = folder / "pluss";
  if (!fs::is_symlink(fs::symlink_status(link, ec))) return false;
  const fs::path target = fs::read_symlink(link, ec);
  return target.filename() == "pluss" && target.parent_path().filename() == "bin";
#endif
}

// The folders on this terminal's PATH that hold such a pointer: what --remove finds when --dir was used to set up.
inline std::vector<fs::path> pointers_on_path() {
  std::vector<fs::path> found;
  const char* path = std::getenv("PATH");
  const std::string all = path != nullptr ? path : "";
#if defined(_WIN32)
  const char separator = ';';
#else
  const char separator = ':';
#endif
  for (std::size_t start = 0; start < all.size();) {
    std::size_t end = all.find(separator, start);
    if (end == std::string::npos) end = all.size();
    const fs::path folder = all.substr(start, end - start);
    if (!folder.empty() && holds_pointer(folder)) found.push_back(folder);
    start = end + 1;
  }
  return found;
}

// `program` is the pluss being set up. `--no-path` makes the pointer and leaves the PATH to the user.
inline int command(const fs::path& program, const std::vector<std::string>& args) {
  bool remove = false, edit_path = true;
  std::optional<fs::path> chosen;
  for (std::size_t i = 0; i < args.size(); ++i) {
    const std::string& arg = args[i];
    if (arg == "--remove") remove = true;
    else if (arg == "--no-path") edit_path = false;
    else if (arg == "--dir" && i + 1 < args.size() && !args[i + 1].empty()) chosen = fs::absolute(args[++i]).lexically_normal();
    else {
      std::cerr << "pluss setup: takes --dir <folder>, --remove or --no-path, not '" << arg << "'\n";
      return 2;
    }
  }
  const auto home = home_folder();
  if (!home) {
    std::cerr << "pluss setup: the home folder is not known (HOME is not set)\n";
    return 1;
  }
  const fs::path usual = *home / ".pluss" / "bin";
  const fs::path folder = chosen ? *chosen / "bin" : usual;
#if defined(_WIN32)
  const char* const name = "pluss.cmd";
  const std::string_view unusable = ";\"\r\n";
#else
  const char* const name = "pluss";
  const std::string_view unusable = ":\"$`\\\r\n";
#endif
  if (chosen && chosen->string().find_first_of(unusable) != std::string::npos && !remove) {
#if !defined(_WIN32)
    std::cerr << "pluss setup: a folder on the PATH cannot have : \" $ ` or \\ in its name\n";
#else
    std::cerr << "pluss setup: a folder on the PATH cannot have ; or \" in its name\n";
#endif
    return 2;
  }
  const fs::path pointer = folder / name;
  std::error_code ec;

  if (remove) {
    std::vector<fs::path> folders{folder};
    if (!chosen) {
      for (const auto& found : pointers_on_path()) {
        if (found != folder) folders.push_back(found);
      }
    }
    for (const auto& each : folders) {
      if (fs::remove(each / name, ec)) std::cout << "Removed " << (each / name).string() << "\n";
      fs::remove(each, ec);  // only when nothing else is in it
      fs::remove(each.parent_path(), ec);
#if defined(_WIN32)
      bool changed = false;
      if (edit_path && !edit_user_path(each.wstring(), false, changed)) {
        std::cerr << "pluss setup: could not change your PATH; take " << each.string() << " out of it yourself\n";
        return 1;
      }
      if (changed) std::cout << "Took " << each.string() << " out of your PATH\n";
#endif
    }
#if !defined(_WIN32)
    if (edit_path) {
      for (const auto& file : startup_files(*home)) {
        const std::string text = text_of(file), cleaned = without_block(text);
        if (cleaned != text && write_text(file, cleaned)) std::cout << "Took the PATH line out of " << file.string() << "\n";
      }
    }
#endif
    if (fs::remove(*home / ".pluss" / "current", ec)) std::cout << "Removed " << (*home / ".pluss" / "current").string() << "\n";
    std::cout << "pluss is no longer set up. The download itself was not touched.\n";
    return 0;
  }

  if (program.empty()) {
    std::cerr << "pluss setup: could not tell where this program is\n";
    return 1;
  }
  fs::create_directories(folder, ec);
#if defined(_WIN32)
  if (!write_text(pointer, "@\"" + program.string() + "\" %*\r\n")) {
    std::cerr << "pluss setup: could not write " << pointer.string() << "\n";
    return 1;
  }
#else
  if (fs::exists(fs::symlink_status(pointer, ec)) && !fs::is_symlink(fs::symlink_status(pointer, ec))) {
    std::cerr << "pluss setup: " << pointer.string() << " is a file setup did not make; move it away first\n";
    return 1;
  }
  fs::remove(pointer, ec);
  fs::create_symlink(program, pointer, ec);
  if (ec) {
    std::cerr << "pluss setup: could not link " << pointer.string() << ": " << ec.message() << "\n";
    return 1;
  }
#endif
  // The one place that says which download is in use, whatever folder the pointer is in: a notebook kernel reads it at
  // each start, so a newer download needs no kernel to be made again.
  fs::create_directories(*home / ".pluss", ec);
  if (!write_text(*home / ".pluss" / "current", program.parent_path().parent_path().string() + "\n")) {
    std::cerr << "pluss setup: could not write " << (*home / ".pluss" / "current").string() << "\n";
    return 1;
  }
#if defined(__APPLE__)
  // A ZIP saved by a browser and unpacked by Finder marks every file in it "downloaded from the internet", and macOS then
  // refuses to load the download's libraries the first time a program uses them. Clearing the mark here, once, is what the
  // user would otherwise do by hand in System Settings. A download made by the install command carries no mark.
  {
    const fs::path download = program.parent_path().parent_path();
    // The program itself is unmarked once the user has allowed it, so the folders are looked at.
    bool marked = false;
    for (const fs::path& each : {download, download / "lib", download / "include"})
      marked = marked || getxattr(each.c_str(), "com.apple.quarantine", nullptr, 0, 0, XATTR_NOFOLLOW) >= 0;
    if (marked) {
      std::string quoted;
      for (const char c : download.string()) quoted += c == '\'' ? std::string("'\\''") : std::string(1, c);
      if (std::system(("xattr -dr com.apple.quarantine '" + quoted + "' 2>/dev/null").c_str()) == 0)
        std::cout << "Cleared the \"downloaded from the internet\" mark macOS put on " << download.string() << "\n";
    }
  }
#endif
  std::cout << "pluss now means " << program.string() << "\n";
  if (!edit_path) {
    std::cout << "Add " << folder.string() << " to your PATH to type `pluss` from anywhere.\n";
    return 0;
  }
#if defined(_WIN32)
  bool changed = false;
  if (!edit_user_path(folder.wstring(), true, changed)) {
    std::cerr << "pluss setup: could not change your PATH; add " << folder.string() << " to it yourself\n";
    return 1;
  }
  if (changed) std::cout << "Added " << folder.string() << " to your PATH\n";
#else
  bool changed = false;
  for (const auto& file : startup_files(*home)) {
    const bool fish = file.extension() == ".fish";
    const std::string where = folder == usual ? "$HOME/.pluss/bin" : folder.string();
    const std::string line = fish ? "set -gx PATH \"" + where + "\" $PATH\n" : "export PATH=\"" + where + ":$PATH\"\n";
    const std::string text = text_of(file);
    std::string next = without_block(text);
    if (!next.empty() && next.back() != '\n') next += '\n';
    next += opening + line + closing;
    if (next == text) continue;
    if (!write_text(file, next)) {
      std::cerr << "pluss setup: could not write " << file.string() << "; add this line to it yourself:\n  " << line;
      return 1;
    }
    changed = true;
    std::cout << "Added " << folder.string() << " to your PATH in " << file.string() << "\n";
  }
#endif
  std::cout << (changed ? "Open a new terminal, then type: pluss doctor\n" : "Your PATH already has it; type: pluss doctor\n");
  return 0;
}

}  // namespace pluss_cli::setup
