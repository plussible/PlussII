#pragma once

#include <cstddef>
#include <string>
#include <string_view>

namespace pluss::loader {

// True when the bytes begin with the gzip signature, whatever the file is called.
bool is_gzip(std::string_view bytes) noexcept;

// The bytes a gzip stream holds. A stream that is cut short or damaged, and a result larger than `limit` bytes, raise
// pluss::Error; the limit is the caller's, so a small file cannot be made to fill the memory.
std::string gunzip(std::string_view bytes, std::size_t limit);

}  // namespace pluss::loader
