// pluss setup: make `pluss` a command in every terminal. One folder of the user's own, ~/.pluss/bin, goes on the PATH
// once; in it is a pointer to the download in use (a link, and on Windows a pluss.cmd). Running setup from another
// download only moves the pointer. `--remove` takes both away again.
#pragma once

#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <optional>
#include <string>
#include <vector>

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
  bool present = false;
  for (std::size_t start = 0; ok && start <= value.size();) {
    std::size_t end = value.find(L';', start);
    if (end == std::wstring::npos) end = value.size();
    const std::wstring part = value.substr(start, end - start);
    if (_wcsicmp(part.c_str(), folder.c_str()) == 0) present = true;
    else if (!part.empty()) kept += (kept.empty() ? L"" : L";") + part;
    start = end + 1;
  }
  changed = ok && present != add;
  if (changed) {
    const std::wstring next = add ? folder + (kept.empty() ? L"" : L";") + kept : kept;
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

// `program` is the pluss being set up. `--no-path` makes the pointer and leaves the PATH to the user.
inline int command(const fs::path& program, const std::vector<std::string>& args) {
  bool remove = false, edit_path = true;
  for (const auto& arg : args) {
    if (arg == "--remove") remove = true;
    else if (arg == "--no-path") edit_path = false;
    else {
      std::cerr << "pluss setup: takes --remove or --no-path, not '" << arg << "'\n";
      return 2;
    }
  }
  const auto home = home_folder();
  if (!home) {
    std::cerr << "pluss setup: the home folder is not known (HOME is not set)\n";
    return 1;
  }
  const fs::path folder = *home / ".pluss" / "bin";
#if defined(_WIN32)
  const fs::path pointer = folder / "pluss.cmd";
#else
  const fs::path pointer = folder / "pluss";
#endif
  std::error_code ec;

  if (remove) {
    if (fs::remove(pointer, ec)) std::cout << "Removed " << pointer.string() << "\n";
    fs::remove(folder, ec);  // only when nothing else is in it
    fs::remove(folder.parent_path(), ec);
#if defined(_WIN32)
    bool changed = false;
    if (edit_path && !edit_user_path(folder.wstring(), false, changed)) {
      std::cerr << "pluss setup: could not change your PATH; take " << folder.string() << " out of it yourself\n";
      return 1;
    }
    if (changed) std::cout << "Took " << folder.string() << " out of your PATH\n";
#else
    if (edit_path) {
      for (const auto& file : startup_files(*home)) {
        const std::string text = text_of(file), cleaned = without_block(text);
        if (cleaned != text && write_text(file, cleaned)) std::cout << "Took the PATH line out of " << file.string() << "\n";
      }
    }
#endif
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
    const std::string line = fish ? "set -gx PATH \"$HOME/.pluss/bin\" $PATH\n" : "export PATH=\"$HOME/.pluss/bin:$PATH\"\n";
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
