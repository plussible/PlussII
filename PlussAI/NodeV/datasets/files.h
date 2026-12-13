#pragma once

// Shared by the datasets: which files are pictures, and reading one picture from a file.

#include <pluss/ai/insight/io.h>

#include <algorithm>
#include <cctype>
#include <filesystem>
#include <string>

namespace pluss::ai::insight::detail {

inline bool is_image(const std::filesystem::path& path) {
  std::string extension = path.extension().string();
  for (char& c : extension) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
  return extension == ".jpg" || extension == ".jpeg" || extension == ".png" || extension == ".webp" ||
         extension == ".gif" || extension == ".tif" || extension == ".tiff";
}

// One picture per file: of an animation, the first frame.
inline ::pluss::Series load_still(const std::string& file, ImageReadMode mode) {
  ::pluss::Series image = load(file, mode);
  return image.dim() == 4 ? image.slice(0, 0, 1).squeeze(0).contiguous() : image;
}

}  // namespace pluss::ai::insight::detail
