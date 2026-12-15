#pragma once

#include <cctype>
#include <filesystem>
#include <string>

namespace pluss::ai::sonic::detail {

// Whether a file in a dataset's folder is one to read: a WAV file, in either case.
[[nodiscard]] inline bool is_sound(const std::filesystem::path& path) {
  std::string extension = path.extension().string();
  for (char& c : extension) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
  return extension == ".wav" || extension == ".wave";
}

}  // namespace pluss::ai::sonic::detail
